#pragma once

#include "mc.h"

#include <array>
#include <cstdint>

namespace quant::codegen::mc {

/*
 * Register IDs:
 *
 * x86-64 GPR:
 *   RAX=0 RCX=1 RDX=2 RBX=3 RSP=4 RBP=5 RSI=6 RDI=7
 *   R8=8 ... R15=15
 *
 * AArch64 GPR:
 *   X0-X30
 *
 * Vector registers:
 *   x86-64: XMM0-XMM15
 *   AArch64: V0-V31
 */
enum class AbiRegClass : uint8_t {
    Gpr,
    Vec,
};

struct AbiReg {
    AbiRegClass cls = AbiRegClass::Gpr;
    uint8_t id = 0;
};


struct AbiSRetInfo {
    AbiReg reg{};
    bool returns_pointer = false;
    AbiReg return_reg{};
};

struct AbiInfo {
    TargetAbi abi = TargetAbi::SysV;
    TargetArch arch = TargetArch::Unknown;


    std::array<AbiReg, 8> int_args{};
    uint8_t int_arg_count = 0;

    std::array<AbiReg, 8> fp_args{};
    uint8_t fp_arg_count = 0;

    std::array<AbiReg, 2> int_ret{};
    uint8_t int_ret_count = 0;

    std::array<AbiReg, 4> fp_ret{};
    uint8_t fp_ret_count = 0;

    AbiSRetInfo sret{};

    // Bit N represents architectural register N.
    uint64_t caller_saved_gpr = 0;
    uint64_t callee_saved_gpr = 0;
    uint64_t reserved_gpr = 0;

    uint64_t caller_saved_vec = 0;
    uint64_t callee_saved_vec = 0;

    // Number of low bits preserved in callee-saved vector registers.
    uint8_t callee_saved_vec_bits = 0;

    uint8_t stack_alignment = 16;

    // SP % stack_alignment at function entry.
    uint8_t entry_sp_mod_alignment = 0;

    // Offset from entry SP to the first stack argument.
    uint16_t first_stack_arg_offset = 0;

    // Windows x64 home/shadow space.
    uint16_t shadow_space = 0;

    // x86-64 SysV red zone.
    uint16_t red_zone = 0;

    // Used by the SysV AMD64 variadic calling convention.
    AbiReg varargs_count_reg{};
    bool varargs_count_in_low_byte = false;
    uint8_t varargs_vec_reg_limit = 0;
};

const AbiInfo& abi_info(TargetAbi abi, TargetArch arch);

const AbiInfo& sysv_abi();
const AbiInfo& win64_abi();
const AbiInfo& aapcs64_abi();

/*
 * System-call ABI is separate from the normal function-call ABI.
 */
enum class SyscallInstruction : uint8_t {
    Syscall,
    Svc,
};

struct SyscallAbiInfo {
    TargetArch arch = TargetArch::Unknown;
    TargetOS os = TargetOS::Unknown;

    SyscallInstruction instruction = SyscallInstruction::Syscall;

    AbiReg number_reg{};
    std::array<AbiReg, 6> args{};
    uint8_t arg_count = 0;

    AbiReg return_reg{};

    // Registers destroyed by the syscall instruction/interface.
    uint64_t clobbered_gpr = 0;
    uint64_t clobbered_vec = 0;
};

const SyscallAbiInfo* syscall_abi_info(TargetArch arch,TargetOS os);

const SyscallAbiInfo& linux_x86_64_syscall_abi();
const SyscallAbiInfo& linux_aarch64_syscall_abi();

} // namespace quant::codegen::mc