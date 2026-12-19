#include "StorageTransfer.h"

#include <bit>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <new>
#include <utility>

#include <Windows.h>

#include "Kernel/PhysicalMemory.h"

namespace OpenEra::Kernel
{
namespace
{
constexpr int32_t kOk = 0;
constexpr int32_t kInvalidArgument = std::bit_cast<int32_t>(0x8007'0057U);
constexpr int32_t kFail = std::bit_cast<int32_t>(0x8000'4005U);

int32_t FromWin32(DWORD error) noexcept
{
    return error == ERROR_SUCCESS ? kFail
                                  : std::bit_cast<int32_t>(0x8007'0000U | (error & 0xFFFFU));
}
} // namespace

int32_t WritePhysicalPageDestination(PhysicalMemory& physicalMemory, std::span<const uint64_t> pages,
                                     uint64_t pageOffset, std::span<const std::byte> data) noexcept
{
    constexpr uint64_t kPageBytes = PhysicalMemory::kPageBytes;
    if (data.empty())
    {
        return kOk;
    }
    if (pageOffset >= kPageBytes || data.size() > std::numeric_limits<uint64_t>::max() - pageOffset)
    {
        return kInvalidArgument;
    }

    const uint64_t dataBytes{data.size()};
    const uint64_t coveredBytes = pageOffset + dataBytes;
    const uint64_t pageCount = (coveredBytes / kPageBytes) + static_cast<uint64_t>(coveredBytes % kPageBytes != 0);
    if (pageCount == 0 || pageCount > pages.size() ||
        pageCount > std::numeric_limits<size_t>::max() / kPageBytes)
    {
        return kInvalidArgument;
    }

    const size_t pageCountSize{pageCount};
    const auto destinationPages = pages.first(pageCountSize);
    for (const uint64_t page : destinationPages)
    {
        if (page == 0 || page % PhysicalMemory::kFramesPerPage != 0)
        {
            return kInvalidArgument;
        }
    }
    if (!PhysicalMemory::Supported())
    {
        return FromWin32(ERROR_NOT_SUPPORTED);
    }

    void* reservation = nullptr;
    try
    {
        const uint64_t reservationBytes = pageCount * kPageBytes;
        reservation = physicalMemory.Reserve(reservationBytes, kPageBytes, false, 0);
        if (reservation == nullptr)
        {
            return FromWin32(GetLastError());
        }

        if (!physicalMemory.Map(reservation, pageCount, destinationPages))
        {
            const DWORD error = GetLastError();
            std::ignore = physicalMemory.Release(reservation);
            return FromWin32(error);
        }

        const size_t reservationSize{reservationBytes};
        const size_t pageOffsetSize{pageOffset};
        const std::span<std::byte> mapped(static_cast<std::byte*>(reservation), reservationSize);
        std::memcpy(mapped.subspan(pageOffsetSize, data.size()).data(), data.data(), data.size());
        if (!physicalMemory.Release(reservation))
        {
            return FromWin32(GetLastError());
        }
        return kOk;
    }
    catch (const std::bad_alloc&)
    {
        if (reservation != nullptr)
        {
            try
            {
                std::ignore = physicalMemory.Release(reservation);
            }
            catch (...) // NOLINT(bugprone-empty-catch): releasing a failed temporary mapping is best effort.
            {
            }
        }
        return std::bit_cast<int32_t>(0x8007'000EU); // E_OUTOFMEMORY
    }
    catch (...)
    {
        if (reservation != nullptr)
        {
            try
            {
                std::ignore = physicalMemory.Release(reservation);
            }
            catch (...) // NOLINT(bugprone-empty-catch): reservation release is best effort after another failure.
            {
            }
        }
        return kFail;
    }
}
} // namespace OpenEra::Kernel
