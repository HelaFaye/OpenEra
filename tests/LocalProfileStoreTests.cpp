#include <algorithm>
#include <filesystem>
#include <fstream>
#include <string>
#include <string_view>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "Kernel/LocalProfileStore.h"
#include "Support/TempFolder.h"

using OpenEra::Kernel::LocalProfile;
using OpenEra::Kernel::LocalProfileError;
using OpenEra::Kernel::LocalProfileStore;
using OpenEra::Tests::TempFolder;

namespace
{
bool IsUuidV4(std::string_view id)
{
    if (id.size() != 36 || id.at(8) != '-' || id.at(13) != '-' || id.at(18) != '-' || id.at(23) != '-' ||
        id.at(14) != '4' || (id.at(19) != '8' && id.at(19) != '9' && id.at(19) != 'a' && id.at(19) != 'b'))
    {
        return false;
    }
    constexpr std::string_view kHex = "0123456789abcdef";
    for (size_t index = 0; index < id.size(); ++index)
    {
        if (index != 8 && index != 13 && index != 18 && index != 23 &&
            kHex.find(id.at(index)) == std::string_view::npos)
        {
            return false;
        }
    }
    return true;
}
} // namespace

TEST_CASE("OpenEra local profiles persist and require explicit selection", "[kernel][profiles]")
{
    const TempFolder folder("LocalProfileStore");
    const auto root = folder.Path() / "profile-catalog";
    LocalProfileStore store(root);

    LocalProfileError error = LocalProfileError::Success;
    auto profiles = store.EnumerateProfiles(error);
    REQUIRE(error == LocalProfileError::Success);
    REQUIRE(profiles.has_value());
    CHECK(profiles->empty());

    LocalProfile selected;
    CHECK(store.GetSelectedProfile(selected) == LocalProfileError::NotFound);

    LocalProfile first;
    LocalProfile second;
    REQUIRE(store.CreateProfile("Local player one", first) == LocalProfileError::Success);
    REQUIRE(store.CreateProfile("Local player two", second) == LocalProfileError::Success);
    CHECK(IsUuidV4(first.Id));
    CHECK(IsUuidV4(second.Id));
    CHECK(first.Id != second.Id);
    CHECK(first.DisplayName == "Local player one");
    CHECK(second.DisplayName == "Local player two");

    LocalProfile loaded;
    CHECK(store.GetProfile(first.Id, loaded) == LocalProfileError::Success);
    CHECK(loaded.Id == first.Id);
    CHECK(loaded.DisplayName == first.DisplayName);
    CHECK(store.ProfileDirectory(first.Id) == root / "Profiles" / first.Id);
    CHECK_FALSE(store.ProfileDirectory("../outside").has_value());

    profiles = store.EnumerateProfiles(error);
    REQUIRE(error == LocalProfileError::Success);
    REQUIRE(profiles.has_value());
    REQUIRE(profiles->size() == 2);
    CHECK(std::ranges::find(*profiles, first.Id, &LocalProfile::Id) != profiles->end());
    CHECK(std::ranges::find(*profiles, second.Id, &LocalProfile::Id) != profiles->end());

    REQUIRE(store.SelectProfile(first.Id) == LocalProfileError::Success);
    CHECK(store.GetSelectedProfile(selected) == LocalProfileError::Success);
    CHECK(selected.Id == first.Id);

    // A new store instance observes the same explicit selection and profile metadata.
    LocalProfileStore reopened(root);
    CHECK(reopened.GetSelectedProfile(selected) == LocalProfileError::Success);
    CHECK(selected.Id == first.Id);
    REQUIRE(reopened.SelectProfile(second.Id) == LocalProfileError::Success);
    CHECK(store.GetSelectedProfile(selected) == LocalProfileError::Success);
    CHECK(selected.Id == second.Id);
}

TEST_CASE("Local profile names and identifiers are validated", "[kernel][profiles]")
{
    const TempFolder folder("LocalProfileValidation");
    LocalProfileStore store(folder.Path() / "catalog");
    LocalProfile profile;

    CHECK(store.CreateProfile("", profile) == LocalProfileError::InvalidDisplayName);
    CHECK(store.CreateProfile(std::string(LocalProfileStore::kMaximumDisplayNameBytes + 1, 'x'), profile) ==
          LocalProfileError::InvalidDisplayName);
    CHECK(store.CreateProfile(std::string("bad\x01name", 8), profile) == LocalProfileError::InvalidDisplayName);
    CHECK(store.CreateProfile(std::string("\xC3\x28", 2), profile) == LocalProfileError::InvalidDisplayName);
    CHECK(store.GetProfile("../outside", profile) == LocalProfileError::InvalidProfileId);
    CHECK(store.SelectProfile("../outside") == LocalProfileError::InvalidProfileId);
    CHECK_FALSE(store.ProfileDirectory("../outside").has_value());

    REQUIRE(store.CreateProfile("Valid local label", profile) == LocalProfileError::Success);
    CHECK(store.GetProfile(std::string(36, 'a'), profile) == LocalProfileError::InvalidProfileId);
    CHECK(store.SelectProfile(std::string(36, 'a')) == LocalProfileError::InvalidProfileId);
}

TEST_CASE("Corrupted local profile metadata fails closed", "[kernel][profiles]")
{
    const TempFolder folder("LocalProfileCorruption");
    const auto root = folder.Path() / "catalog";
    LocalProfileStore store(root);

    LocalProfile profile;
    REQUIRE(store.CreateProfile("Local profile", profile) == LocalProfileError::Success);
    const auto profileFile = *store.ProfileDirectory(profile.Id) / "profile.bin";
    {
        std::ofstream stream(profileFile, std::ios::binary | std::ios::trunc);
        stream << "not an OpenEra profile record";
        REQUIRE(stream.good());
    }

    LocalProfile loaded;
    CHECK(store.GetProfile(profile.Id, loaded) == LocalProfileError::CorruptData);
    CHECK(store.SelectProfile(profile.Id) == LocalProfileError::CorruptData);

    LocalProfileError error = LocalProfileError::Success;
    CHECK_FALSE(store.EnumerateProfiles(error).has_value());
    CHECK(error == LocalProfileError::CorruptData);
}

TEST_CASE("Corrupted selection metadata never selects an arbitrary profile", "[kernel][profiles]")
{
    const TempFolder folder("LocalProfileSelectionCorruption");
    const auto root = folder.Path() / "catalog";
    LocalProfileStore store(root);

    LocalProfile profile;
    REQUIRE(store.CreateProfile("Local profile", profile) == LocalProfileError::Success);
    REQUIRE(store.SelectProfile(profile.Id) == LocalProfileError::Success);
    {
        std::ofstream stream(root / "selected-profile.bin", std::ios::binary | std::ios::trunc);
        stream << "invalid selection record";
        REQUIRE(stream.good());
    }

    LocalProfile selected;
    CHECK(store.GetSelectedProfile(selected) == LocalProfileError::CorruptData);
}
