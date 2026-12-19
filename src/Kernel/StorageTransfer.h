#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

namespace OpenEra::Kernel
{
class PhysicalMemory;

// Writes a DirectStorage destination described by a 64 KiB physical-page list.
// The public request uses 64-KiB page numbers. OpenEra's PhysicalMemory implementation represents
// each 64-KiB page as sixteen 4-KiB frame units; its internal multiple-of-16 check is not a separate
// Microsoft API encoding.
// Returns S_OK or an HRESULT_FROM_WIN32-compatible error.
[[nodiscard]] int32_t WritePhysicalPageDestination(PhysicalMemory& physicalMemory, std::span<const uint64_t> pages,
                                                   uint64_t pageOffset, std::span<const std::byte> data) noexcept;
} // namespace OpenEra::Kernel
