#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace OpenEra::Kernel
{
// Results from the OpenEra-local profile catalog. These are not GDK status codes.
enum class LocalProfileError : uint8_t
{
    Success,
    InvalidDisplayName,
    InvalidProfileId,
    AlreadyExists,
    NotFound,
    CorruptData,
    IoError,
    OutOfMemory,
};

struct LocalProfile
{
    std::string Id;          // OpenEra-owned persistent identifier; never an XUID.
    std::string DisplayName; // Local label only; never presented as an Xbox gamertag.
};

// Persistent OpenEra-local profile catalog. Selecting a profile chooses the
// namespace used by OpenEra local settings/saves. It does not authenticate an
// Xbox user, create an XUserHandle, or imply Xbox-services sign-in.
class LocalProfileStore
{
public:
    static constexpr size_t kMaximumDisplayNameBytes = 128;

    explicit LocalProfileStore(const std::filesystem::path& root);

    [[nodiscard]] LocalProfileError CreateProfile(std::string_view displayName, LocalProfile& profile);
    [[nodiscard]] LocalProfileError GetProfile(std::string_view id, LocalProfile& profile) const;
    [[nodiscard]] std::optional<std::vector<LocalProfile>> EnumerateProfiles(LocalProfileError& error) const;

    [[nodiscard]] LocalProfileError SelectProfile(std::string_view id);
    [[nodiscard]] LocalProfileError GetSelectedProfile(LocalProfile& profile) const;

    // A stable directory beneath this catalog root for the given local profile.
    // This path is intended to scope OpenEra-owned data such as LocalSaveStore.
    [[nodiscard]] std::optional<std::filesystem::path> ProfileDirectory(std::string_view id) const;
    [[nodiscard]] const std::filesystem::path& RootDirectory() const noexcept { return m_root; }

private:
    std::filesystem::path m_root;
};
} // namespace OpenEra::Kernel
