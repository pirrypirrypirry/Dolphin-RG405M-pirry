// Copyright 2014 Dolphin Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include "Core/PowerPC/JitArm64/JitArm64Cache.h"

#include <cstring>

#include "Common/CommonTypes.h"
#include "Core/PowerPC/JitArm64/Jit.h"
#include "Core/PowerPC/JitCommon/JitBase.h"

using namespace Arm64Gen;

JitArm64BlockCache::JitArm64BlockCache(JitBase& jit) : JitBaseBlockCache{jit}
{
}

bool JitArm64BlockCache::Init()
{
  ClearRangesToFree();
  return JitBaseBlockCache::Init();
}

void JitArm64BlockCache::WriteLinkBlock(Arm64Gen::ARM64XEmitter& emit,
                                        const JitBlock::LinkData& source, const JitBlock* dest)
{
  const u8* start = emit.GetCodePtr();

  if (!dest)
  {
    emit.MOVI2R(DISPATCHER_PC, source.exitAddress);
    if (source.call)
    {
      if (emit.GetCodePtr() == start + BLOCK_LINK_FAST_BL_OFFSET - sizeof(u32))
        emit.NOP();
      DEBUG_ASSERT(emit.GetCodePtr() == start + BLOCK_LINK_FAST_BL_OFFSET || emit.HasWriteFailed());
      emit.BL(m_jit.GetAsmRoutines()->dispatcher);
    }
    else
    {
      emit.B(m_jit.GetAsmRoutines()->dispatcher);
    }
  }
  else
  {
    if (source.call)
    {
      // The "fast" BL should be the last instruction, so that the return address matches the
      // address that was pushed onto the stack by the function that called WriteLinkBlock
      FixupBranch fast = emit.B(CC_GT);
      emit.B(source.exitFarcode);
      DEBUG_ASSERT(emit.GetCodePtr() == start + BLOCK_LINK_FAST_BL_OFFSET || emit.HasWriteFailed());
      emit.SetJumpTarget(fast);
      emit.BL(dest->normalEntry);
    }
    else
    {
      // Are we able to jump directly to the block?
      s64 block_distance = ((s64)dest->normalEntry - (s64)emit.GetCodePtr()) >> 2;
      if (block_distance >= -0x40000 && block_distance <= 0x3FFFF)
      {
        emit.B(CC_GT, dest->normalEntry);
        emit.B(source.exitFarcode);
      }
      else
      {
        FixupBranch slow = emit.B(CC_LE);
        emit.B(dest->normalEntry);
        emit.SetJumpTarget(slow);
        emit.B(source.exitFarcode);
      }
    }
  }

  // Use a fixed number of instructions so we have enough room for any patching needed later.
  const u8* end = start + BLOCK_LINK_SIZE;
  while (emit.GetCodePtr() < end)
  {
    emit.BRK(101);
    if (emit.HasWriteFailed())
      return;
  }
  ASSERT(emit.GetCodePtr() == end);
}

void JitArm64BlockCache::WriteLinkBlock(const JitBlock::LinkData& source, const JitBlock* dest)
{
  const Common::ScopedJITPageWriteAndNoExecute enable_jit_page_writes;
  u8* location = source.exitPtrs;
  ARM64XEmitter emit(location, location + BLOCK_LINK_SIZE);

  WriteLinkBlock(emit, source, dest);
  emit.FlushIcache();
}

void JitArm64BlockCache::WriteDestroyBlock(const JitBlock& block)
{
  // Only clear the entry point as we might still be within this block.
  ARM64XEmitter emit(block.normalEntry, block.normalEntry + 4);
  const Common::ScopedJITPageWriteAndNoExecute enable_jit_page_writes;
  emit.BRK(0x123);
  emit.FlushIcache();
}

void JitArm64BlockCache::DestroyBlock(JitBlock& block)
{
  // RG405M: keep the code of blocks removed by a non-forced icache invalidation. The
  // entry gets a BRK like every destroyed block, all links are cut, the code space stays in use.
  const bool keep = m_rg405m_reuse && block.rg405m_key != 0 && RG405MKeepingDestroyed();
  u32 entry_word = 0;
  if (keep)
    std::memcpy(&entry_word, block.normalEntry, sizeof(entry_word));

  JitBaseBlockCache::DestroyBlock(block);

  if (keep)
  {
    RG405MKeptBlock kept{block.near_begin, block.near_end, block.far_begin,  block.far_end,
                         block.normalEntry, entry_word,     std::move(block.linkData),
                         std::move(block.rg405m_ops)};
    for (auto& e : kept.link_data)
      e.linkStatus = false;
    m_rg405m_kept_by_em[block.effectiveAddress] = block.rg405m_key;
    const auto [it, inserted] = m_rg405m_kept.try_emplace(block.rg405m_key, std::move(kept));
    if (!inserted)
    {
      RG405MReleaseCode(it->second);
      it->second = std::move(kept);
    }
    if (m_rg405m_kept.size() > 32768)
      RG405MFreeKept();
    return;
  }

  if (block.near_begin != block.near_end)
    m_ranges_to_free_on_next_codegen_near.emplace_back(block.near_begin, block.near_end);
  if (block.far_begin != block.far_end)
    m_ranges_to_free_on_next_codegen_far.emplace_back(block.far_begin, block.far_end);
}

void JitArm64BlockCache::RG405MReleaseCode(const RG405MKeptBlock& kept)
{
  if (kept.near_begin != kept.near_end)
    m_ranges_to_free_on_next_codegen_near.emplace_back(kept.near_begin, kept.near_end);
  if (kept.far_begin != kept.far_end)
    m_ranges_to_free_on_next_codegen_far.emplace_back(kept.far_begin, kept.far_end);
}

bool JitArm64BlockCache::RG405MFreeKept()
{
  if (m_rg405m_kept.empty())
    return false;
  for (const auto& [key, kept] : m_rg405m_kept)
    RG405MReleaseCode(kept);
  m_rg405m_kept.clear();
  m_rg405m_kept_by_em.clear();
  return true;
}

void JitArm64BlockCache::RG405MOnClear()
{
  RG405MFreeKept();
}

JitBlock* JitArm64BlockCache::RG405MRevive(u64 key, u32 em_address, const std::vector<u64>& ops)
{
  const auto it = m_rg405m_kept.find(key);
  if (it == m_rg405m_kept.end())
    return nullptr;
  RG405MKeptBlock& kept = it->second;
  if (kept.ops != ops)
    return nullptr;

  {
    // Undo the BRK that WriteDestroyBlock put on the entry.
    ARM64XEmitter emit(kept.normal_entry, kept.normal_entry + sizeof(u32));
    const Common::ScopedJITPageWriteAndNoExecute enable_jit_page_writes;
    std::memcpy(kept.normal_entry, &kept.entry_word, sizeof(kept.entry_word));
    emit.FlushIcacheSection(kept.normal_entry, kept.normal_entry + sizeof(u32));
  }

  JitBlock* b = AllocateBlock(em_address);
  b->near_begin = kept.near_begin;
  b->near_end = kept.near_end;
  b->far_begin = kept.far_begin;
  b->far_end = kept.far_end;
  b->normalEntry = kept.normal_entry;
  b->linkData = std::move(kept.link_data);
  b->rg405m_key = key;
  b->rg405m_ops = std::move(kept.ops);
  m_rg405m_kept.erase(it);
  if (const auto i = m_rg405m_kept_by_em.find(em_address);
      i != m_rg405m_kept_by_em.end() && i->second == key)
    m_rg405m_kept_by_em.erase(i);
  return b;
}

const std::vector<std::pair<u8*, u8*>>& JitArm64BlockCache::GetRangesToFreeNear() const
{
  return m_ranges_to_free_on_next_codegen_near;
}

const std::vector<std::pair<u8*, u8*>>& JitArm64BlockCache::GetRangesToFreeFar() const
{
  return m_ranges_to_free_on_next_codegen_far;
}

void JitArm64BlockCache::ClearRangesToFree()
{
  m_ranges_to_free_on_next_codegen_near.clear();
  m_ranges_to_free_on_next_codegen_far.clear();
}
