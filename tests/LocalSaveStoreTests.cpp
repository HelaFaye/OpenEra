#include <cstddef>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string_view>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "Kernel/LocalSaveStore.h"
#include "Support/TempFolder.h"

using OpenEra::Kernel::LocalSaveError;
using OpenEra::Kernel::LocalSaveStore;
using OpenEra::Tests::TempFolder;

namespace
{
std::vector<std::byte> Bytes(std::string_view text)
{
    std::vector<std::byte> result(text.size());
    if (!text.empty())
    {
        std::memcpy(result.data(), text.data(), text.size());
    }
    return result;
}
} // namespace

TEST_CASE("The local save store creates containers and commits blobs atomically", "[kernel][saves]")
{
    const TempFolder folder("LocalSaveStore");
    LocalSaveStore store(folder.Path() / "profile" / "title", "service-config");

    CHECK(store.CreateContainer("campaign") == LocalSaveError::Success);
    CHECK(store.CreateContainer("campaign") == LocalSaveError::AlreadyExists);
    CHECK(store.CreateContainer("") == LocalSaveError::InvalidName);

    LocalSaveError error = LocalSaveError::Success;
    auto update = store.BeginUpdate("campaign", error);
    REQUIRE(error == LocalSaveError::Success);
    REQUIRE(update.has_value());

    const auto save = Bytes("slot-one");
    const auto metadata = Bytes("chapter=4");
    CHECK(update->WriteBlob("save.bin", save) == LocalSaveError::Success);
    CHECK(update->WriteBlob("meta.txt", metadata) == LocalSaveError::Success);
    CHECK(update->WriteBlob("save.bin", save) == LocalSaveError::DuplicateBlob);
    CHECK(update->Submit() == LocalSaveError::Success);
    CHECK_FALSE(update->IsActive());

    std::vector<std::byte> loaded;
    CHECK(store.ReadBlob("campaign", "save.bin", loaded) == LocalSaveError::Success);
    CHECK(loaded == save);
    CHECK(store.ReadBlob("campaign", "meta.txt", loaded) == LocalSaveError::Success);
    CHECK(loaded == metadata);

    // Zero-byte blobs have a valid SHA-256 and remain distinct from missing blobs.
    auto emptyUpdate = store.BeginUpdate("campaign", error);
    REQUIRE(error == LocalSaveError::Success);
    REQUIRE(emptyUpdate.has_value());
    CHECK(emptyUpdate->WriteBlob("empty.bin", {}) == LocalSaveError::Success);
    CHECK(emptyUpdate->Submit() == LocalSaveError::Success);
    CHECK(store.ReadBlob("campaign", "empty.bin", loaded) == LocalSaveError::Success);
    CHECK(loaded.empty());
    CHECK(store.ReadBlob("campaign", "missing.bin", loaded) == LocalSaveError::NotFound);

    auto containers = store.EnumerateContainers(error);
    REQUIRE(error == LocalSaveError::Success);
    REQUIRE(containers.has_value());
    CHECK(*containers == std::vector<std::string>{"campaign"});

    auto deletion = store.BeginUpdate("campaign", error);
    REQUIRE(error == LocalSaveError::Success);
    REQUIRE(deletion.has_value());
    CHECK(deletion->DeleteBlob("meta.txt") == LocalSaveError::Success);
    CHECK(deletion->Submit() == LocalSaveError::Success);
    CHECK(store.ReadBlob("campaign", "meta.txt", loaded) == LocalSaveError::NotFound);

    CHECK(store.DeleteContainer("campaign") == LocalSaveError::Success);
    CHECK(store.DeleteContainer("campaign") == LocalSaveError::NotFound);
    containers = store.EnumerateContainers(error);
    REQUIRE(error == LocalSaveError::Success);
    REQUIRE(containers.has_value());
    CHECK(containers->empty());
}

TEST_CASE("Optimistic revisions reject a stale concurrent save update", "[kernel][saves]")
{
    const TempFolder folder("LocalSaveConflict");
    const auto root = folder.Path() / "profile" / "title";
    LocalSaveStore first(root, "service-config");
    LocalSaveStore second(root, "service-config");
    REQUIRE(first.CreateContainer("slot") == LocalSaveError::Success);

    LocalSaveError firstError = LocalSaveError::Success;
    LocalSaveError secondError = LocalSaveError::Success;
    auto firstUpdate = first.BeginUpdate("slot", firstError);
    auto secondUpdate = second.BeginUpdate("slot", secondError);
    REQUIRE(firstError == LocalSaveError::Success);
    REQUIRE(secondError == LocalSaveError::Success);
    REQUIRE(firstUpdate.has_value());
    REQUIRE(secondUpdate.has_value());

    const auto firstData = Bytes("first");
    const auto secondData = Bytes("second");
    REQUIRE(firstUpdate->WriteBlob("save", firstData) == LocalSaveError::Success);
    REQUIRE(secondUpdate->WriteBlob("save", secondData) == LocalSaveError::Success);
    CHECK(firstUpdate->Submit() == LocalSaveError::Success);
    CHECK(secondUpdate->Submit() == LocalSaveError::Conflict);

    std::vector<std::byte> loaded;
    CHECK(first.ReadBlob("slot", "save", loaded) == LocalSaveError::Success);
    CHECK(loaded == firstData);
}

TEST_CASE("Update and title quotas apply cumulatively across service configurations", "[kernel][saves]")
{
    const TempFolder folder("LocalSaveQuota");
    const auto root = folder.Path() / "profile" / "title";
    const LocalSaveStore::Limits limits{.MaximumUpdateBytes = 5, .MaximumTitleBytes = 5};
    LocalSaveStore first(root, "service-a", limits);
    LocalSaveStore second(root, "service-b", limits);
    REQUIRE(first.CreateContainer("slot-a") == LocalSaveError::Success);
    REQUIRE(second.CreateContainer("slot-b") == LocalSaveError::Success);

    uint64_t remaining = 0;
    CHECK(first.GetRemainingQuota(remaining) == LocalSaveError::Success);
    CHECK(remaining == 5);

    LocalSaveError error = LocalSaveError::Success;
    auto update = first.BeginUpdate("slot-a", error);
    REQUIRE(error == LocalSaveError::Success);
    REQUIRE(update.has_value());
    CHECK(update->WriteBlob("a", Bytes("123")) == LocalSaveError::Success);
    CHECK(update->WriteBlob("b", Bytes("456")) == LocalSaveError::UpdateTooLarge);
    CHECK(update->Submit() == LocalSaveError::Success);
    CHECK(first.GetRemainingQuota(remaining) == LocalSaveError::Success);
    CHECK(remaining == 2);
    CHECK(second.GetRemainingQuota(remaining) == LocalSaveError::Success);
    CHECK(remaining == 2);

    auto overQuota = second.BeginUpdate("slot-b", error);
    REQUIRE(error == LocalSaveError::Success);
    REQUIRE(overQuota.has_value());
    CHECK(overQuota->WriteBlob("b", Bytes("456")) == LocalSaveError::Success);
    CHECK(overQuota->Submit() == LocalSaveError::QuotaExceeded);
    CHECK(first.GetRemainingQuota(remaining) == LocalSaveError::Success);
    CHECK(remaining == 2);

    std::vector<std::byte> loaded;
    CHECK(second.ReadBlob("slot-b", "b", loaded) == LocalSaveError::NotFound);
    CHECK(first.ReadBlob("slot-a", "a", loaded) == LocalSaveError::Success);
    CHECK(loaded == Bytes("123"));
}

TEST_CASE("Hashed container and blob names cannot escape the save directory", "[kernel][saves]")
{
    const TempFolder folder("LocalSaveNames");
    LocalSaveStore store(folder.Path() / "profile" / "title", "service-config");
    constexpr std::string_view kContainer = "../../../../escape-container";
    constexpr std::string_view kBlob = "../../../../escape-blob.bin";
    REQUIRE(store.CreateContainer(kContainer) == LocalSaveError::Success);

    LocalSaveError error = LocalSaveError::Success;
    auto update = store.BeginUpdate(kContainer, error);
    REQUIRE(error == LocalSaveError::Success);
    REQUIRE(update.has_value());
    REQUIRE(update->WriteBlob(kBlob, Bytes("safe")) == LocalSaveError::Success);
    REQUIRE(update->Submit() == LocalSaveError::Success);

    std::vector<std::byte> loaded;
    CHECK(store.ReadBlob(kContainer, kBlob, loaded) == LocalSaveError::Success);
    CHECK(loaded == Bytes("safe"));
    CHECK_FALSE(std::filesystem::exists(folder.Path() / "escape-container"));
    CHECK_FALSE(std::filesystem::exists(folder.Path() / "escape-blob.bin"));
    CHECK_FALSE(std::filesystem::exists(folder.Path().parent_path() / "escape-container"));
}

TEST_CASE("A later commit recovers orphaned staged blobs without losing committed data", "[kernel][saves]")
{
    const TempFolder folder("LocalSaveRecovery");
    LocalSaveStore store(folder.Path() / "profile" / "title", "service-config");
    REQUIRE(store.CreateContainer("slot") == LocalSaveError::Success);

    LocalSaveError error = LocalSaveError::Success;
    auto initial = store.BeginUpdate("slot", error);
    REQUIRE(error == LocalSaveError::Success);
    REQUIRE(initial.has_value());
    REQUIRE(initial->WriteBlob("stable", Bytes("committed")) == LocalSaveError::Success);
    REQUIRE(initial->Submit() == LocalSaveError::Success);

    std::filesystem::path blobDirectory;
    for (const auto& entry : std::filesystem::recursive_directory_iterator(store.ProviderDirectory()))
    {
        if (entry.is_directory() && entry.path().filename() == "Blobs")
        {
            blobDirectory = entry.path();
            break;
        }
    }
    REQUIRE_FALSE(blobDirectory.empty());
    const auto orphan = blobDirectory / "orphan.blob";
    {
        std::ofstream stream(orphan, std::ios::binary);
        stream << "unreferenced staged data";
        REQUIRE(stream.good());
    }

    auto next = store.BeginUpdate("slot", error);
    REQUIRE(error == LocalSaveError::Success);
    REQUIRE(next.has_value());
    REQUIRE(next->WriteBlob("next", Bytes("new revision")) == LocalSaveError::Success);
    CHECK(next->Submit() == LocalSaveError::Success);
    CHECK_FALSE(std::filesystem::exists(orphan));

    std::vector<std::byte> loaded;
    CHECK(store.ReadBlob("slot", "stable", loaded) == LocalSaveError::Success);
    CHECK(loaded == Bytes("committed"));
    CHECK(store.ReadBlob("slot", "next", loaded) == LocalSaveError::Success);
    CHECK(loaded == Bytes("new revision"));
}

TEST_CASE("A corrupt provider identity marker prevents access to the save namespace", "[kernel][saves]")
{
    const TempFolder folder("LocalSaveProviderIdentity");
    const auto root = folder.Path() / "profile" / "title";
    LocalSaveStore original(root, "service-config-a");
    REQUIRE(original.CreateContainer("slot") == LocalSaveError::Success);

    const auto marker = original.ProviderDirectory() / "provider.bin";
    {
        std::ofstream stream(marker, std::ios::binary | std::ios::trunc);
        stream << "not a provider identity";
        REQUIRE(stream.good());
    }

    LocalSaveStore other(root, "service-config-a");
    CHECK(other.CreateContainer("other-slot") == LocalSaveError::CorruptData);
    LocalSaveError error = LocalSaveError::Success;
    CHECK_FALSE(other.BeginUpdate("other-slot", error).has_value());
    CHECK(error == LocalSaveError::CorruptData);
}

TEST_CASE("An unmarked provider directory with existing data is not adopted", "[kernel][saves]")
{
    const TempFolder folder("LocalSaveUnmarkedProvider");
    LocalSaveStore store(folder.Path() / "profile" / "title", "service-config");
    std::filesystem::create_directories(store.ProviderDirectory());

    const auto orphan = store.ProviderDirectory() / "orphan.bin";
    {
        std::ofstream stream(orphan, std::ios::binary | std::ios::trunc);
        stream << "unverified save data";
        REQUIRE(stream.good());
    }

    CHECK(store.CreateContainer("slot") == LocalSaveError::CorruptData);
    CHECK(std::filesystem::exists(orphan));
    CHECK_FALSE(std::filesystem::exists(store.ProviderDirectory() / L"provider.bin"));
}

TEST_CASE("The local save store detects modified content instead of returning it", "[kernel][saves]")
{
    const TempFolder folder("LocalSaveCorruption");
    LocalSaveStore store(folder.Path() / "profile" / "title", "service-config");
    REQUIRE(store.CreateContainer("slot") == LocalSaveError::Success);

    LocalSaveError error = LocalSaveError::Success;
    auto update = store.BeginUpdate("slot", error);
    REQUIRE(error == LocalSaveError::Success);
    REQUIRE(update.has_value());
    REQUIRE(update->WriteBlob("save", Bytes("original")) == LocalSaveError::Success);
    REQUIRE(update->Submit() == LocalSaveError::Success);

    bool changed = false;
    for (const auto& entry : std::filesystem::recursive_directory_iterator(store.ProviderDirectory()))
    {
        if (entry.is_regular_file() && entry.path().extension() == ".blob")
        {
            std::ofstream stream(entry.path(), std::ios::binary | std::ios::trunc);
            stream << "tampered";
            changed = static_cast<bool>(stream);
            break;
        }
    }
    REQUIRE(changed);

    std::vector<std::byte> loaded;
    CHECK(store.ReadBlob("slot", "save", loaded) == LocalSaveError::CorruptData);
}

TEST_CASE("Local save updates preserve ownership through noexcept moves", "[kernel][saves]")
{
    const TempFolder folder("LocalSaveUpdateMoves");
    LocalSaveStore store(folder.Path() / "profile" / "title", "service-config");
    REQUIRE(store.CreateContainer("move-construct") == LocalSaveError::Success);
    REQUIRE(store.CreateContainer("move-source") == LocalSaveError::Success);
    REQUIRE(store.CreateContainer("move-target") == LocalSaveError::Success);

    LocalSaveError error = LocalSaveError::Success;
    auto original = store.BeginUpdate("move-construct", error);
    REQUIRE(error == LocalSaveError::Success);
    REQUIRE(original.has_value());
    REQUIRE(original->WriteBlob("saved", Bytes("move-constructed")) == LocalSaveError::Success);

    LocalSaveStore::Update moved(std::move(*original));
    CHECK_FALSE(original->IsActive());
    CHECK(moved.IsActive());
    CHECK(moved.Submit() == LocalSaveError::Success);

    auto source = store.BeginUpdate("move-source", error);
    REQUIRE(error == LocalSaveError::Success);
    REQUIRE(source.has_value());
    REQUIRE(source->WriteBlob("kept", Bytes("move-assigned")) == LocalSaveError::Success);

    auto target = store.BeginUpdate("move-target", error);
    REQUIRE(error == LocalSaveError::Success);
    REQUIRE(target.has_value());
    REQUIRE(target->WriteBlob("discarded", Bytes("aborted")) == LocalSaveError::Success);

    *target = std::move(*source);
    CHECK_FALSE(source->IsActive());
    CHECK(target->IsActive());
    CHECK(target->Submit() == LocalSaveError::Success);

    std::vector<std::byte> loaded;
    CHECK(store.ReadBlob("move-construct", "saved", loaded) == LocalSaveError::Success);
    CHECK(loaded == Bytes("move-constructed"));
    // Moving an Update transfers the complete transaction, including its container identity.
    CHECK(store.ReadBlob("move-source", "kept", loaded) == LocalSaveError::Success);
    CHECK(loaded == Bytes("move-assigned"));
    CHECK(store.ReadBlob("move-target", "kept", loaded) == LocalSaveError::NotFound);
    CHECK(store.ReadBlob("move-target", "discarded", loaded) == LocalSaveError::NotFound);
}
