// Copyright 2008 Dolphin Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <unordered_map>
#include <vector>

#include "Common/Arm64Emitter.h"
#include "Core/PowerPC/JitCommon/JitCache.h"

class JitBase;

typedef void (*CompiledCode)();

class JitArm64BlockCache : public JitBaseBlockCache
{
public:
  explicit JitArm64BlockCache(JitBase& jit);

  [[nodiscard]] bool Init() override;

  void DestroyBlock(JitBlock& block) override;

  const std::vector<std::pair<u8*, u8*>>& GetRangesToFreeNear() const;
  const std::vector<std::pair<u8*, u8*>>& GetRangesToFreeFar() const;

  void ClearRangesToFree();

  // RG405M: reuse of code from blocks destroyed by icache invalidation, see DestroyBlock.
  void RG405MSetReuse(bool reuse)
  {
    if (m_rg405m_reuse && !reuse)
      RG405MFreeKept();
    m_rg405m_reuse = reuse;
  }
  // Revives the kept code for this key as a new block at em_address (not finalized yet) if the
  // kept block compiled exactly these instructions, or null.
  JitBlock* RG405MRevive(u64 key, u32 em_address, const std::vector<u64>& ops);
  // Key and instructions of the most recently kept block at this effective address, or null.
  const std::vector<u64>* RG405MKeptOps(u32 em_address, u64* key) const
  {
    const auto i = m_rg405m_kept_by_em.find(em_address);
    if (i == m_rg405m_kept_by_em.end())
      return nullptr;
    const auto k = m_rg405m_kept.find(i->second);
    if (k == m_rg405m_kept.end())
      return nullptr;
    *key = i->second;
    return &k->second.ops;
  }
  // Releases the code of all kept blocks (freed on the next code generation).
  bool RG405MFreeKept();

  void WriteLinkBlock(Arm64Gen::ARM64XEmitter& emit, const JitBlock::LinkData& source,
                      const JitBlock* dest = nullptr);

  static constexpr size_t BLOCK_LINK_SIZE = 3 * sizeof(u32);
  static constexpr size_t BLOCK_LINK_FAST_BL_OFFSET = BLOCK_LINK_SIZE - sizeof(u32);

private:
  void WriteLinkBlock(const JitBlock::LinkData& source, const JitBlock* dest) override;
  void WriteDestroyBlock(const JitBlock& block) override;
  void RG405MOnClear() override;

  struct RG405MKeptBlock
  {
    u8* near_begin;
    u8* near_end;
    u8* far_begin;
    u8* far_end;
    u8* normal_entry;
    u32 entry_word;
    std::vector<JitBlock::LinkData> link_data;
    std::vector<u64> ops;
  };
  void RG405MReleaseCode(const RG405MKeptBlock& kept);

  bool m_rg405m_reuse = false;
  std::unordered_map<u64, RG405MKeptBlock> m_rg405m_kept;
  std::unordered_map<u32, u64> m_rg405m_kept_by_em;  // effective address -> key

  std::vector<std::pair<u8*, u8*>> m_ranges_to_free_on_next_codegen_near;
  std::vector<std::pair<u8*, u8*>> m_ranges_to_free_on_next_codegen_far;
};
