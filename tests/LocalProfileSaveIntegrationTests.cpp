#include <cstddef>
#include <filesystem>
#include <string_view>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "Kernel/LocalProfileStore.h"
#include "Kernel/LocalSaveStore.h"
#include "Support/TempFolder.h"

using OpenEra::Kernel::LocalProfile;
using OpenEra::Kernel::LocalProfileError;
using OpenEra::Kernel::LocalProfileStore;
using OpenEra::Kernel::LocalSaveError;
using OpenEra::Kernel::LocalSaveStore;
using OpenEra::Tests::TempFolder;

namespace
{
std::vector<std::byte> Bytes(std::string_view text)
{
    std::vector<std::byte> result;
    result.reserve(text.size());
    for (const unsigned char value : text)
    {
        result.push_back(static_cast<std::byte>(value));
    }
    return result;
}

std::filesystem::path TitleSaveRoot(const LocalProfileStore& profiles, std::string_view profileId)
{
    const auto profile = profiles.ProfileDirectory(profileId);
    if (!profile)
    {
        return {};
    }
    return *profile / "T" / "t";
}
} // namespace

TEST_CASE("Local save data is isolated by the explicitly selected OpenEra profile", "[kernel][profiles][saves]")
{
    const TempFolder folder("P");
    LocalProfileStore profiles(folder.Path() / "p");

    LocalProfile first;
    LocalProfile second;
    REQUIRE(profiles.CreateProfile("Local player one", first) == LocalProfileError::Success);
    REQUIRE(profiles.CreateProfile("Local player two", second) == LocalProfileError::Success);

    REQUIRE(profiles.SelectProfile(first.Id) == LocalProfileError::Success);
    LocalProfile selected;
    REQUIRE(profiles.GetSelectedProfile(selected) == LocalProfileError::Success);
    CHECK(selected.Id == first.Id);

    // Keep the nested Windows fixture below legacy MAX_PATH; long-path support is a separate gate.
    LocalSaveStore firstSaves(TitleSaveRoot(profiles, selected.Id), "local-service");
    REQUIRE(firstSaves.CreateContainer("campaign") == LocalSaveError::Success);
    LocalSaveError error = LocalSaveError::Success;
    auto update = firstSaves.BeginUpdate("campaign", error);
    REQUIRE(error == LocalSaveError::Success);
    REQUIRE(update.has_value());
    const auto data = Bytes("first-profile-save");
    REQUIRE(update->WriteBlob("slot-1", data) == LocalSaveError::Success);
    REQUIRE(update->Submit() == LocalSaveError::Success);

    REQUIRE(profiles.SelectProfile(second.Id) == LocalProfileError::Success);
    REQUIRE(profiles.GetSelectedProfile(selected) == LocalProfileError::Success);
    CHECK(selected.Id == second.Id);

    LocalSaveStore secondSaves(TitleSaveRoot(profiles, selected.Id), "local-service");
    auto secondContainers = secondSaves.EnumerateContainers(error);
    REQUIRE(error == LocalSaveError::Success);
    REQUIRE(secondContainers.has_value());
    CHECK(secondContainers->empty());
    CHECK(secondSaves.CreateContainer("campaign") == LocalSaveError::Success);

    REQUIRE(profiles.SelectProfile(first.Id) == LocalProfileError::Success);
    REQUIRE(profiles.GetSelectedProfile(selected) == LocalProfileError::Success);
    LocalSaveStore reopenedFirst(TitleSaveRoot(profiles, selected.Id), "local-service");
    std::vector<std::byte> loaded;
    CHECK(reopenedFirst.ReadBlob("campaign", "slot-1", loaded) == LocalSaveError::Success);
    CHECK(loaded == data);
}
