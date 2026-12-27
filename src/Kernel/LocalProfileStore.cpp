#include "LocalProfileStore.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <bit>
#include <cstring>
#include <format>
#include <limits>
#include <mutex>
#include <new>
#include <stdexcept>
#include <span>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

#include <Windows.h>
#include <bcrypt.h>

#include "Core/ByteReader.h"

namespace OpenEra::Kernel
{
namespace
{
constexpr std::string_view kProfileMagic = "OEPROF01";
constexpr std::string_view kSelectionMagic = "OESELE01";
constexpr uint32_t kFormatVersion = 1;
constexpr size_t kMaximumRecordBytes = 256;
constexpr std::wstring_view kProfilesDirectory = L"Profiles";
constexpr std::wstring_view kSelectionFile = L"selected-profile.bin";

std::mutex& ProcessProfileMutex() noexcept
{
    static std::mutex mutex;
    return mutex;
}

std::atomic<uint64_t>& TemporaryCounter() noexcept
{
    static std::atomic<uint64_t> counter{0};
    return counter;
}

constexpr bool IsHex(char value) noexcept
{
    constexpr std::string_view kHex = "0123456789abcdef";
    return kHex.find(value) != std::string_view::npos;
}

bool ValidProfileId(std::string_view id)
{
    if (id.size() != 36 || id.at(8) != '-' || id.at(13) != '-' || id.at(18) != '-' || id.at(23) != '-' ||
        id.at(14) != '4' || (id.at(19) != '8' && id.at(19) != '9' && id.at(19) != 'a' && id.at(19) != 'b'))
    {
        return false;
    }
    for (size_t index = 0; index < id.size(); ++index)
    {
        if (index != 8 && index != 13 && index != 18 && index != 23 && !IsHex(id.at(index)))
        {
            return false;
        }
    }
    return true;
}

// The input is capped at 128 UTF-8 bytes before the Win32 int length conversion.
[[gsl::suppress("type.1")]] bool ValidDisplayName(std::string_view name) noexcept
{
    if (name.empty() || name.size() > LocalProfileStore::kMaximumDisplayNameBytes ||
        name.find('\0') != std::string_view::npos || name.find_first_of("\x01\x02\x03\x04\x05\x06\x07\x08\x09\x0a\x0b\x0c\x0d\x0e\x0f\x10\x11\x12\x13\x14\x15\x16\x17\x18\x19\x1a\x1b\x1c\x1d\x1e\x1f\x7f") !=
            std::string_view::npos)
    {
        return false;
    }
    return MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, name.data(), static_cast<int>(name.size()), nullptr, 0) >
           0;
}

// The RNG fills exactly 16 bytes; the casts below preserve the RFC 4122 version/variant bit fields.
[[gsl::suppress("type.1")]] std::optional<std::string> CreateProfileId()
{
    std::array<uint8_t, 16> bytes{};
    if (!BCRYPT_SUCCESS(BCryptGenRandom(nullptr, bytes.data(), static_cast<ULONG>(bytes.size()),
                                        BCRYPT_USE_SYSTEM_PREFERRED_RNG)))
    {
        return std::nullopt;
    }
    // RFC 4122 version 4 and variant bits.
    bytes.at(6) = static_cast<uint8_t>((bytes.at(6) & 0x0FU) | 0x40U);
    bytes.at(8) = static_cast<uint8_t>((bytes.at(8) & 0x3FU) | 0x80U);

    constexpr std::string_view kHex = "0123456789abcdef";
    std::string id;
    id.reserve(36);
    for (size_t index = 0; index < bytes.size(); ++index)
    {
        if (index == 4 || index == 6 || index == 8 || index == 10)
        {
            id.push_back('-');
        }
        id.push_back(kHex.at(bytes.at(index) >> 4));
        id.push_back(kHex.at(bytes.at(index) & 0x0FU));
    }
    return id;
}

void AppendU32(std::vector<std::byte>& bytes, uint32_t value)
{
    for (unsigned shift = 0; shift < 32; shift += 8)
    {
        bytes.push_back(static_cast<std::byte>((value >> shift) & 0xFFU));
    }
}

void AppendText(std::vector<std::byte>& bytes, std::string_view text)
{
    const auto source = std::as_bytes(std::span(text.data(), text.size()));
    bytes.insert(bytes.end(), source.begin(), source.end());
}

bool ReadText(OpenEra::Core::ByteReader& reader, uint32_t length, size_t maximumLength, std::string& text)
{
    if (length == 0 || length > maximumLength)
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
    return true;
}

class ProfileFileLock
{
public:
    explicit ProfileFileLock(const std::filesystem::path& root)
    {
        std::error_code error;
        std::filesystem::create_directories(root, error);
        if (error)
        {
            return;
        }
        const auto path = root / L".profile-store.lock";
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

    ~ProfileFileLock()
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

    ProfileFileLock(const ProfileFileLock&) = delete;
    ProfileFileLock& operator=(const ProfileFileLock&) = delete;
    ProfileFileLock(ProfileFileLock&&) = delete;
    ProfileFileLock& operator=(ProfileFileLock&&) = delete;

    [[nodiscard]] bool Acquired() const noexcept { return m_locked; }

private:
    HANDLE m_handle = INVALID_HANDLE_VALUE;
    OVERLAPPED m_overlapped{};
    bool m_locked = false;
};

template <typename Function>
LocalProfileError WithProfileLock(const std::filesystem::path& root, Function&& function)
{
    try
    {
        const std::scoped_lock processLock(ProcessProfileMutex());
        ProfileFileLock fileLock(root);
        if (!fileLock.Acquired())
        {
            return LocalProfileError::IoError;
        }
        return function();
    }
    catch (const std::bad_alloc&)
    {
        return LocalProfileError::OutOfMemory;
    }
    catch (...)
    {
        return LocalProfileError::IoError;
    }
}

bool ReadFileBytes(const std::filesystem::path& path, std::vector<std::byte>& bytes, LocalProfileError& error)
{
    HANDLE file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                              nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE)
    {
        const DWORD code = GetLastError();
        error = code == ERROR_FILE_NOT_FOUND || code == ERROR_PATH_NOT_FOUND ? LocalProfileError::NotFound
                                                                              : LocalProfileError::IoError;
        return false;
    }

    LARGE_INTEGER length{};
    if (GetFileSizeEx(file, &length) == FALSE)
    {
        CloseHandle(file);
        error = LocalProfileError::IoError;
        return false;
    }
    if (length.QuadPart < 0)
    {
        CloseHandle(file);
        error = LocalProfileError::CorruptData;
        return false;
    }
    static_assert(sizeof(size_t) == sizeof(length.QuadPart));
    const size_t fileBytes = std::bit_cast<size_t>(length.QuadPart);
    if (fileBytes > kMaximumRecordBytes)
    {
        CloseHandle(file);
        error = LocalProfileError::CorruptData;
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
            error = LocalProfileError::IoError;
            return false;
        }
        offset += received;
    }
    CloseHandle(file);
    bytes = std::move(result);
    error = LocalProfileError::Success;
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

    if (!written ||
        MoveFileExW(temporary.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) == FALSE)
    {
        DeleteFileW(temporary.c_str());
        return false;
    }
    return true;
}

std::filesystem::path ProfilesDirectory(const std::filesystem::path& root)
{
    return root / kProfilesDirectory;
}

std::filesystem::path ProfilePath(const std::filesystem::path& root, std::string_view id)
{
    return ProfilesDirectory(root) / std::filesystem::path(std::string(id));
}

LocalProfileError ReadProfile(const std::filesystem::path& path, std::string_view expectedId, LocalProfile& profile)
{
    std::vector<std::byte> bytes;
    LocalProfileError error = LocalProfileError::Success;
    if (!ReadFileBytes(path / L"profile.bin", bytes, error))
    {
        return error;
    }

    OpenEra::Core::ByteReader reader(bytes);
    const auto magic = reader.ReadBytes(kProfileMagic.size());
    const auto version = reader.ReadU32();
    const auto idLength = reader.ReadU32();
    const auto nameLength = reader.ReadU32();
    if (!magic || std::memcmp(magic->data(), kProfileMagic.data(), kProfileMagic.size()) != 0 ||
        !version || *version != kFormatVersion || !idLength || !nameLength)
    {
        return LocalProfileError::CorruptData;
    }

    LocalProfile parsed;
    if (!ReadText(reader, *idLength, 36, parsed.Id) ||
        !ReadText(reader, *nameLength, LocalProfileStore::kMaximumDisplayNameBytes, parsed.DisplayName) ||
        reader.Remaining() != 0 || !ValidProfileId(parsed.Id) || !ValidDisplayName(parsed.DisplayName) ||
        parsed.Id != expectedId)
    {
        return LocalProfileError::CorruptData;
    }
    profile = std::move(parsed);
    return LocalProfileError::Success;
}

// DisplayName is validated to 1..128 UTF-8 bytes before its fixed-width length is serialized.
[[gsl::suppress("type.1")]] LocalProfileError WriteProfile(const std::filesystem::path& path,
                                                        const LocalProfile& profile)
{
    if (!ValidProfileId(profile.Id) || !ValidDisplayName(profile.DisplayName))
    {
        return LocalProfileError::InvalidDisplayName;
    }
    std::vector<std::byte> bytes;
    AppendText(bytes, kProfileMagic);
    AppendU32(bytes, kFormatVersion);
    AppendU32(bytes, 36);
    AppendU32(bytes, static_cast<uint32_t>(profile.DisplayName.size()));
    AppendText(bytes, profile.Id);
    AppendText(bytes, profile.DisplayName);
    return WriteFileAtomically(path / L"profile.bin", bytes) ? LocalProfileError::Success
                                                              : LocalProfileError::IoError;
}

LocalProfileError WriteSelection(const std::filesystem::path& root, std::string_view id)
{
    if (!ValidProfileId(id))
    {
        return LocalProfileError::InvalidProfileId;
    }
    std::vector<std::byte> bytes;
    AppendText(bytes, kSelectionMagic);
    AppendU32(bytes, kFormatVersion);
    AppendU32(bytes, 36);
    AppendText(bytes, id);
    return WriteFileAtomically(root / kSelectionFile, bytes) ? LocalProfileError::Success
                                                              : LocalProfileError::IoError;
}

LocalProfileError ReadSelection(const std::filesystem::path& root, std::string& id)
{
    std::vector<std::byte> bytes;
    LocalProfileError error = LocalProfileError::Success;
    if (!ReadFileBytes(root / kSelectionFile, bytes, error))
    {
        return error;
    }
    OpenEra::Core::ByteReader reader(bytes);
    const auto magic = reader.ReadBytes(kSelectionMagic.size());
    const auto version = reader.ReadU32();
    const auto idLength = reader.ReadU32();
    std::string parsed;
    if (!magic || std::memcmp(magic->data(), kSelectionMagic.data(), kSelectionMagic.size()) != 0 ||
        !version || *version != kFormatVersion || !idLength || *idLength != 36 ||
        !ReadText(reader, *idLength, 36, parsed) || reader.Remaining() != 0 || !ValidProfileId(parsed))
    {
        return LocalProfileError::CorruptData;
    }
    id = std::move(parsed);
    return LocalProfileError::Success;
}
} // namespace

LocalProfileStore::LocalProfileStore(std::filesystem::path root)
{
    if (root.empty())
    {
        throw std::invalid_argument("local profile store root is empty");
    }
    std::error_code error;
    m_root = std::filesystem::absolute(std::move(root), error).lexically_normal();
    if (error)
    {
        throw std::invalid_argument("local profile store root cannot be resolved");
    }
}

LocalProfileError LocalProfileStore::CreateProfile(std::string_view displayName, LocalProfile& profile)
{
    if (!ValidDisplayName(displayName))
    {
        return LocalProfileError::InvalidDisplayName;
    }
    const std::string name(displayName);
    LocalProfile created;
    const auto result = WithProfileLock(m_root,
                                        [&]
                                        {
                                            std::error_code error;
                                            const auto directory = ProfilesDirectory(m_root);
                                            std::filesystem::create_directories(directory, error);
                                            if (error)
                                            {
                                                return LocalProfileError::IoError;
                                            }

                                            for (unsigned attempt = 0; attempt < 16; ++attempt)
                                            {
                                                const auto id = CreateProfileId();
                                                if (!id)
                                                {
                                                    return LocalProfileError::IoError;
                                                }
                                                const auto path = ProfilePath(m_root, *id);
                                                if (std::filesystem::exists(path, error))
                                                {
                                                    if (error)
                                                    {
                                                        return LocalProfileError::IoError;
                                                    }
                                                    continue;
                                                }
                                                if (error)
                                                {
                                                    return LocalProfileError::IoError;
                                                }
                                                std::filesystem::create_directories(path, error);
                                                if (error)
                                                {
                                                    return LocalProfileError::IoError;
                                                }
                                                created = LocalProfile{.Id = *id, .DisplayName = name};
                                                const auto saved = WriteProfile(path, created);
                                                if (saved != LocalProfileError::Success)
                                                {
                                                    std::filesystem::remove_all(path, error);
                                                    return saved;
                                                }
                                                return LocalProfileError::Success;
                                            }
                                            return LocalProfileError::IoError;
                                        });
    if (result == LocalProfileError::Success)
    {
        profile = std::move(created);
    }
    return result;
}

LocalProfileError LocalProfileStore::GetProfile(std::string_view id, LocalProfile& profile) const
{
    if (!ValidProfileId(id))
    {
        return LocalProfileError::InvalidProfileId;
    }
    LocalProfile loaded;
    const std::string profileId(id);
    const auto result = WithProfileLock(m_root,
                                        [&]
                                        {
                                            return ReadProfile(ProfilePath(m_root, profileId), profileId, loaded);
                                        });
    if (result == LocalProfileError::Success)
    {
        profile = std::move(loaded);
    }
    return result;
}

std::optional<std::vector<LocalProfile>> LocalProfileStore::EnumerateProfiles(LocalProfileError& error) const
{
    std::vector<LocalProfile> profiles;
    error = WithProfileLock(m_root,
                            [&]
                            {
                                const auto directory = ProfilesDirectory(m_root);
                                std::error_code filesystemError;
                                if (!std::filesystem::exists(directory, filesystemError))
                                {
                                    return filesystemError ? LocalProfileError::IoError : LocalProfileError::Success;
                                }
                                for (std::filesystem::directory_iterator it(directory, filesystemError), end;
                                     !filesystemError && it != end; it.increment(filesystemError))
                                {
                                    if (!it->is_directory(filesystemError) || filesystemError)
                                    {
                                        continue;
                                    }
                                    const std::string id = it->path().filename().string();
                                    if (!ValidProfileId(id))
                                    {
                                        return LocalProfileError::CorruptData;
                                    }
                                    LocalProfile profile;
                                    const auto loaded = ReadProfile(it->path(), id, profile);
                                    if (loaded != LocalProfileError::Success)
                                    {
                                        return loaded;
                                    }
                                    profiles.push_back(std::move(profile));
                                }
                                if (filesystemError)
                                {
                                    return LocalProfileError::IoError;
                                }
                                std::ranges::sort(profiles, {}, &LocalProfile::Id);
                                return LocalProfileError::Success;
                            });
    if (error != LocalProfileError::Success)
    {
        return std::nullopt;
    }
    return profiles;
}

LocalProfileError LocalProfileStore::SelectProfile(std::string_view id)
{
    if (!ValidProfileId(id))
    {
        return LocalProfileError::InvalidProfileId;
    }
    const std::string profileId(id);
    return WithProfileLock(m_root,
                           [&]
                           {
                               LocalProfile profile;
                               const auto loaded = ReadProfile(ProfilePath(m_root, profileId), profileId, profile);
                               if (loaded != LocalProfileError::Success)
                               {
                                   return loaded;
                               }
                               return WriteSelection(m_root, profileId);
                           });
}

LocalProfileError LocalProfileStore::GetSelectedProfile(LocalProfile& profile) const
{
    LocalProfile selected;
    const auto result = WithProfileLock(m_root,
                                        [&]
                                        {
                                            std::string id;
                                            const auto selection = ReadSelection(m_root, id);
                                            if (selection != LocalProfileError::Success)
                                            {
                                                return selection;
                                            }
                                            const auto loaded = ReadProfile(ProfilePath(m_root, id), id, selected);
                                            return loaded == LocalProfileError::NotFound ? LocalProfileError::CorruptData
                                                                                         : loaded;
                                        });
    if (result == LocalProfileError::Success)
    {
        profile = std::move(selected);
    }
    return result;
}

std::optional<std::filesystem::path> LocalProfileStore::ProfileDirectory(std::string_view id) const
{
    if (!ValidProfileId(id))
    {
        return std::nullopt;
    }
    return ProfilePath(m_root, id);
}
} // namespace OpenEra::Kernel
