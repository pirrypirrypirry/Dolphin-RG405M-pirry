// Copyright 2026 Dolphin Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <array>

#include "Common/CommonTypes.h"

namespace RG405MPatchedBlocks
{
// Physical start addresses of JIT blocks that got a fastmem backpatch, written from the fault
// handler (signal context: fixed array, no allocation) and drained on the CPU thread.
inline std::array<u32, 1024> g_patched_blocks{};
inline u32 g_patched_count = 0;

inline void QueuePatchedBlock(u32 physical_address)
{
  if (g_patched_count < g_patched_blocks.size())
    g_patched_blocks[g_patched_count++] = physical_address;
}
}  // namespace RG405MPatchedBlocks
