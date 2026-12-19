#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <span>

#include <catch2/catch_test_macros.hpp>

#include "Kernel/PhysicalMemory.h"
#include "Kernel/StorageTransfer.h"

using OpenEra::Kernel::PhysicalMemory;
using OpenEra::Kernel::WritePhysicalPageDestination;

namespace
{
constexpr uint64_t kPageBytes = PhysicalMemory::kPageBytes;
}

TEST_CASE("DirectStorage writes a destination across physical-page boundaries", "[storage][physical]")
{
    if (!PhysicalMemory::Supported())
    {
        SKIP("physical-page placeholders are not supported on this Windows version");
    }

    PhysicalMemory physical;
    std::array<uint64_t, 2> pages{};
    REQUIRE(physical.Allocate(pages, false) == pages.size());

    void* const initial = physical.Reserve(2 * kPageBytes, kPageBytes, false, 0);
    REQUIRE(initial != nullptr);
    REQUIRE(physical.Map(initial, pages.size(), pages));
    std::memset(initial, 0xA5, static_cast<size_t>(2 * kPageBytes));
    REQUIRE(physical.Release(initial));

    constexpr std::array kData = {std::byte{0x10}, std::byte{0x11}, std::byte{0x12}, std::byte{0x13}, std::byte{0x14},
                                      std::byte{0x15}, std::byte{0x16}, std::byte{0x17}, std::byte{0x18}, std::byte{0x19},
                                      std::byte{0x1A}};
    CHECK(WritePhysicalPageDestination(physical, pages, kPageBytes - 3, kData) == 0);

    void* const verify = physical.Reserve(2 * kPageBytes, kPageBytes, false, 0);
    REQUIRE(verify != nullptr);
    REQUIRE(physical.Map(verify, pages.size(), pages));
    const std::span<const std::byte> bytes(static_cast<const std::byte*>(verify), 2 * kPageBytes);
    const std::span<const std::byte> expected(kData);
    CHECK(bytes.subspan(kPageBytes - 4).front() == std::byte{0xA5});
    for (size_t index = 0; index < expected.size(); ++index)
    {
        CHECK(bytes.subspan(kPageBytes - 3 + index).front() == expected.subspan(index).front());
    }
    CHECK(bytes.subspan(kPageBytes - 3 + expected.size()).front() == std::byte{0xA5});
    REQUIRE(physical.Release(verify));
    CHECK(physical.Free(pages));
}

TEST_CASE("DirectStorage physical-page destinations reject invalid page lists and offsets", "[storage][physical]")
{
    std::array<std::byte, 4> data = {std::byte{0x01}, std::byte{0x02}, std::byte{0x03}, std::byte{0x04}};
    PhysicalMemory physical;

    const std::array<uint64_t, 1> zeroPage = {0};
    CHECK(WritePhysicalPageDestination(physical, zeroPage, 0, data) ==
          std::bit_cast<int32_t>(0x8007'0057U));
    CHECK(WritePhysicalPageDestination(physical, zeroPage, kPageBytes, data) ==
          std::bit_cast<int32_t>(0x8007'0057U));
    CHECK(WritePhysicalPageDestination(physical, std::span<const uint64_t>{}, 0, data) ==
          std::bit_cast<int32_t>(0x8007'0057U));
    CHECK(WritePhysicalPageDestination(physical, zeroPage, 0, {}) == 0);

    const std::array<uint64_t, 1> misalignedPage = {1};
    CHECK(WritePhysicalPageDestination(physical, misalignedPage, 0, data) ==
          std::bit_cast<int32_t>(0x8007'0057U));

    if (PhysicalMemory::Supported())
    {
        const std::array<uint64_t, 1> unknownPage = {
            std::numeric_limits<uint64_t>::max() & ~(PhysicalMemory::kFramesPerPage - 1)};
        CHECK(WritePhysicalPageDestination(physical, unknownPage, 0, data) ==
              std::bit_cast<int32_t>(0x8007'0057U));
    }
}
