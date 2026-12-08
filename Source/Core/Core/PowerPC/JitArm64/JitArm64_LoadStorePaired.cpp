// Copyright 2015 Dolphin Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include "Core/PowerPC/JitArm64/Jit.h"

#include <optional>

#include "Common/Arm64Emitter.h"
#include "Common/BitSet.h"
#include "Common/CommonTypes.h"
#include "Common/StringUtil.h"

#include "Core/Core.h"
#include "Core/CoreTiming.h"
#include "Core/PowerPC/Gekko.h"
#include "Core/PowerPC/JitArm64/JitArm64_RegCache.h"
#include "Core/PowerPC/PPCTables.h"
#include "Core/PowerPC/PowerPC.h"

using namespace Arm64Gen;

void JitArm64::psq_lXX(UGeckoInstruction inst)
{
  INSTRUCTION_START
  JITDISABLE(bJITLoadStorePairedOff);

  // X30 is LR
  // X0 is a temporary
  // X1 is the address
  // X2 is the scale
  // Q0 is the return register
  // Q1 is a temporary
  const s32 offset = inst.SIMM_12;
  const bool indexed = inst.OPCD == 4;
  const bool update = inst.OPCD == 57 || (inst.OPCD == 4 && !!(inst.SUBOP6 & 32));
  const int i = indexed ? inst.Ix : inst.I;
  const int w = indexed ? inst.Wx : inst.W;

  // RG405M: load half of a GQR checked at the block start (type bits 0-2, scale 8-13).
  const bool const_gqr = js.constantGqrValid[i];
  const u32 gqr_value = const_gqr ? js.constantGqr[i] >> 16 : 0;
  const bool no_quant = js.assumeNoPairedQuantize || (const_gqr && (gqr_value & 7) == 0);

  // If fastmem is enabled, the asm routines assume address translation is on.
  FALLBACK_IF(!no_quant && jo.fastmem && !(m_ppc_state.feature_flags & FEATURE_FLAG_MSR_DR));

  gpr.Lock(ARM64Reg::W1, ARM64Reg::W30);
  fpr.Lock(ARM64Reg::Q0);
  if (!no_quant)
  {
    gpr.Lock(ARM64Reg::W0, ARM64Reg::W2, ARM64Reg::W3);
    fpr.Lock(ARM64Reg::Q1);
  }
  else if (jo.memcheck || !jo.fastmem)
  {
    gpr.Lock(ARM64Reg::W0);
  }

  constexpr ARM64Reg type_reg = ARM64Reg::W0;
  constexpr ARM64Reg addr_reg = ARM64Reg::W1;
  constexpr ARM64Reg scale_reg = ARM64Reg::W2;
  ARM64Reg VS = fpr.RW(inst.RS, RegType::Single, false);

  if (inst.RA || update)  // Always uses the register on update
  {
    if (indexed)
      ADD(addr_reg, gpr.R(inst.RA), gpr.R(inst.RB));
    else
      ADDI2R(addr_reg, gpr.R(inst.RA), offset, addr_reg);
  }
  else
  {
    if (indexed)
      MOV(addr_reg, gpr.R(inst.RB));
    else
      MOVI2R(addr_reg, (u32)offset);
  }

  const bool early_update = !jo.memcheck;
  if (update && early_update)
  {
    gpr.BindToRegister(inst.RA, false);
    MOV(gpr.R(inst.RA), addr_reg);
  }

  if (no_quant)
  {
    BitSet32 gprs_in_use = gpr.GetCallerSavedUsed();
    BitSet32 fprs_in_use = fpr.GetCallerSavedUsed();

    // Wipe the registers we are using as temporaries
    if (!update || early_update)
      gprs_in_use[DecodeReg(ARM64Reg::W1)] = false;
    if (jo.memcheck || !jo.fastmem)
      gprs_in_use[DecodeReg(ARM64Reg::W0)] = false;
    fprs_in_use[DecodeReg(ARM64Reg::Q0)] = false;
    if (!jo.memcheck)
      fprs_in_use[DecodeReg(VS)] = false;

    u32 flags = BackPatchInfo::FLAG_LOAD | BackPatchInfo::FLAG_FLOAT | BackPatchInfo::FLAG_SIZE_32;
    if (!w)
      flags |= BackPatchInfo::FLAG_PAIR;

    EmitBackpatchRoutine(flags, MemAccessMode::Auto, VS, EncodeRegTo64(addr_reg), gprs_in_use,
                         fprs_in_use);
  }
  else if (const_gqr)
  {
    FlushPPCStateBeforeSlowAccess(ARM64Reg::W30, ARM64Reg::Q1);

    MOVI2R(scale_reg, (gqr_value >> 8) & 0x3F);
    QuickCallFunction(EncodeRegTo64(type_reg),
                      (w ? single_load_quantized : paired_load_quantized)[gqr_value & 7]);

    WriteConditionalExceptionExit(EXCEPTION_DSI, ARM64Reg::W30, ARM64Reg::Q1);

    m_float_emit.ORR(EncodeRegToDouble(VS), ARM64Reg::D0, ARM64Reg::D0);
  }
  else
  {
    LDR(IndexType::Unsigned, scale_reg, PPC_REG, PPCSTATE_OFF_SPR(SPR_GQR0 + i));

    FlushPPCStateBeforeSlowAccess(ARM64Reg::W30, ARM64Reg::Q1);

    UBFM(type_reg, scale_reg, 16, 18);   // Type
    UBFM(scale_reg, scale_reg, 24, 29);  // Scale

    MOVP2R(ARM64Reg::X30, w ? single_load_quantized : paired_load_quantized);
    LDR(EncodeRegTo64(type_reg), ARM64Reg::X30, ArithOption(EncodeRegTo64(type_reg), true));
    BLR(EncodeRegTo64(type_reg));

    WriteConditionalExceptionExit(EXCEPTION_DSI, ARM64Reg::W30, ARM64Reg::Q1);

    m_float_emit.ORR(EncodeRegToDouble(VS), ARM64Reg::D0, ARM64Reg::D0);
  }

  if (w)
  {
    m_float_emit.FMOV(ARM64Reg::S0, 0x70);  // 1.0 as a Single
    m_float_emit.INS(32, VS, 1, ARM64Reg::Q0, 0);
  }

  const ARM64Reg VS_again = fpr.RW(inst.RS, RegType::Single, true);
  ASSERT(VS == VS_again);

  if (update && !early_update)
  {
    gpr.BindToRegister(inst.RA, false);
    MOV(gpr.R(inst.RA), addr_reg);
  }

  gpr.Unlock(ARM64Reg::W1, ARM64Reg::W30);
  fpr.Unlock(ARM64Reg::Q0);
  if (!no_quant)
  {
    gpr.Unlock(ARM64Reg::W0, ARM64Reg::W2, ARM64Reg::W3);
    fpr.Unlock(ARM64Reg::Q1);
  }
  else if (jo.memcheck || !jo.fastmem)
  {
    gpr.Unlock(ARM64Reg::W0);
  }
}

void JitArm64::psq_stXX(UGeckoInstruction inst)
{
  INSTRUCTION_START
  JITDISABLE(bJITLoadStorePairedOff);

  // X30 is LR
  // X0 is a temporary
  // X1 is the scale
  // X2 is the address
  // Q0 is the store register

  const s32 offset = inst.SIMM_12;
  const bool indexed = inst.OPCD == 4;
  const bool update = inst.OPCD == 61 || (inst.OPCD == 4 && !!(inst.SUBOP6 & 32));
  const int i = indexed ? inst.Ix : inst.I;
  const int w = indexed ? inst.Wx : inst.W;

  // RG405M: quantized stores to the gather pipe. Only sites that wrote the pipe before, so that
  // every direct pipe write is covered by a fifo check. Counts the largest possible size, too many
  // only means an extra check.
  const bool gather_quant = rg405m_paired_store_gather && jo.optimizeGatherPipe &&
                            js.fifoWriteAddresses.TestBit(js.compilerPC / sizeof(UGeckoInstruction)) &&
                            m_mmu.IsOptimizableGatherPipeWrite(0xCC008000);

  // RG405M: store half of a GQR checked at the block start (type bits 0-2, scale 8-13).
  // Pipe writing sites keep the gather routines, the inline float store would take the slow path.
  const bool const_gqr = js.constantGqrValid[i];
  const u32 gqr_value = const_gqr ? js.constantGqr[i] & 0xFFFF : 0;
  const bool no_quant =
      js.assumeNoPairedQuantize || (const_gqr && (gqr_value & 7) == 0 && !gather_quant);

  // If fastmem is enabled, the asm routines assume address translation is on.
  FALLBACK_IF(!no_quant && jo.fastmem && !(m_ppc_state.feature_flags & FEATURE_FLAG_MSR_DR));

  fpr.Lock(ARM64Reg::Q0);
  if (!no_quant)
    fpr.Lock(ARM64Reg::Q1);

  const bool have_single = fpr.IsSingle(inst.RS);

  Arm64FPRCache::ScopedARM64Reg VS =
      fpr.R(inst.RS, have_single ? RegType::Single : RegType::Register);

  if (no_quant)
  {
    if (!have_single)
    {
      auto single_reg = fpr.GetScopedReg();

      if (w)
        m_float_emit.FCVT(32, 64, EncodeRegToDouble(single_reg), EncodeRegToDouble(VS));
      else
        m_float_emit.FCVTN(32, EncodeRegToDouble(single_reg), EncodeRegToDouble(VS));

      VS = std::move(single_reg);
    }
  }
  else
  {
    if (have_single)
    {
      m_float_emit.ORR(ARM64Reg::D0, VS, VS);
    }
    else
    {
      if (w)
        m_float_emit.FCVT(32, 64, ARM64Reg::D0, VS);
      else
        m_float_emit.FCVTN(32, ARM64Reg::D0, VS);
    }
  }

  gpr.Lock(ARM64Reg::W1, ARM64Reg::W2, ARM64Reg::W30);
  if (!no_quant || !jo.fastmem)
    gpr.Lock(ARM64Reg::W0);
  if (!no_quant && !jo.fastmem)
    gpr.Lock(ARM64Reg::W3);

  constexpr ARM64Reg type_reg = ARM64Reg::W0;
  constexpr ARM64Reg scale_reg = ARM64Reg::W1;
  constexpr ARM64Reg addr_reg = ARM64Reg::W2;

  if (inst.RA || update)  // Always uses the register on update
  {
    if (indexed)
      ADD(addr_reg, gpr.R(inst.RA), gpr.R(inst.RB));
    else
      ADDI2R(addr_reg, gpr.R(inst.RA), offset, addr_reg);
  }
  else
  {
    if (indexed)
      MOV(addr_reg, gpr.R(inst.RB));
    else
      MOVI2R(addr_reg, (u32)offset);
  }

  const bool early_update = !jo.memcheck;
  if (update && early_update)
  {
    gpr.BindToRegister(inst.RA, false);
    MOV(gpr.R(inst.RA), addr_reg);
  }

  if (no_quant)
  {
    BitSet32 gprs_in_use = gpr.GetCallerSavedUsed();
    BitSet32 fprs_in_use = fpr.GetCallerSavedUsed();

    // Wipe the registers we are using as temporaries
    gprs_in_use[DecodeReg(ARM64Reg::W1)] = false;
    if (!update || early_update)
      gprs_in_use[DecodeReg(ARM64Reg::W2)] = false;
    if (!jo.fastmem)
      gprs_in_use[DecodeReg(ARM64Reg::W0)] = false;

    u32 flags = BackPatchInfo::FLAG_STORE | BackPatchInfo::FLAG_FLOAT | BackPatchInfo::FLAG_SIZE_32;
    if (!w)
      flags |= BackPatchInfo::FLAG_PAIR;

    // RG405M: run time gather pipe check like in SafeStoreFromReg, for this inline float path.
    // Q0 is locked and unused here, W30 is a locked temporary.
    const bool gather_noq =
        jo.optimizeGatherPipe &&
        js.fifoWriteAddresses.TestBit(js.compilerPC / sizeof(UGeckoInstruction)) &&
        m_rg405m_gather_psnoq && m_mmu.IsOptimizableGatherPipeWrite(0xCC008000);
    const int gather_size = w ? 32 : 64;
    std::optional<FixupBranch> gather_done;
    if (gather_noq)
    {
      MOVI2R(ARM64Reg::W30, 0xCC008000);
      CMP(addr_reg, ARM64Reg::W30);
      FixupBranch not_gather = B(CC_NEQ);

      LDR(IndexType::Unsigned, ARM64Reg::X30, PPC_REG, PPCSTATE_OFF(gather_pipe_ptr));
      m_float_emit.REV32(8, ARM64Reg::D0, EncodeRegToDouble(VS));
      m_float_emit.STR(gather_size, IndexType::Post, ARM64Reg::D0, ARM64Reg::X30, gather_size >> 3);
      STR(IndexType::Unsigned, ARM64Reg::X30, PPC_REG, PPCSTATE_OFF(gather_pipe_ptr));

      gather_done = B();
      SetJumpTarget(not_gather);
    }

    EmitBackpatchRoutine(flags, MemAccessMode::Auto, VS, EncodeRegTo64(addr_reg), gprs_in_use,
                         fprs_in_use);

    if (gather_done)
    {
      SetJumpTarget(*gather_done);
      js.fifoBytesSinceCheck += gather_size >> 3;
    }
  }
  else
  {
    if (!const_gqr)
      LDR(IndexType::Unsigned, scale_reg, PPC_REG, PPCSTATE_OFF_SPR(SPR_GQR0 + i));

    FlushPPCStateBeforeSlowAccess(ARM64Reg::W30, ARM64Reg::Q1);

    if (const_gqr)
    {
      MOVI2R(scale_reg, (gqr_value >> 8) & 0x3F);
    }
    else
    {
      UBFM(type_reg, scale_reg, 0, 2);    // Type
      UBFM(scale_reg, scale_reg, 8, 13);  // Scale
    }

    const u8** table;
    if (gather_quant)
    {
      table = w ? rg405m_single_store_gather : rg405m_paired_store_gather;
      js.fifoBytesSinceCheck += w ? 4 : 8;
    }
    else
    {
      table = w ? single_store_quantized : paired_store_quantized;
    }

    if (const_gqr)
    {
      QuickCallFunction(EncodeRegTo64(type_reg), table[gqr_value & 7]);
    }
    else
    {
      MOVP2R(ARM64Reg::X30, table);
      LDR(EncodeRegTo64(type_reg), ARM64Reg::X30, ArithOption(EncodeRegTo64(type_reg), true));
      BLR(EncodeRegTo64(type_reg));
    }

    WriteConditionalExceptionExit(EXCEPTION_DSI, ARM64Reg::W30, ARM64Reg::Q1);
  }

  if (update && !early_update)
  {
    gpr.BindToRegister(inst.RA, false);
    MOV(gpr.R(inst.RA), addr_reg);
  }

  gpr.Unlock(ARM64Reg::W1, ARM64Reg::W2, ARM64Reg::W30);
  fpr.Unlock(ARM64Reg::Q0);
  if (!no_quant || !jo.fastmem)
    gpr.Unlock(ARM64Reg::W0);
  if (!no_quant && !jo.fastmem)
    gpr.Unlock(ARM64Reg::W3);
  if (!no_quant)
    fpr.Unlock(ARM64Reg::Q1);
}
