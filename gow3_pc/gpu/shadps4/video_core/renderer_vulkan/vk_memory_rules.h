// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <algorithm>
#include <cstdint>
#include <span>

namespace Vulkan {

/// The texture cache's pressure mark: 85% of the driver's current budget.
inline uint64_t MemoryPressureMark(uint64_t budget) {
    return budget / 100 * 85;
}

/// Whether the spare image block keeper may open a new block: not while the driver's usage is at
/// or above the pressure mark. A budget of 0 (no VK_EXT_memory_budget reading) leaves it allowed.
inline bool SpareBlockAllowed(uint64_t usage, uint64_t budget) {
    return budget == 0 || usage < MemoryPressureMark(budget);
}

/// One driver allocation of the buffer arenas (sparse binding), as the give-back rule sees it.
struct ArenaMemoryEntry {
    uint64_t bound_blocks = 0;       ///< blocks bound to an arena range (in use)
    uint64_t quarantined_blocks = 0; ///< blocks whose unbind is not submitted yet
    uint64_t free_blocks = 0;        ///< blocks in free runs (unbind submitted)
    bool handing_out = false;        ///< the reserve's current chunk: more of it is handed out
    bool free = false;               ///< out: the allocation goes back to the driver
};

/// Chooses which arena allocations go back to the driver. Only one with nothing bound, nothing in
/// quarantine and not the reserve's current chunk can go; they go, the most free blocks first,
/// while the free runs together hold more than `keep_blocks` (so at most that much stays for
/// reuse, unless the rest belongs to allocations still partly in use).
inline void ChooseArenaMemoryToFree(std::span<ArenaMemoryEntry> entries, uint64_t total_free_blocks,
                                    uint64_t keep_blocks) {
    for (ArenaMemoryEntry& entry : entries) {
        entry.free = false;
    }
    while (total_free_blocks > keep_blocks) {
        ArenaMemoryEntry* best = nullptr;
        for (ArenaMemoryEntry& entry : entries) {
            if (!entry.free && !entry.bound_blocks && !entry.quarantined_blocks &&
                !entry.handing_out && entry.free_blocks &&
                (!best || entry.free_blocks > best->free_blocks)) {
                best = &entry;
            }
        }
        if (!best) {
            break;
        }
        best->free = true;
        total_free_blocks -= std::min(total_free_blocks, best->free_blocks);
    }
}

} // namespace Vulkan
