#include <array>
#include <bit>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <span>
#include <thread>
#include <tuple>

#include <Windows.h>
#include <catch2/catch_test_macros.hpp>

#include "Kernel/PhysicalMemory.h"
#include "Kernel/ShimModule.h"
#include "Kernel/StorageShims.h"

using OpenEra::Kernel::FromShimProc;
using OpenEra::Kernel::PhysicalMemory;
using OpenEra::Kernel::RegisterStorageShims;
using OpenEra::Kernel::ShimRegistry;

namespace
{
constexpr uint64_t kZlib = 1;
constexpr uint64_t kPageDestination = uint64_t{1} << 21;
constexpr uint64_t kMemorySource = uint64_t{1} << 22;
constexpr size_t kRecordedSlots = 64;
constexpr size_t kPageBytes = 0x1'0000;
constexpr uint16_t kDestinationOffset = 0xFFFD;

using Method = uint64_t (*)(void*, uint64_t, uint64_t, uint64_t, uint64_t) noexcept;
using GetFactoryFunction = HRESULT WINAPI(const GUID*, void**);

// The public DSTORAGE_REQUEST union occupies 16 bytes. The six bytes after
// DestinationPageOffset are its alignment padding on the x64 ABI.
struct alignas(8) StorageRequest
{
    uint64_t Options = 0;
    uint64_t Destination = 0;
    uint16_t DestinationPageOffset = 0;
    std::array<std::byte, 6> DestinationPadding{};
    uint32_t DestinationSize = 0;
    uint64_t Source = 0;
    uint64_t Offset = 0;
    uint32_t SourceSize = 0;
    uint32_t IntermediateSize = 0;
    uint64_t CancellationTag = 0;
    uint64_t Name = 0;
};
static_assert(offsetof(StorageRequest, DestinationPageOffset) == 0x10);
static_assert(offsetof(StorageRequest, DestinationSize) == 0x18);
static_assert(offsetof(StorageRequest, Source) == 0x20);
static_assert(offsetof(StorageRequest, SourceSize) == 0x30);
static_assert(sizeof(StorageRequest) == 0x48);

uint64_t Invoke(void* object, size_t slot, uint64_t first = 0, uint64_t second = 0, uint64_t third = 0,
                uint64_t fourth = 0)
{
    const auto* const methods = *static_cast<const Method* const*>(object);
    const std::span<const Method> table(methods, kRecordedSlots);
    return table.subspan(slot).front()(object, first, second, third, fourth);
}

class PageAllocation
{
public:
    PageAllocation()
        : m_memory(PhysicalMemory::Instance())
        , m_allocated(m_memory.Allocate(m_pages, false))
    {
    }

    ~PageAllocation()
    {
        if (m_view != nullptr)
        {
            std::ignore = m_memory.Release(m_view);
        }
        if (m_allocated != 0)
        {
            std::ignore = m_memory.Free(std::span<const uint64_t>(m_pages).first(m_allocated));
        }
    }

    PageAllocation(const PageAllocation&) = delete;
    PageAllocation& operator=(const PageAllocation&) = delete;
    PageAllocation(PageAllocation&&) = delete;
    PageAllocation& operator=(PageAllocation&&) = delete;

    [[nodiscard]] uint64_t Allocated() const noexcept { return m_allocated; }
    [[nodiscard]] std::span<const uint64_t> Numbers() const noexcept { return m_pages; }

    void* Map()
    {
        REQUIRE(m_view == nullptr);
        m_view = m_memory.Reserve(m_pages.size() * kPageBytes, kPageBytes, false, 0);
        REQUIRE(m_view != nullptr);
        REQUIRE(m_memory.Map(m_view, m_pages.size(), m_pages));
        return m_view;
    }

    bool ReleaseView() noexcept
    {
        if (m_view == nullptr)
        {
            return true;
        }
        if (!m_memory.Release(m_view))
        {
            return false;
        }
        m_view = nullptr;
        return true;
    }

    bool Free() noexcept
    {
        if (m_allocated == 0)
        {
            return true;
        }
        if (!m_memory.Free(std::span<const uint64_t>(m_pages).first(m_allocated)))
        {
            return false;
        }
        m_allocated = 0;
        return true;
    }

private:
    PhysicalMemory& m_memory;
    std::array<uint64_t, 2> m_pages{};
    uint64_t m_allocated = 0;
    void* m_view = nullptr;
};

class QueueFixture
{
public:
    QueueFixture()
    {
        REQUIRE(RegisterStorageShims(m_shims, nullptr));
        const auto resolved = m_shims.Resolve("XCRDAPI.dll", "DStorageGetFactory");
        REQUIRE(resolved.has_value());

        auto* const getFactory = FromShimProc<GetFactoryFunction>(resolved->Export->Proc);
        const GUID iid{};
        REQUIRE(getFactory(&iid, &m_factory) == S_OK);
        REQUIRE(m_factory != nullptr);

        // SourceType=MEMORY, Capacity=4, default priority, no optional name.
        const std::array<uint64_t, 4> description{1, 4, 0, 1};
        REQUIRE(Invoke(m_factory, 10, std::bit_cast<uint64_t>(description.data()), std::bit_cast<uint64_t>(&iid),
                       std::bit_cast<uint64_t>(&m_queue)) == 0);
        REQUIRE(m_queue != nullptr);
        REQUIRE(Invoke(m_factory, 5, 1, 0, std::bit_cast<uint64_t>(&iid), std::bit_cast<uint64_t>(&m_status)) == 0);
        REQUIRE(m_status != nullptr);
    }

    ~QueueFixture()
    {
        if (m_queue != nullptr)
        {
            std::ignore = Invoke(m_queue, 8);
        }
    }

    QueueFixture(const QueueFixture&) = delete;
    QueueFixture& operator=(const QueueFixture&) = delete;
    QueueFixture(QueueFixture&&) = delete;
    QueueFixture& operator=(QueueFixture&&) = delete;

    void SubmitAndWait(const StorageRequest& request)
    {
        REQUIRE(Invoke(m_queue, 3, std::bit_cast<uint64_t>(&request)) == 0);
        REQUIRE(Invoke(m_queue, 4, std::bit_cast<uint64_t>(m_status), 0) == 0);
        REQUIRE(Invoke(m_queue, 6) == 0);

        const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
        while (Invoke(m_status, 3) == 0 && std::chrono::steady_clock::now() < deadline)
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
        REQUIRE(Invoke(m_status, 3) == 1);
        CHECK(Invoke(m_status, 4) == 0);
    }

private:
    ShimRegistry m_shims;
    void* m_factory = nullptr;
    void* m_queue = nullptr;
    void* m_status = nullptr;
};

void CheckPhysicalPageRequest(std::span<const std::byte> source, std::span<const std::byte> expected, bool zlib,
                              uint32_t sourceSize, uint32_t destinationSize)
{
    if (!PhysicalMemory::Supported())
    {
        SKIP("physical-page placeholders are not supported on this Windows version");
    }

    PageAllocation pages;
    REQUIRE(pages.Allocated() == pages.Numbers().size());

    auto* const initial = static_cast<std::byte*>(pages.Map());
    std::memset(initial, 0xA5, pages.Numbers().size() * kPageBytes);
    REQUIRE(pages.ReleaseView());

    QueueFixture queue;
    StorageRequest request{};
    request.Options = kMemorySource | kPageDestination | (zlib ? kZlib : 0);
    request.Destination = std::bit_cast<uint64_t>(pages.Numbers().data());
    request.DestinationPageOffset = kDestinationOffset;
    request.DestinationSize = destinationSize;
    request.Source = std::bit_cast<uint64_t>(source.data());
    request.SourceSize = sourceSize;
    queue.SubmitAndWait(request);

    const auto* const written = static_cast<const std::byte*>(pages.Map());
    const std::span<const std::byte> writtenBytes(written, pages.Numbers().size() * kPageBytes);
    const size_t offset = kDestinationOffset;
    CHECK(writtenBytes.subspan(offset - 1).front() == std::byte{0xA5});
    for (size_t index = 0; index < expected.size(); ++index)
    {
        CHECK(writtenBytes.subspan(offset + index).front() == expected.subspan(index).front());
    }
    CHECK(writtenBytes.subspan(offset + expected.size()).front() == std::byte{0xA5});
    REQUIRE(pages.ReleaseView());
    CHECK(pages.Free());
}
} // namespace

TEST_CASE("DirectStorage raw physical-page requests complete through the registered queue shim",
          "[storage][physical][shim]")
{
    constexpr std::array kSource = {std::byte{0x10}, std::byte{0x11}, std::byte{0x12}, std::byte{0x13},
                                    std::byte{0x14}, std::byte{0x15}, std::byte{0x16}, std::byte{0x17}};
    CheckPhysicalPageRequest(kSource, kSource, false, 8, 8);
}

TEST_CASE("DirectStorage zlib physical-page requests complete through the registered queue shim",
          "[storage][physical][shim]")
{
    constexpr std::array kCompressed = {std::byte{0x78}, std::byte{0x9C}, std::byte{0xCB}, std::byte{0x48},
                                        std::byte{0xCD}, std::byte{0xC9}, std::byte{0xC9}, std::byte{0x07},
                                        std::byte{0x00}, std::byte{0x06}, std::byte{0x2C}, std::byte{0x02},
                                        std::byte{0x15}};
    constexpr std::array kExpected = {std::byte{0x68}, std::byte{0x65}, std::byte{0x6C}, std::byte{0x6C},
                                      std::byte{0x6F}};
    CheckPhysicalPageRequest(kCompressed, kExpected, true, 13, 5);
}
