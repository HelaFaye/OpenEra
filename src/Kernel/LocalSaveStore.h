#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <map>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace OpenEra::Kernel
{
// Errors from the OpenEra-private local save store. These are not GDK HRESULTs.
enum class LocalSaveError : uint8_t
{
    Success,
    InvalidName,
    InvalidState,
    AlreadyExists,
    NotFound,
    DuplicateBlob,
    UpdateTooLarge,
    QuotaExceeded,
    Conflict,
    CorruptData,
    IoError,
    OutOfMemory,
};

// A local, offline save backend. The supplied directory is already scoped to one
// OpenEra profile and title. Service configuration IDs get separate namespaces
// beneath it; no Xbox identity, service registration, or cloud sync is implied.
//
// Writers publish immutable content-addressed blobs and replace a versioned
// manifest atomically. A title-wide lock serializes reads and writes across
// processes, while optimistic revisions reject updates based on stale snapshots.
class LocalSaveStore
{
public:
    static constexpr uint64_t kMaximumUpdateBytes = uint64_t{16} << 20;
    static constexpr uint64_t kMaximumTitleBytes = uint64_t{256} << 20;
    static constexpr size_t kMaximumNameBytes = 128;

    struct Limits
    {
        uint64_t MaximumUpdateBytes = kMaximumUpdateBytes;
        uint64_t MaximumTitleBytes = kMaximumTitleBytes;
    };

    // Opaque shared implementation state, exposed only so move-only Update
    // instances can safely outlive the LocalSaveStore value that created them.
    struct State;

    class Update
    {
    public:
        Update() noexcept = default;
        ~Update();

        Update(const Update&) = delete;
        Update& operator=(const Update&) = delete;
        Update(Update&& other) noexcept;
        Update& operator=(Update&& other) noexcept;

        // A blob can be written or deleted at most once per update.
        [[nodiscard]] LocalSaveError WriteBlob(std::string_view name, std::span<const std::byte> data);
        [[nodiscard]] LocalSaveError DeleteBlob(std::string_view name);
        [[nodiscard]] LocalSaveError Submit();
        void Abort() noexcept;

        [[nodiscard]] bool IsActive() const noexcept { return m_active; }

    private:
        friend class LocalSaveStore;
        Update(std::shared_ptr<State> state, std::string container, uint64_t revision);

        std::shared_ptr<State> m_state;
        std::string m_container;
        uint64_t m_baseRevision = 0;
        uint64_t m_writtenBytes = 0;
        using ChangeMap = std::map<std::string, std::optional<std::vector<std::byte>>, std::less<>>;
        std::unique_ptr<ChangeMap> m_changes;
        bool m_active = false;
    };

    // The SCID is used only to isolate local namespaces. It does not assert that
    // the SCID is registered with Xbox services. Limits may be lowered for tests
    // or host policy, but cannot exceed the documented defaults.
    LocalSaveStore(const std::filesystem::path& profileTitleDirectory, std::string_view serviceConfigurationId);
    LocalSaveStore(const std::filesystem::path& profileTitleDirectory, std::string_view serviceConfigurationId,
                   Limits limits);

    [[nodiscard]] const std::filesystem::path& ProviderDirectory() const noexcept;
    [[nodiscard]] Limits GetLimits() const noexcept;

    [[nodiscard]] LocalSaveError CreateContainer(std::string_view name);
    [[nodiscard]] LocalSaveError DeleteContainer(std::string_view name);
    [[nodiscard]] std::optional<std::vector<std::string>> EnumerateContainers(LocalSaveError& error) const;
    [[nodiscard]] LocalSaveError GetRemainingQuota(uint64_t& bytes) const;
    [[nodiscard]] std::optional<Update> BeginUpdate(std::string_view container, LocalSaveError& error) const;
    [[nodiscard]] LocalSaveError ReadBlob(std::string_view container, std::string_view name,
                                          std::vector<std::byte>& data) const;

private:
    std::shared_ptr<State> m_state;
};
} // namespace OpenEra::Kernel
