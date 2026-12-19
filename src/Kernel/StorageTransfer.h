#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

namespace OpenEra::Kernel
{
class PhysicalMemory;

// Writes a DirectStorage destination described by a 64 KiB physical-page list.
// The page numbers use the XMem frame-number representation (multiples of 16).
// Returns S_OK or an HRESULT_FROM_WIN32-compatible error.
[[nodiscard]] int32_t WritePhysicalPageDestination(PhysicalMemory& physicalMemory,
                                                   std::span<const uint64_t> pages,
                                                   uint64_t pageOffset,
                                                   std::span<const std::byte> data) noexcept;
} // namespace OpenEra::Kernel
