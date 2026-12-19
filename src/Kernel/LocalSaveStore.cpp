#include "LocalSaveStore.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <bit>
#include <cstring>
#include <format>
#include <limits>
#include <mutex>
#include <new>
#include <set>
#include <stdexcept>
#include <system_error>
#include <utility>

#include <Windows.h>
#include <bcrypt.h>

#include "Core/ByteReader.h"

namespace OpenEra::Kernel
{
struct LocalSaveStore::State
{
    std::filesystem::path ProfileTitleDirectory;
    std::filesystem::path ProviderDirectory;
    std::string ServiceConfigurationId;
    Limits Bounds;
};

namespace
{
using Digest = std::array<uint8_t, 32>;
constexpr std::string_view kManifestMagic = "OESAVE01";
constexpr std::string_view kProviderMagic = "OEPROV01";
constexpr uint32_t kManifestVersion = 1;
constexpr size_t kMaximumManifestBytes = size_t{4} << 20;
constexpr uint32_t kMaximumBlobsPerContainer = 16'384;

struct BlobRecord
{
    uint64_t Size = 0;
    Digest Hash{};
};

struct Manifest
{
    uint64_t Revision = 0;
    std::string ServiceConfigurationId;
    std::string ContainerName;
    std::map<std::string, BlobRecord, std::less<>> Blobs;
};

std::mutex& ProcessStoreMutex() noexcept
{
    static std::mutex mutex;
    return mutex;
}

std::atomic<uint64_t>& TemporaryCounter() noexcept
{
    static std::atomic<uint64_t> counter{0};
    return counter;
}

// The bounds check caps the explicit Win32 int length to 128 bytes.
[[gsl::suppress("type.1")]] bool ValidName(std::string_view name) noexcept
{
    if (name.empty() || name.size() > LocalSaveStore::kMaximumNameBytes ||
        name.find('\0') != std::string_view::npos)
    {
        return false;
    }
    return MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, name.data(), static_cast<int>(name.size()), nullptr, 0) >
           0;
}

std::span<const std::byte> AsBytes(std::string_view text) noexcept
{
    return std::as_bytes(std::span(text.data(), text.size()));
}

std::optional<Digest> HashBytes(std::span<const std::byte> bytes)
{
    if (bytes.size() > std::numeric_limits<ULONG>::max())
    {
        return std::nullopt;
    }
    std::vector<UCHAR> input(bytes.size());
    if (!bytes.empty())
    {
        std::memcpy(input.data(), bytes.data(), bytes.size());
    }
    Digest hash{};
    UCHAR emptyInput = 0;
    UCHAR* const inputData = input.empty() ? &emptyInput : input.data();
    if (!BCRYPT_SUCCESS(BCryptHash(BCRYPT_SHA256_ALG_HANDLE, nullptr, 0, inputData,
                                   static_cast<ULONG>(input.size()), hash.data(), static_cast<ULONG>(hash.size()))))
    {
        return std::nullopt;
    }
    return hash;
}

std::optional<Digest> HashName(std::string_view name)
{
    return HashBytes(AsBytes(name));
}

// Use the first 128 bits as a compact path key. The full SHA-256 remains in
// each manifest; name collisions are rejected by comparing the original name,
// and blob collisions are rejected by comparing the stored bytes.
std::string ToPathKey(const Digest& digest)
{
    constexpr std::string_view kHex = "0123456789abcdef";
    std::string text;
    text.reserve(32);
    for (size_t index = 0; index < 16; ++index)
    {
        const uint8_t value = digest.at(index);
        text.push_back(kHex.at(value >> 4));
        text.push_back(kHex.at(value & 0x0F));
    }
    return text;
}

void AppendU32(std::vector<std::byte>& bytes, uint32_t value)
{
    for (unsigned shift = 0; shift != 32; shift += 8)
    {
        bytes.push_back(static_cast<std::byte>((value >> shift) & 0xFF));
    }
}

void AppendU64(std::vector<std::byte>& bytes, uint64_t value)
{
    for (unsigned shift = 0; shift != 64; shift += 8)
    {
        bytes.push_back(static_cast<std::byte>((value >> shift) & 0xFF));
    }
}

void AppendText(std::vector<std::byte>& bytes, std::string_view text)
{
    const auto source = AsBytes(text);
    bytes.insert(bytes.end(), source.begin(), source.end());
}

bool ReadText(OpenEra::Core::ByteReader& reader, uint32_t length, std::string& text)
{
    if (length == 0 || length > LocalSaveStore::kMaximumNameBytes)
    {
        return false;
    }
    const auto raw = reader.ReadBytes(length);
    if (!raw)
    {
        return false;
    }
    text.assign(length, '\0');
    std::memcpy(text.data(), raw->data(), length);
    return ValidName(text);
}

// Names are validated to <=128 bytes and the blob count to <=16,384 before
// converting their lengths to the fixed-width fields in the on-disk format.
[[gsl::suppress("type.1")]] bool SerializeManifest(const Manifest& manifest, std::vector<std::byte>& bytes)
{
    if (!ValidName(manifest.ServiceConfigurationId) || !ValidName(manifest.ContainerName) ||
        manifest.Blobs.size() > kMaximumBlobsPerContainer)
    {
        return false;
    }
    bytes.clear();
    bytes.reserve(32 + manifest.ServiceConfigurationId.size() + manifest.ContainerName.size() +
                  manifest.Blobs.size() * 80);
    AppendText(bytes, kManifestMagic);
    AppendU32(bytes, kManifestVersion);
    AppendU64(bytes, manifest.Revision);
    AppendU32(bytes, static_cast<uint32_t>(manifest.ServiceConfigurationId.size()));
    AppendU32(bytes, static_cast<uint32_t>(manifest.ContainerName.size()));
    AppendU32(bytes, static_cast<uint32_t>(manifest.Blobs.size()));
    AppendText(bytes, manifest.ServiceConfigurationId);
    AppendText(bytes, manifest.ContainerName);
    for (const auto& [name, record] : manifest.Blobs)
    {
        if (!ValidName(name))
        {
            return false;
        }
        AppendU32(bytes, static_cast<uint32_t>(name.size()));
        AppendU64(bytes, record.Size);
        for (const uint8_t value : record.Hash)
        {
            bytes.push_back(static_cast<std::byte>(value));
        }
        AppendText(bytes, name);
    }
    return bytes.size() <= kMaximumManifestBytes;
}

bool ParseManifest(std::span<const std::byte> bytes, Manifest& manifest)
{
    if (bytes.size() > kMaximumManifestBytes)
    {
        return false;
    }
    OpenEra::Core::ByteReader reader(bytes);
    const auto magic = reader.ReadBytes(kManifestMagic.size());
    if (!magic || std::memcmp(magic->data(), kManifestMagic.data(), kManifestMagic.size()) != 0)
    {
        return false;
    }
    const auto version = reader.ReadU32();
    const auto revision = reader.ReadU64();
    const auto scidLength = reader.ReadU32();
    const auto containerLength = reader.ReadU32();
    const auto blobCount = reader.ReadU32();
    if (!version || *version != kManifestVersion || !revision || !scidLength || !containerLength || !blobCount ||
        *blobCount > kMaximumBlobsPerContainer)
    {
        return false;
    }

    Manifest parsed;
    parsed.Revision = *revision;
    if (!ReadText(reader, *scidLength, parsed.ServiceConfigurationId) ||
        !ReadText(reader, *containerLength, parsed.ContainerName))
    {
        return false;
    }
    for (uint32_t index = 0; index < *blobCount; ++index)
    {
        const auto nameLength = reader.ReadU32();
        const auto size = reader.ReadU64();
        const auto hashBytes = reader.ReadBytes(32);
        if (!nameLength || !size || *size > LocalSaveStore::kMaximumUpdateBytes || !hashBytes)
        {
            return false;
        }
        std::string name;
        if (!ReadText(reader, *nameLength, name))
        {
            return false;
        }
        BlobRecord record{.Size = *size};
        std::memcpy(record.Hash.data(), hashBytes->data(), record.Hash.size());
        if (!parsed.Blobs.emplace(std::move(name), record).second)
        {
            return false;
        }
    }
    if (reader.Remaining() != 0)
    {
        return false;
    }
    manifest = std::move(parsed);
    return true;
}

class StoreFileLock
{
public:
    explicit StoreFileLock(const std::filesystem::path& root)
    {
        std::error_code error;
        std::filesystem::create_directories(root, error);
        if (error)
        {
            return;
        }
        const auto path = root / L".local-save-store.lock";
        m_handle = CreateFileW(path.c_str(), GENERIC_READ | GENERIC_WRITE,
                               FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_ALWAYS,
                               FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_NORMAL, nullptr);
        if (m_handle == INVALID_HANDLE_VALUE)
        {
            return;
        }
        if (LockFileEx(m_handle, LOCKFILE_EXCLUSIVE_LOCK, 0, MAXDWORD, MAXDWORD, &m_overlapped) == FALSE)
        {
            CloseHandle(m_handle);
            m_handle = INVALID_HANDLE_VALUE;
            return;
        }
        m_locked = true;
    }

    ~StoreFileLock()
    {
        if (m_handle != INVALID_HANDLE_VALUE)
        {
            if (m_locked)
            {
                UnlockFileEx(m_handle, 0, MAXDWORD, MAXDWORD, &m_overlapped);
            }
            CloseHandle(m_handle);
        }
    }

    StoreFileLock(const StoreFileLock&) = delete;
    StoreFileLock& operator=(const StoreFileLock&) = delete;
    StoreFileLock(StoreFileLock&&) = delete;
    StoreFileLock& operator=(StoreFileLock&&) = delete;

    [[nodiscard]] bool Acquired() const noexcept { return m_locked; }

private:
    HANDLE m_handle = INVALID_HANDLE_VALUE;
    OVERLAPPED m_overlapped{};
    bool m_locked = false;
};

template <typename Function>
LocalSaveError WithStoreLock(const std::filesystem::path& root, Function&& function)
{
    try
    {
        const std::scoped_lock processLock(ProcessStoreMutex());
        StoreFileLock fileLock(root);
        if (!fileLock.Acquired())
        {
            return LocalSaveError::IoError;
        }
        return function();
    }
    catch (const std::bad_alloc&)
    {
        return LocalSaveError::OutOfMemory;
    }
    catch (...)
    {
        return LocalSaveError::IoError;
    }
}

bool ReadFileBytes(const std::filesystem::path& path, size_t maximumBytes, std::vector<std::byte>& bytes,
                   LocalSaveError& error)
{
    HANDLE file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                              nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE)
    {
        const DWORD code = GetLastError();
        error = code == ERROR_FILE_NOT_FOUND || code == ERROR_PATH_NOT_FOUND ? LocalSaveError::NotFound
                                                                              : LocalSaveError::IoError;
        return false;
    }

    LARGE_INTEGER length{};
    if (GetFileSizeEx(file, &length) == FALSE)
    {
        CloseHandle(file);
        error = LocalSaveError::IoError;
        return false;
    }
    if (length.QuadPart < 0)
    {
        CloseHandle(file);
        error = LocalSaveError::CorruptData;
        return false;
    }
    static_assert(sizeof(size_t) == sizeof(length.QuadPart));
    const size_t fileBytes = std::bit_cast<size_t>(length.QuadPart);
    if (fileBytes > maximumBytes)
    {
        CloseHandle(file);
        error = LocalSaveError::CorruptData;
        return false;
    }

    std::vector<std::byte> result(fileBytes);
    size_t offset = 0;
    while (offset < result.size())
    {
        const DWORD asked = static_cast<DWORD>(std::min<size_t>(result.size() - offset, 1U << 20));
        DWORD received = 0;
        const auto remaining = std::span<std::byte>(result).subspan(offset);
        if (ReadFile(file, remaining.data(), asked, &received, nullptr) == FALSE || received == 0)
        {
            CloseHandle(file);
            error = LocalSaveError::IoError;
            return false;
        }
        offset += received;
    }
    CloseHandle(file);
    bytes = std::move(result);
    error = LocalSaveError::Success;
    return true;
}

bool WriteFileAtomically(const std::filesystem::path& path, std::span<const std::byte> bytes)
{
    std::error_code error;
    std::filesystem::create_directories(path.parent_path(), error);
    if (error)
    {
        return false;
    }

    std::filesystem::path temporary;
    HANDLE file = INVALID_HANDLE_VALUE;
    for (unsigned attempt = 0; attempt < 32; ++attempt)
    {
        const uint64_t counter = TemporaryCounter().fetch_add(1);
        temporary = path;
        temporary += std::format(L".{}.{}.{}.tmp", GetCurrentProcessId(), GetCurrentThreadId(), counter);
        file = CreateFileW(temporary.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_TEMPORARY,
                           nullptr);
        if (file != INVALID_HANDLE_VALUE)
        {
            break;
        }
        if (GetLastError() != ERROR_FILE_EXISTS)
        {
            return false;
        }
    }
    if (file == INVALID_HANDLE_VALUE)
    {
        return false;
    }

    bool written = true;
    size_t offset = 0;
    while (offset < bytes.size())
    {
        const DWORD asked = static_cast<DWORD>(std::min<size_t>(bytes.size() - offset, 1U << 20));
        DWORD count = 0;
        const auto remaining = bytes.subspan(offset);
        if (WriteFile(file, remaining.data(), asked, &count, nullptr) == FALSE || count == 0)
        {
            written = false;
            break;
        }
        offset += count;
    }
    if (written && FlushFileBuffers(file) == FALSE)
    {
        written = false;
    }
    CloseHandle(file);

    if (!written || MoveFileExW(temporary.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) ==
                        FALSE)
    {
        DeleteFileW(temporary.c_str());
        return false;
    }
    return true;
}

LocalSaveError ReadManifestFile(const std::filesystem::path& path, Manifest& manifest)
{
    std::vector<std::byte> bytes;
    LocalSaveError error = LocalSaveError::Success;
    if (!ReadFileBytes(path, kMaximumManifestBytes, bytes, error))
    {
        return error == LocalSaveError::NotFound ? LocalSaveError::NotFound : error;
    }
    return ParseManifest(bytes, manifest) ? LocalSaveError::Success : LocalSaveError::CorruptData;
}

LocalSaveError ReadProviderIdentity(const std::filesystem::path& directory, std::string& scid)
{
    std::vector<std::byte> bytes;
    LocalSaveError error = LocalSaveError::Success;
    if (!ReadFileBytes(directory / L"provider.bin", 256, bytes, error))
    {
        return error;
    }
    OpenEra::Core::ByteReader reader(bytes);
    const auto magic = reader.ReadBytes(kProviderMagic.size());
    const auto version = reader.ReadU32();
    const auto length = reader.ReadU32();
    if (!magic || std::memcmp(magic->data(), kProviderMagic.data(), kProviderMagic.size()) != 0 ||
        !version || *version != 1 || !length || !ReadText(reader, *length, scid) || reader.Remaining() != 0)
    {
        return LocalSaveError::CorruptData;
    }
    return LocalSaveError::Success;
}

// The provider SCID is validated by LocalSaveStore construction to <=128 UTF-8 bytes.
[[gsl::suppress("type.1")]] LocalSaveError EnsureProviderDirectory(const LocalSaveStore::State& state)
{
    std::error_code error;
    std::filesystem::create_directories(state.ProviderDirectory, error);
    if (error)
    {
        return LocalSaveError::IoError;
    }

    std::string storedScid;
    const auto identity = ReadProviderIdentity(state.ProviderDirectory, storedScid);
    if (identity == LocalSaveError::Success)
    {
        return storedScid == state.ServiceConfigurationId ? LocalSaveError::Success : LocalSaveError::CorruptData;
    }
    if (identity != LocalSaveError::NotFound)
    {
        return identity;
    }

    // A missing marker is recoverable only for an empty provider directory.
    // Never adopt existing containers whose SCID identity cannot be verified.
    for (std::filesystem::directory_iterator it(state.ProviderDirectory, error), end; !error && it != end;
         it.increment(error))
    {
        return LocalSaveError::CorruptData;
    }
    if (error)
    {
        return LocalSaveError::IoError;
    }

    std::vector<std::byte> bytes;
    AppendText(bytes, kProviderMagic);
    AppendU32(bytes, 1);
    AppendU32(bytes, static_cast<uint32_t>(state.ServiceConfigurationId.size()));
    AppendText(bytes, state.ServiceConfigurationId);
    return WriteFileAtomically(state.ProviderDirectory / L"provider.bin", bytes) ? LocalSaveError::Success
                                                                                  : LocalSaveError::IoError;
}

LocalSaveError LoadContainerManifest(const LocalSaveStore::State& state, std::string_view container,
                                     Manifest& manifest)
{
    const auto provider = EnsureProviderDirectory(state);
    if (provider != LocalSaveError::Success)
    {
        return provider;
    }
    const auto digest = HashName(container);
    if (!digest)
    {
        return LocalSaveError::IoError;
    }
    const auto directory = state.ProviderDirectory / L"Containers" / ToPathKey(*digest);
    const auto result = ReadManifestFile(directory / L"manifest.bin", manifest);
    if (result != LocalSaveError::Success)
    {
        if (result != LocalSaveError::NotFound)
        {
            return result;
        }
        std::error_code error;
        return std::filesystem::exists(directory, error) ? LocalSaveError::CorruptData
                                                         : (error ? LocalSaveError::IoError : LocalSaveError::NotFound);
    }
    if (manifest.ServiceConfigurationId != state.ServiceConfigurationId || manifest.ContainerName != container)
    {
        return LocalSaveError::CorruptData;
    }
    return LocalSaveError::Success;
}

bool ManifestBytes(const Manifest& manifest, uint64_t& total) noexcept
{
    total = 0;
    for (const auto& entry : manifest.Blobs)
    {
        if (entry.second.Size > std::numeric_limits<uint64_t>::max() - total)
        {
            return false;
        }
        total += entry.second.Size;
    }
    return true;
}

LocalSaveError CalculateTitleUsage(const std::filesystem::path& root, uint64_t& total)
{
    total = 0;
    const auto scids = root / L"Scids";
    std::error_code error;
    if (!std::filesystem::exists(scids, error))
    {
        return error ? LocalSaveError::IoError : LocalSaveError::Success;
    }

    for (std::filesystem::directory_iterator scidIt(scids, error), scidEnd; !error && scidIt != scidEnd;
         scidIt.increment(error))
    {
        if (!scidIt->is_directory(error) || error)
        {
            continue;
        }
        std::string storedScid;
        const auto provider = ReadProviderIdentity(scidIt->path(), storedScid);
        if (provider != LocalSaveError::Success)
        {
            return provider == LocalSaveError::NotFound ? LocalSaveError::CorruptData : provider;
        }
        const auto containers = scidIt->path() / L"Containers";
        if (!std::filesystem::exists(containers, error))
        {
            if (error)
            {
                return LocalSaveError::IoError;
            }
            continue;
        }
        for (std::filesystem::directory_iterator containerIt(containers, error), containerEnd;
             !error && containerIt != containerEnd; containerIt.increment(error))
        {
            if (!containerIt->is_directory(error) || error)
            {
                continue;
            }
            Manifest manifest;
            const auto loaded = ReadManifestFile(containerIt->path() / L"manifest.bin", manifest);
            if (loaded != LocalSaveError::Success || !ValidName(manifest.ServiceConfigurationId) ||
                !ValidName(manifest.ContainerName))
            {
                return loaded == LocalSaveError::Success || loaded == LocalSaveError::NotFound
                           ? LocalSaveError::CorruptData
                           : loaded;
            }
            const auto scidHash = HashName(manifest.ServiceConfigurationId);
            const auto containerHash = HashName(manifest.ContainerName);
            if (storedScid != manifest.ServiceConfigurationId || !scidHash || !containerHash ||
                ToPathKey(*scidHash) != scidIt->path().filename().string() ||
                ToPathKey(*containerHash) != containerIt->path().filename().string())
            {
                return LocalSaveError::CorruptData;
            }
            uint64_t containerBytes = 0;
            if (!ManifestBytes(manifest, containerBytes) ||
                containerBytes > std::numeric_limits<uint64_t>::max() - total)
            {
                return LocalSaveError::CorruptData;
            }
            total += containerBytes;
        }
        if (error)
        {
            return LocalSaveError::IoError;
        }
    }
    return error ? LocalSaveError::IoError : LocalSaveError::Success;
}

void CleanupUnreferencedBlobs(const std::filesystem::path& containerDirectory, const Manifest& manifest) noexcept
{
    try
    {
        const auto directory = containerDirectory / L"Blobs";
        std::set<std::wstring> live;
        for (const auto& entry : manifest.Blobs)
        {
            live.insert(std::filesystem::path(ToPathKey(entry.second.Hash) + ".blob").native());
        }
        std::error_code error;
        for (std::filesystem::directory_iterator it(directory, error), end; !error && it != end; it.increment(error))
        {
            if (it->is_regular_file(error) && !live.contains(it->path().filename().native()))
            {
                std::filesystem::remove(it->path(), error);
                error.clear();
            }
        }
    }
    catch (...)
    {
        // Cleanup is best effort; the committed manifest remains authoritative.
    }
}

LocalSaveError WriteContentBlob(const std::filesystem::path& containerDirectory, const Digest& digest,
                                std::span<const std::byte> bytes)
{
    const auto path = containerDirectory / L"Blobs" / (ToPathKey(digest) + ".blob");
    std::error_code existsError;
    if (std::filesystem::exists(path, existsError))
    {
        if (existsError)
        {
            return LocalSaveError::IoError;
        }
        std::vector<std::byte> previous;
        LocalSaveError readError = LocalSaveError::Success;
        if (!ReadFileBytes(path, LocalSaveStore::kMaximumUpdateBytes, previous, readError))
        {
            return readError == LocalSaveError::NotFound ? LocalSaveError::CorruptData : readError;
        }
        if (previous.size() != bytes.size() || !std::ranges::equal(previous, bytes))
        {
            return LocalSaveError::CorruptData;
        }
        return LocalSaveError::Success;
    }
    return WriteFileAtomically(path, bytes) ? LocalSaveError::Success : LocalSaveError::IoError;
}

LocalSaveError SaveManifest(const std::filesystem::path& containerDirectory, const Manifest& manifest)
{
    std::vector<std::byte> bytes;
    if (!SerializeManifest(manifest, bytes))
    {
        return LocalSaveError::CorruptData;
    }
    return WriteFileAtomically(containerDirectory / L"manifest.bin", bytes) ? LocalSaveError::Success
                                                                             : LocalSaveError::IoError;
}

LocalSaveError CommitUpdate(const std::shared_ptr<LocalSaveStore::State>& state, std::string_view container,
                            uint64_t baseRevision,
                            const std::map<std::string, std::optional<std::vector<std::byte>>, std::less<>>& changes)
{
    const auto containerDigest = HashName(container);
    if (!containerDigest)
    {
        return LocalSaveError::IoError;
    }
    return WithStoreLock(state->ProfileTitleDirectory,
                         [&]
                         {
                             Manifest current;
                             const auto loaded = LoadContainerManifest(*state, container, current);
                             if (loaded != LocalSaveError::Success)
                             {
                                 return loaded;
                             }
                             if (current.Revision != baseRevision)
                             {
                                 return LocalSaveError::Conflict;
                             }
                             if (changes.empty())
                             {
                                 return LocalSaveError::Success;
                             }
                             if (current.Revision == std::numeric_limits<uint64_t>::max())
                             {
                                 return LocalSaveError::CorruptData;
                             }

                             Manifest next = current;
                             for (const auto& [name, data] : changes)
                             {
                                 if (data)
                                 {
                                     const auto digest = HashBytes(*data);
                                     if (!digest)
                                     {
                                         return LocalSaveError::IoError;
                                     }
                                     next.Blobs.insert_or_assign(name, BlobRecord{.Size = data->size(), .Hash = *digest});
                                 }
                                 else
                                 {
                                     next.Blobs.erase(name);
                                 }
                             }
                             if (next.Blobs.size() > kMaximumBlobsPerContainer)
                             {
                                 return LocalSaveError::QuotaExceeded;
                             }

                             uint64_t oldBytes = 0;
                             uint64_t newBytes = 0;
                             if (!ManifestBytes(current, oldBytes) || !ManifestBytes(next, newBytes))
                             {
                                 return LocalSaveError::CorruptData;
                             }
                             uint64_t titleBytes = 0;
                             const auto usage = CalculateTitleUsage(state->ProfileTitleDirectory, titleBytes);
                             if (usage != LocalSaveError::Success)
                             {
                                 return usage;
                             }
                             if (titleBytes < oldBytes)
                             {
                                 return LocalSaveError::CorruptData;
                             }
                             const uint64_t otherBytes = titleBytes - oldBytes;
                             if (newBytes > state->Bounds.MaximumTitleBytes ||
                                 otherBytes > state->Bounds.MaximumTitleBytes - newBytes)
                             {
                                 return LocalSaveError::QuotaExceeded;
                             }

                             const auto directory = state->ProviderDirectory / L"Containers" /
                                                    ToPathKey(*containerDigest);
                             for (const auto& change : changes)
                             {
                                 const auto& data = change.second;
                                 if (!data)
                                 {
                                     continue;
                                 }
                                 const auto found = next.Blobs.find(change.first);
                                 if (found == next.Blobs.end())
                                 {
                                     CleanupUnreferencedBlobs(directory, current);
                                     return LocalSaveError::CorruptData;
                                 }
                                 const auto saved = WriteContentBlob(directory, found->second.Hash, *data);
                                 if (saved != LocalSaveError::Success)
                                 {
                                     CleanupUnreferencedBlobs(directory, current);
                                     return saved;
                                 }
                             }

                             ++next.Revision;
                             const auto saved = SaveManifest(directory, next);
                             if (saved != LocalSaveError::Success)
                             {
                                 CleanupUnreferencedBlobs(directory, current);
                                 return saved;
                             }
                             CleanupUnreferencedBlobs(directory, next);
                             return LocalSaveError::Success;
                         });
}
} // namespace

LocalSaveStore::LocalSaveStore(std::filesystem::path profileTitleDirectory, std::string_view serviceConfigurationId)
    : LocalSaveStore(std::move(profileTitleDirectory), serviceConfigurationId, Limits{})
{
}

LocalSaveStore::LocalSaveStore(std::filesystem::path profileTitleDirectory, std::string_view serviceConfigurationId,
                               Limits limits)
{
    if (!ValidName(serviceConfigurationId) || limits.MaximumUpdateBytes == 0 || limits.MaximumTitleBytes == 0 ||
        limits.MaximumUpdateBytes > kMaximumUpdateBytes || limits.MaximumTitleBytes > kMaximumTitleBytes)
    {
        throw std::invalid_argument("invalid local save-store SCID or limits");
    }
    auto root = std::filesystem::absolute(std::move(profileTitleDirectory)).lexically_normal();
    const auto scidHash = HashName(serviceConfigurationId);
    if (!scidHash)
    {
        throw std::runtime_error("could not hash local save-store SCID");
    }
    m_state = std::make_shared<State>();
    m_state->ProfileTitleDirectory = std::move(root);
    m_state->ProviderDirectory = m_state->ProfileTitleDirectory / L"Scids" / ToPathKey(*scidHash);
    m_state->ServiceConfigurationId = std::string(serviceConfigurationId);
    m_state->Bounds = limits;
}

const std::filesystem::path& LocalSaveStore::ProviderDirectory() const noexcept
{
    return m_state->ProviderDirectory;
}

LocalSaveStore::Limits LocalSaveStore::GetLimits() const noexcept
{
    return m_state->Bounds;
}

LocalSaveError LocalSaveStore::CreateContainer(std::string_view name)
{
    if (!ValidName(name))
    {
        return LocalSaveError::InvalidName;
    }
    const std::string container(name);
    const auto digest = HashName(container);
    if (!digest)
    {
        return LocalSaveError::IoError;
    }
    return WithStoreLock(m_state->ProfileTitleDirectory,
                         [&]
                         {
                             const auto provider = EnsureProviderDirectory(*m_state);
                             if (provider != LocalSaveError::Success)
                             {
                                 return provider;
                             }
                             const auto directory = m_state->ProviderDirectory / L"Containers" / ToPathKey(*digest);
                             std::error_code error;
                             if (std::filesystem::exists(directory, error))
                             {
                                 if (error)
                                 {
                                     return LocalSaveError::IoError;
                                 }
                                 Manifest existing;
                                 const auto loaded = LoadContainerManifest(*m_state, container, existing);
                                 return loaded == LocalSaveError::Success ? LocalSaveError::AlreadyExists : loaded;
                             }
                             if (error)
                             {
                                 return LocalSaveError::IoError;
                             }
                             std::filesystem::create_directories(directory, error);
                             if (error)
                             {
                                 return LocalSaveError::IoError;
                             }
                             Manifest empty{.Revision = 0,
                                            .ServiceConfigurationId = m_state->ServiceConfigurationId,
                                            .ContainerName = container};
                             const auto saved = SaveManifest(directory, empty);
                             if (saved != LocalSaveError::Success)
                             {
                                 std::filesystem::remove_all(directory, error);
                             }
                             return saved;
                         });
}

LocalSaveError LocalSaveStore::DeleteContainer(std::string_view name)
{
    if (!ValidName(name))
    {
        return LocalSaveError::InvalidName;
    }
    const std::string container(name);
    return WithStoreLock(m_state->ProfileTitleDirectory,
                         [&]
                         {
                             Manifest manifest;
                             const auto loaded = LoadContainerManifest(*m_state, container, manifest);
                             if (loaded != LocalSaveError::Success)
                             {
                                 return loaded;
                             }
                             std::error_code error;
                             const auto digest = HashName(container);
                             if (!digest)
                             {
                                 return LocalSaveError::IoError;
                             }
                             std::filesystem::remove_all(
                                 m_state->ProviderDirectory / L"Containers" / ToPathKey(*digest), error);
                             return error ? LocalSaveError::IoError : LocalSaveError::Success;
                         });
}

std::optional<std::vector<std::string>> LocalSaveStore::EnumerateContainers(LocalSaveError& error) const
{
    std::vector<std::string> containers;
    error = WithStoreLock(m_state->ProfileTitleDirectory,
                          [&]
                          {
                              const auto provider = EnsureProviderDirectory(*m_state);
                              if (provider != LocalSaveError::Success)
                              {
                                  return provider;
                              }
                              const auto directory = m_state->ProviderDirectory / L"Containers";
                              std::error_code filesystemError;
                              if (!std::filesystem::exists(directory, filesystemError))
                              {
                                  return filesystemError ? LocalSaveError::IoError : LocalSaveError::Success;
                              }
                              for (std::filesystem::directory_iterator it(directory, filesystemError), end;
                                   !filesystemError && it != end; it.increment(filesystemError))
                              {
                                  if (!it->is_directory(filesystemError) || filesystemError)
                                  {
                                      continue;
                                  }
                                  Manifest manifest;
                                  const auto loaded = ReadManifestFile(it->path() / L"manifest.bin", manifest);
                                  if (loaded != LocalSaveError::Success)
                                  {
                                      return loaded == LocalSaveError::NotFound ? LocalSaveError::CorruptData : loaded;
                                  }
                                  const auto containerHash = HashName(manifest.ContainerName);
                                  if (manifest.ServiceConfigurationId != m_state->ServiceConfigurationId ||
                                      !ValidName(manifest.ContainerName) || !containerHash ||
                                      ToPathKey(*containerHash) != it->path().filename().string())
                                  {
                                      return LocalSaveError::CorruptData;
                                  }
                                  containers.push_back(std::move(manifest.ContainerName));
                              }
                              if (filesystemError)
                              {
                                  return LocalSaveError::IoError;
                              }
                              std::ranges::sort(containers);
                              return LocalSaveError::Success;
                          });
    if (error != LocalSaveError::Success)
    {
        return std::nullopt;
    }
    return containers;
}

LocalSaveError LocalSaveStore::GetRemainingQuota(uint64_t& bytes) const
{
    uint64_t remaining = 0;
    const auto result = WithStoreLock(m_state->ProfileTitleDirectory,
                                      [&]
                                      {
                                          const auto provider = EnsureProviderDirectory(*m_state);
                                          if (provider != LocalSaveError::Success)
                                          {
                                              return provider;
                                          }
                                          uint64_t used = 0;
                                          const auto usage = CalculateTitleUsage(m_state->ProfileTitleDirectory, used);
                                          if (usage != LocalSaveError::Success)
                                          {
                                              return usage;
                                          }
                                          if (used > m_state->Bounds.MaximumTitleBytes)
                                          {
                                              return LocalSaveError::QuotaExceeded;
                                          }
                                          remaining = m_state->Bounds.MaximumTitleBytes - used;
                                          return LocalSaveError::Success;
                                      });
    if (result == LocalSaveError::Success)
    {
        bytes = remaining;
    }
    return result;
}

std::optional<LocalSaveStore::Update> LocalSaveStore::BeginUpdate(std::string_view container,
                                                                  LocalSaveError& error) const
{
    if (!ValidName(container))
    {
        error = LocalSaveError::InvalidName;
        return std::nullopt;
    }
    std::optional<Update> update;
    const std::string name(container);
    error = WithStoreLock(m_state->ProfileTitleDirectory,
                          [&]
                          {
                              Manifest manifest;
                              const auto loaded = LoadContainerManifest(*m_state, name, manifest);
                              if (loaded != LocalSaveError::Success)
                              {
                                  return loaded;
                              }
                              update = Update(m_state, name, manifest.Revision);
                              return LocalSaveError::Success;
                          });
    if (error != LocalSaveError::Success)
    {
        return std::nullopt;
    }
    return update;
}

LocalSaveError LocalSaveStore::ReadBlob(std::string_view container, std::string_view name,
                                        std::vector<std::byte>& data) const
{
    if (!ValidName(container) || !ValidName(name))
    {
        return LocalSaveError::InvalidName;
    }
    std::vector<std::byte> result;
    const std::string containerName(container);
    const std::string blobName(name);
    const auto loaded = WithStoreLock(m_state->ProfileTitleDirectory,
                                      [&]
                                      {
                                          Manifest manifest;
                                          const auto manifestError =
                                              LoadContainerManifest(*m_state, containerName, manifest);
                                          if (manifestError != LocalSaveError::Success)
                                          {
                                              return manifestError;
                                          }
                                          const auto found = manifest.Blobs.find(blobName);
                                          if (found == manifest.Blobs.end())
                                          {
                                              return LocalSaveError::NotFound;
                                          }
                                          if (found->second.Size > m_state->Bounds.MaximumUpdateBytes)
                                          {
                                              return LocalSaveError::CorruptData;
                                          }
                                          std::vector<std::byte> bytes;
                                          LocalSaveError readError = LocalSaveError::Success;
                                          const auto containerHash = HashName(containerName);
                                          if (!containerHash)
                                          {
                                              return LocalSaveError::IoError;
                                          }
                                          const auto path = m_state->ProviderDirectory / L"Containers" /
                                                            ToPathKey(*containerHash) / L"Blobs" /
                                                            (ToPathKey(found->second.Hash) + ".blob");
                                          if (!ReadFileBytes(path, static_cast<size_t>(kMaximumUpdateBytes), bytes,
                                                             readError))
                                          {
                                              return readError == LocalSaveError::NotFound
                                                         ? LocalSaveError::CorruptData
                                                         : readError;
                                          }
                                          if (bytes.size() != found->second.Size)
                                          {
                                              return LocalSaveError::CorruptData;
                                          }
                                          const auto digest = HashBytes(bytes);
                                          if (!digest || *digest != found->second.Hash)
                                          {
                                              return LocalSaveError::CorruptData;
                                          }
                                          result = std::move(bytes);
                                          return LocalSaveError::Success;
                                      });
    if (loaded == LocalSaveError::Success)
    {
        data = std::move(result);
    }
    return loaded;
}

LocalSaveStore::Update::Update(std::shared_ptr<State> state, std::string container, uint64_t revision)
    : m_state(std::move(state))
    , m_container(std::move(container))
    , m_baseRevision(revision)
    , m_active(true)
{
}

LocalSaveStore::Update::~Update()
{
    Abort();
}

LocalSaveStore::Update::Update(Update&& other) noexcept
    : m_state(std::move(other.m_state))
    , m_container(std::move(other.m_container))
    , m_baseRevision(other.m_baseRevision)
    , m_writtenBytes(other.m_writtenBytes)
    , m_changes(std::move(other.m_changes))
    , m_active(std::exchange(other.m_active, false))
{
}

LocalSaveStore::Update& LocalSaveStore::Update::operator=(Update&& other) noexcept
{
    if (this != &other)
    {
        Abort();
        m_state = std::move(other.m_state);
        m_container = std::move(other.m_container);
        m_baseRevision = other.m_baseRevision;
        m_writtenBytes = other.m_writtenBytes;
        m_changes = std::move(other.m_changes);
        m_active = std::exchange(other.m_active, false);
    }
    return *this;
}

LocalSaveError LocalSaveStore::Update::WriteBlob(std::string_view name, std::span<const std::byte> data)
{
    if (!m_active || m_state == nullptr)
    {
        return LocalSaveError::InvalidState;
    }
    if (!ValidName(name))
    {
        return LocalSaveError::InvalidName;
    }
    if (m_changes.contains(name))
    {
        return LocalSaveError::DuplicateBlob;
    }
    if (data.size() > m_state->Bounds.MaximumUpdateBytes - m_writtenBytes)
    {
        return LocalSaveError::UpdateTooLarge;
    }
    std::vector<std::byte> copy(data.begin(), data.end());
    m_changes.emplace(std::string(name), std::move(copy));
    m_writtenBytes += data.size();
    return LocalSaveError::Success;
}

LocalSaveError LocalSaveStore::Update::DeleteBlob(std::string_view name)
{
    if (!m_active || m_state == nullptr)
    {
        return LocalSaveError::InvalidState;
    }
    if (!ValidName(name))
    {
        return LocalSaveError::InvalidName;
    }
    if (!m_changes.emplace(std::string(name), std::nullopt).second)
    {
        return LocalSaveError::DuplicateBlob;
    }
    return LocalSaveError::Success;
}

LocalSaveError LocalSaveStore::Update::Submit()
{
    if (!m_active || m_state == nullptr)
    {
        return LocalSaveError::InvalidState;
    }
    const auto result = CommitUpdate(m_state, m_container, m_baseRevision, m_changes);
    if (result == LocalSaveError::Success)
    {
        m_active = false;
        m_changes.clear();
    }
    return result;
}

void LocalSaveStore::Update::Abort() noexcept
{
    m_changes.clear();
    m_state.reset();
    m_active = false;
}
} // namespace OpenEra::Kernel
