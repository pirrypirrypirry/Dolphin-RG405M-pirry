// Copyright 2014 Dolphin Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include "Core/PowerPC/JitArm64/Jit.h"

#include <cstddef>
#include <optional>
#include <string>

#include "Common/Align.h"
#include "Common/BitSet.h"
#include "Common/CommonFuncs.h"
#include "Common/CommonTypes.h"
#include "Common/Logging/Log.h"
#include "Common/MathUtil.h"
#include "Common/StringUtil.h"
#include "Common/Swap.h"

#include "Core/PowerPC/Gekko.h"
#include "Core/PowerPC/JitArm64/Jit_Util.h"
#include "Core/PowerPC/JitArmCommon/BackPatch.h"
#include "Core/PowerPC/MMU.h"
#include "Core/PowerPC/PowerPC.h"
#include "Core/PowerPC/RG405MPatchedBlocks.h"
#include "Core/System.h"

using namespace Arm64Gen;

void JitArm64::DoBacktrace(uintptr_t access_address, SContext* ctx)
{
  for (int i = 0; i < 30; i += 2)
  {
    ERROR_LOG_FMT(DYNA_REC, "R{}: {:#018x}\tR{}: {:#018x}", i, ctx->CTX_REG(i), i + 1,
                  ctx->CTX_REG(i + 1));
  }

  ERROR_LOG_FMT(DYNA_REC, "R30: {:#018x}\tSP: {:#018x}", ctx->CTX_LR, ctx->CTX_SP);

  ERROR_LOG_FMT(DYNA_REC, "Access Address: {:#018x}", access_address);
  ERROR_LOG_FMT(DYNA_REC, "PC: {:#018x}", ctx->CTX_PC);

  ERROR_LOG_FMT(DYNA_REC, "Memory Around PC");

  std::string pc_memory;
  for (u64 pc = (ctx->CTX_PC - 32); pc < (ctx->CTX_PC + 32); pc += 16)
  {
    pc_memory += fmt::format("{:08x}{:08x}{:08x}{:08x}", Common::swap32(*(u32*)pc),
                             Common::swap32(*(u32*)(pc + 4)), Common::swap32(*(u32*)(pc + 8)),
                             Common::swap32(*(u32*)(pc + 12)));

    ERROR_LOG_FMT(DYNA_REC, "{:#018x}: {:08x} {:08x} {:08x} {:08x}", pc, *(u32*)pc, *(u32*)(pc + 4),
                  *(u32*)(pc + 8), *(u32*)(pc + 12));
  }

  ERROR_LOG_FMT(DYNA_REC, "Full block: {}", pc_memory);
}

void JitArm64::EmitBackpatchRoutine(u32 flags, MemAccessMode mode, ARM64Reg RS, ARM64Reg addr,
                                    BitSet32 gprs_to_push, BitSet32 fprs_to_push,
                                    bool emitting_routine)
{
  const u32 access_size = BackPatchInfo::GetFlagSize(flags);

  if (m_accurate_cpu_cache_enabled)
    mode = MemAccessMode::AlwaysSlowAccess;

  const bool emit_fast_access = mode != MemAccessMode::AlwaysSlowAccess;
  const bool emit_slow_access = mode != MemAccessMode::AlwaysFastAccess;

  bool in_far_code = false;
  const u8* fast_access_start = GetCodePtr();
  std::optional<FixupBranch> slow_access_fixup;

  if (emit_fast_access)
  {
    ARM64Reg memory_base = MEM_REG;
    ARM64Reg memory_offset = addr;

    if (!jo.fastmem)
    {
      const ARM64Reg temp = emitting_routine ? ARM64Reg::W3 : ARM64Reg::W30;

      memory_base = EncodeRegTo64(temp);
      memory_offset = ARM64Reg::W0;

      LSR(temp, addr, PowerPC::BAT_INDEX_SHIFT);
      LDR(memory_base, MEM_REG, ArithOption(temp, true));

      if (emit_slow_access)
      {
        FixupBranch pass = CBNZ(memory_base);
        slow_access_fixup = B();
        SetJumpTarget(pass);
      }

      AND(memory_offset, addr, LogicalImm(PowerPC::BAT_PAGE_SIZE - 1, GPRSize::B64));
    }
    else if (emit_slow_access && emitting_routine)
    {
      const ARM64Reg temp1 = flags & BackPatchInfo::FLAG_STORE ? ARM64Reg::W1 : ARM64Reg::W3;
      const ARM64Reg temp2 = ARM64Reg::W0;

      if (m_rg405m_routine_page_fastmem)
      {
        slow_access_fixup = CheckIfSafeAddressRG405M(addr, temp1, temp2,
                                                     (flags & BackPatchInfo::FLAG_STORE) != 0);
      }
      else
      {
        slow_access_fixup = CheckIfSafeAddress(addr, temp1, temp2);
      }
    }

    if ((flags & BackPatchInfo::FLAG_STORE) && (flags & BackPatchInfo::FLAG_FLOAT))
    {
      ARM64Reg temp = ARM64Reg::D0;
      temp = ByteswapBeforeStore(this, &m_float_emit, temp, EncodeRegToDouble(RS), flags, true);

      m_float_emit.STR(access_size, temp, memory_base, memory_offset);
    }
    else if ((flags & BackPatchInfo::FLAG_LOAD) && (flags & BackPatchInfo::FLAG_FLOAT))
    {
      m_float_emit.LDR(access_size, EncodeRegToDouble(RS), memory_base, memory_offset);

      ByteswapAfterLoad(this, &m_float_emit, EncodeRegToDouble(RS), EncodeRegToDouble(RS), flags,
                        true, false);
    }
    else if (flags & BackPatchInfo::FLAG_STORE)
    {
      ARM64Reg temp = ARM64Reg::W1;
      temp = ByteswapBeforeStore(this, &m_float_emit, temp, RS, flags, true);

      if (flags & BackPatchInfo::FLAG_SIZE_32)
        STR(temp, memory_base, memory_offset);
      else if (flags & BackPatchInfo::FLAG_SIZE_16)
        STRH(temp, memory_base, memory_offset);
      else
        STRB(temp, memory_base, memory_offset);
    }
    else if (flags & BackPatchInfo::FLAG_ZERO_256)
    {
      // This literally only stores 32bytes of zeros to the target address
      ARM64Reg temp = ARM64Reg::X30;
      ADD(temp, memory_base, memory_offset);
      STP(IndexType::Signed, ARM64Reg::ZR, ARM64Reg::ZR, temp, 0);
      STP(IndexType::Signed, ARM64Reg::ZR, ARM64Reg::ZR, temp, 16);
    }
    else
    {
      if (flags & BackPatchInfo::FLAG_SIZE_32)
        LDR(RS, memory_base, memory_offset);
      else if (flags & BackPatchInfo::FLAG_SIZE_16)
        LDRH(RS, memory_base, memory_offset);
      else if (flags & BackPatchInfo::FLAG_SIZE_8)
        LDRB(RS, memory_base, memory_offset);

      ByteswapAfterLoad(this, &m_float_emit, RS, RS, flags, true, false);
    }
  }
  const u8* fast_access_end = GetCodePtr();

  // RG405M: most fastmem accesses never fault, so only record what the slow path needs and emit it
  // on the first fault (RG405MEmitLazySlowAccess). This keeps far code small.
  if (m_rg405m_lazy_slowmem && emit_fast_access && emit_slow_access && jo.fastmem &&
      !emitting_routine && !slow_access_fixup &&
      !m_system.GetPowerPC().GetMemChecks().HasAny())
  {
    const u8* rg405m_exc_exit = nullptr;
    if (jo.memcheck)
    {
      // The exception exit depends on the register cache state, so emit it now into far code:
      // the part of WriteConditionalExceptionExit after the TBZ, with the same SP adjustment as
      // in the slow path body.
      const ARM64Reg temp_gpr = ARM64Reg::W1;
      const ARM64Reg temp_fpr = fprs_to_push[0] ? ARM64Reg::INVALID_REG : ARM64Reg::Q0;
      BitSet32 early = {};
      early[DecodeReg(temp_gpr)] = true;
      if (flags & BackPatchInfo::FLAG_LOAD)
        early[0] = true;
      if ((gprs_to_push & early).Count() & 1)
        early[30] = true;
      const u64 early_push_size = Common::AlignUp(u64((gprs_to_push & early).Count()), 2) * 8;
      SwitchToFarCode();
      rg405m_exc_exit = GetCodePtr();
      if (early_push_size != 0)
        ADDI2R(ARM64Reg::SP, ARM64Reg::SP, early_push_size, temp_gpr);
      gpr.Flush(FlushMode::MaintainState, temp_gpr);
      fpr.Flush(FlushMode::MaintainState, temp_fpr);
      WriteExceptionExit(js.compilerPC, false, true);
      SwitchToNearCode();
    }
    auto rg405m_it = m_fault_to_handler.try_emplace(m_fault_to_handler.end(), fast_access_end);
    FastmemArea& area = rg405m_it->second;
    area.fast_access_code = fast_access_start;
    area.slow_access_code = nullptr;
    area.block_physical_address = js.curBlock ? js.curBlock->physicalAddress : 0;
    area.rg405m_lazy = true;
    area.rg405m_flags = flags;
    area.rg405m_rs = RS;
    area.rg405m_gprs = gprs_to_push;
    area.rg405m_fprs = fprs_to_push;
    area.rg405m_pc = js.compilerPC;
    area.rg405m_exc_exit = rg405m_exc_exit;
    return;
  }

  if (emit_slow_access)
  {
    const bool memcheck = jo.memcheck && !emitting_routine;

    if (emit_fast_access)
    {
      in_far_code = true;
      SwitchToFarCode();

      if (jo.fastmem && !emitting_routine)
      {
        // RG405M: new code is usually emitted at the top, so hint end() for amortized O(1)
        // insertion. Same semantics as operator[].
        auto rg405m_it = m_fault_to_handler.try_emplace(m_fault_to_handler.end(), fast_access_end);
        FastmemArea* fastmem_area = &rg405m_it->second;
        fastmem_area->fast_access_code = fast_access_start;
        fastmem_area->slow_access_code = GetCodePtr();
        fastmem_area->block_physical_address = js.curBlock ? js.curBlock->physicalAddress : 0;
      }
    }

    if (slow_access_fixup)
      SetJumpTarget(*slow_access_fixup);

    RG405MEmitSlowAccessBody(flags, RS, gprs_to_push, fprs_to_push, emitting_routine, memcheck);
  }

  if (in_far_code)
  {
    if (slow_access_fixup)
    {
      FixupBranch done = B();
      SwitchToNearCode();
      SetJumpTarget(done);
    }
    else
    {
      RET(ARM64Reg::X30);
      SwitchToNearCode();
    }
  }
}

void JitArm64::RG405MEmitSlowAccessBody(u32 flags, ARM64Reg RS, BitSet32 gprs_to_push, BitSet32 fprs_to_push,
                                        bool emitting_routine, bool memcheck, const u8* lazy_exc_exit)
{
  const u32 access_size = BackPatchInfo::GetFlagSize(flags);

  const ARM64Reg temp_gpr = ARM64Reg::W1;
  const int temp_gpr_index = DecodeReg(temp_gpr);
  const ARM64Reg temp_fpr = fprs_to_push[0] ? ARM64Reg::INVALID_REG : ARM64Reg::Q0;

  BitSet32 gprs_to_push_early = {};
  if (memcheck)
    gprs_to_push_early[temp_gpr_index] = true;
  if (flags & BackPatchInfo::FLAG_LOAD)
    gprs_to_push_early[0] = true;

  // If we're already pushing one register in the first PushRegisters call, we can push a
  // second one for free. Let's do so, since it might save one instruction in the second
  // PushRegisters call. (Do not do this for caller-saved registers which may be in the register
  // cache, or WriteConditionalExceptionExit won't be able to flush the register cache correctly!)
  if ((gprs_to_push & gprs_to_push_early).Count() & 1)
    gprs_to_push_early[30] = true;

  ABI_PushRegisters(gprs_to_push & gprs_to_push_early);
  ABI_PushRegisters(gprs_to_push & ~gprs_to_push_early);
  m_float_emit.ABI_PushRegisters(fprs_to_push, ARM64Reg::X30);

  // In the case of JitAsm routines, the state we want to store here isn't known
  // when compiling the routine, so the caller has to store it themselves.
  if (!emitting_routine)
    FlushPPCStateBeforeSlowAccess(ARM64Reg::W30, temp_fpr);

  if (flags & BackPatchInfo::FLAG_STORE)
  {
    ARM64Reg src_reg = RS;
    const ARM64Reg dst_reg = access_size == 64 ? ARM64Reg::X1 : ARM64Reg::W1;

    if (flags & BackPatchInfo::FLAG_FLOAT)
    {
      if (access_size == 64)
        m_float_emit.FMOV(dst_reg, EncodeRegToDouble(RS));
      else
        m_float_emit.FMOV(dst_reg, EncodeRegToSingle(RS));

      src_reg = dst_reg;
    }

    if (flags & BackPatchInfo::FLAG_PAIR)
    {
      // Compensate for the Write_ functions swapping the whole write instead of each pair
      SwapPairs(this, dst_reg, src_reg, flags);
      src_reg = dst_reg;
    }

    const bool reverse = (flags & BackPatchInfo::FLAG_REVERSE) != 0;

    if (access_size == 64)
    {
      ABI_CallFunction(reverse ? &PowerPC::WriteU64SwapFromJit : &PowerPC::WriteFromJit<u64>,
                       &m_mmu, src_reg, ARM64Reg::W2);
    }
    else if (access_size == 32)
    {
      ABI_CallFunction(reverse ? &PowerPC::WriteU32SwapFromJit : &PowerPC::WriteFromJit<u32>,
                       &m_mmu, src_reg, ARM64Reg::W2);
    }
    else if (access_size == 16)
    {
      ABI_CallFunction(reverse ? &PowerPC::WriteU16SwapFromJit : &PowerPC::WriteFromJit<u16>,
                       &m_mmu, src_reg, ARM64Reg::W2);
    }
    else
    {
      ABI_CallFunction(&PowerPC::WriteFromJit<u8>, &m_mmu, src_reg, ARM64Reg::W2);
    }
  }
  else if (flags & BackPatchInfo::FLAG_ZERO_256)
  {
    ABI_CallFunction(&PowerPC::ClearDCacheLineFromJit, &m_mmu, ARM64Reg::W1);
  }
  else
  {
    if (access_size == 64)
      ABI_CallFunction(&PowerPC::ReadFromJit<u64>, &m_mmu, ARM64Reg::W1);
    else if (access_size == 32)
      ABI_CallFunction(&PowerPC::ReadFromJit<u32>, &m_mmu, ARM64Reg::W1);
    else if (access_size == 16)
      ABI_CallFunction(&PowerPC::ReadFromJit<u16>, &m_mmu, ARM64Reg::W1);
    else
      ABI_CallFunction(&PowerPC::ReadFromJit<u8>, &m_mmu, ARM64Reg::W1);
  }

  m_float_emit.ABI_PopRegisters(fprs_to_push, ARM64Reg::X30);
  ABI_PopRegisters(gprs_to_push & ~gprs_to_push_early);

  if (memcheck)
  {
    const u64 early_push_count = (gprs_to_push & gprs_to_push_early).Count();
    const u64 early_push_size = Common::AlignUp(early_push_count, 2) * 8;

    if (lazy_exc_exit)
    {
      // Like WriteConditionalExceptionExit, but the exit itself was already emitted into far code.
      LDR(IndexType::Unsigned, temp_gpr, PPC_REG, PPCSTATE_OFF(Exceptions));
      FixupBranch no_exception = TBZ(temp_gpr, MathUtil::IntLog2(EXCEPTION_DSI));
      MOVP2R(EncodeRegTo64(temp_gpr), lazy_exc_exit);
      BR(EncodeRegTo64(temp_gpr));
      SetJumpTarget(no_exception);
    }
    else
    {
      WriteConditionalExceptionExit(EXCEPTION_DSI, temp_gpr, temp_fpr, early_push_size);
    }
  }

  if (flags & BackPatchInfo::FLAG_LOAD)
  {
    ARM64Reg src_reg = access_size == 64 ? ARM64Reg::X0 : ARM64Reg::W0;

    if (flags & BackPatchInfo::FLAG_PAIR)
    {
      // Compensate for the Read_ functions swapping the whole read instead of each pair
      const ARM64Reg dst_reg = flags & BackPatchInfo::FLAG_FLOAT ? src_reg : RS;
      SwapPairs(this, dst_reg, src_reg, flags);
      src_reg = dst_reg;
    }

    if (flags & BackPatchInfo::FLAG_FLOAT)
    {
      if (access_size == 64)
        m_float_emit.FMOV(EncodeRegToDouble(RS), src_reg);
      else
        m_float_emit.FMOV(EncodeRegToSingle(RS), src_reg);

      src_reg = RS;
    }

    ByteswapAfterLoad(this, &m_float_emit, RS, src_reg, flags, false, false);
  }

  ABI_PopRegisters(gprs_to_push & gprs_to_push_early);
}

const u8* JitArm64::RG405MEmitLazySlowAccess(FastmemArea& area)
{
  u8* const start = m_rg405m_lazy_code.GetWritableCodePtr();
  u8* const end = m_rg405m_lazy_code.GetWritableCodeEnd();
  if (end - start < 4096 || m_system.GetPowerPC().GetMemChecks().HasAny())
    return nullptr;
  // Point the main emitter at the on-demand space for a moment. Nothing is being compiled right
  // now, the fault came from JIT code.
  u8* const old_ptr = GetWritableCodePtr();
  u8* const old_end = GetWritableCodeEnd();
  const bool old_failed = HasWriteFailed();
  const u32 old_pc = js.compilerPC;
  SetCodePtr(start, end);
  js.compilerPC = area.rg405m_pc;
  RG405MEmitSlowAccessBody(area.rg405m_flags, area.rg405m_rs, area.rg405m_gprs, area.rg405m_fprs, false,
                           area.rg405m_exc_exit != nullptr, area.rg405m_exc_exit);
  RET(ARM64Reg::X30);
  u8* const new_ptr = GetWritableCodePtr();
  const bool failed = HasWriteFailed();
  FlushIcacheSection(start, new_ptr);
  SetCodePtr(old_ptr, old_end, old_failed);
  js.compilerPC = old_pc;
  if (failed)
    return nullptr;
  m_rg405m_lazy_code.SetCodePtr(new_ptr, end);
  if (end - new_ptr < 256 * 1024)
    m_rg405m_lazy_full = true;
  return start;
}

void JitArm64::FlushPPCStateBeforeSlowAccess(ARM64Reg temp_gpr, ARM64Reg temp_fpr)
{
  // PC is used by memory watchpoints (if enabled), profiling where to insert gather pipe
  // interrupt checks, and printing accurate PC locations in debug logs.
  MOVI2R(temp_gpr, js.compilerPC);
  STR(IndexType::Unsigned, temp_gpr, PPC_REG, PPCSTATE_OFF(pc));

  // Register values can be used by memory watchpoint conditions.
  MemChecks& mem_checks = m_system.GetPowerPC().GetMemChecks();
  if (mem_checks.HasAny())
  {
    gpr.FlushRegisters(mem_checks.GetGPRsUsedInConditions(), FlushMode::MaintainState, temp_gpr);
    fpr.FlushRegisters(mem_checks.GetFPRsUsedInConditions(), FlushMode::MaintainState, temp_fpr);
  }
}

bool JitArm64::HandleFastmemFault(SContext* ctx)
{
  const u8* pc = reinterpret_cast<const u8*>(ctx->CTX_PC);
  auto slow_handler_iter = m_fault_to_handler.upper_bound(pc);

  // no fastmem area found
  if (slow_handler_iter == m_fault_to_handler.end())
    return false;

  const u8* fastmem_area_start = slow_handler_iter->second.fast_access_code;
  const u8* fastmem_area_end = slow_handler_iter->first;

  // no overlapping fastmem area found
  if (pc < fastmem_area_start)
    return false;

  // RG405M: first fault of this access, emit its slow path now.
  if (slow_handler_iter->second.rg405m_lazy && !slow_handler_iter->second.slow_access_code)
  {
    slow_handler_iter->second.slow_access_code = RG405MEmitLazySlowAccess(slow_handler_iter->second);
    if (!slow_handler_iter->second.slow_access_code)
      return false;
  }

  const Common::ScopedJITPageWriteAndNoExecute enable_jit_page_writes;
  ARM64XEmitter emitter(const_cast<u8*>(fastmem_area_start), const_cast<u8*>(fastmem_area_end));

  emitter.BL(slow_handler_iter->second.slow_access_code);

  while (emitter.GetCodePtr() < fastmem_area_end)
    emitter.NOP();

  if (slow_handler_iter->second.block_physical_address != 0)
    RG405MPatchedBlocks::QueuePatchedBlock(slow_handler_iter->second.block_physical_address);
  m_fault_to_handler.erase(slow_handler_iter);

  emitter.FlushIcache();

  ctx->CTX_PC = reinterpret_cast<std::uintptr_t>(fastmem_area_start);
  return true;
}
