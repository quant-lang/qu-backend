#include "backend/abi.h"
#include <cstdlib>

namespace quant::codegen::mc {
namespace {

constexpr AbiReg gpr(uint8_t id) noexcept {
    return {AbiRegClass::Gpr, id};
}

constexpr AbiReg vec(uint8_t id) noexcept {
    return {AbiRegClass::Vec, id};
}

constexpr uint64_t reg_bit(uint8_t id) noexcept {
    return id < 64 ? (uint64_t{1} << id) : 0;
}

constexpr uint64_t reg_range(uint8_t first, uint8_t last) noexcept {
    uint64_t mask = 0;

    for (uint8_t id = first; id <= last; ++id)
        mask |= reg_bit(id);

    return mask;
}

AbiInfo make_sysv_abi() noexcept {
    AbiInfo a{};

    a.abi = TargetAbi::SysV;
    a.arch = TargetArch::X86_64;

    // RDI, RSI, RDX, RCX, R8, R9
    a.int_args = {gpr(7), gpr(6), gpr(2), gpr(1), gpr(8), gpr(9)};
    a.int_arg_count = 6;

    // XMM0-XMM7
    a.fp_args = {vec(0), vec(1), vec(2), vec(3), vec(4), vec(5), vec(6), vec(7)};
    a.fp_arg_count = 8;

    // RAX, RDX
    a.int_ret = {gpr(0), gpr(2)};
    a.int_ret_count = 2;

    // XMM0, XMM1
    a.fp_ret = {vec(0),vec(1)};
    a.fp_ret_count = 2;

    /*
     * Large memory results:
     *   caller passes hidden result pointer in RDI.
     *   callee returns the same pointer in RAX.
     */
    a.sret.reg = gpr(7);          // RDI
    a.sret.returns_pointer = true;
    a.sret.return_reg = gpr(0);   // RAX

    /*
     * Caller-saved:
     *   RAX RCX RDX RSI RDI R8-R11
     *
     * Callee-saved:
     *   RBX RBP R12-R15
     *
     * RSP is reserved.
     */
    a.caller_saved_gpr = reg_bit(0) | reg_bit(1) | reg_bit(2) | reg_bit(6) | reg_bit(7) | reg_range(8, 11);

    a.callee_saved_gpr = reg_bit(3) | reg_bit(5) | reg_range(12, 15);

    a.reserved_gpr = reg_bit(4); // RSP

    // All XMM registers are caller-saved.
    a.caller_saved_vec = reg_range(0, 15);

    a.stack_alignment = 16;

    // The return address has already been pushed.
    a.entry_sp_mod_alignment = 8;

    // [RSP+0] = return address, [RSP+8] = first stack argument.
    a.first_stack_arg_offset = 8;

    // SysV AMD64 red zone.
    a.red_zone = 128;

    // SysV variadic calls:
    // AL = number of XMM registers used for vector arguments.
    a.varargs_count_reg = gpr(0); // RAX / AL
    a.varargs_count_in_low_byte = true;
    a.varargs_vec_reg_limit = 8;

    return a;
}

AbiInfo make_win64_abi() noexcept {
    AbiInfo a{};

    a.abi = TargetAbi::Win64;
    a.arch = TargetArch::X86_64;

    /*
     * Positional argument registers:
     *   slot 0 -> RCX / XMM0
     *   slot 1 -> RDX / XMM1
     *   slot 2 -> R8  / XMM2
     *   slot 3 -> R9  / XMM3
     *
     * The actual selector must choose the register class
     * matching the argument type.
     */
    a.int_args = {gpr(1), gpr(2), gpr(8), gpr(9)};
    a.int_arg_count = 4;

    a.fp_args = {vec(0), vec(1), vec(2), vec(3)};
    a.fp_arg_count = 4;

    a.int_ret = {gpr(0)};
    a.int_ret_count = 1;

    a.fp_ret = {vec(0)};
    a.fp_ret_count = 1;

    /*
     * Large memory results:
     *   hidden result pointer occupies slot 0, therefore RCX.
     *   the pointer is also returned in RAX.
     */
    a.sret.reg = gpr(1);          // RCX
    a.sret.returns_pointer = true;
    a.sret.return_reg = gpr(0);   // RAX

    /*
     * Caller-saved:
     *   RAX RCX RDX R8-R11
     *   XMM0-XMM5
     *
     * Callee-saved:
     *   RBX RBP RSI RDI R12-R15
     *   XMM6-XMM15
     *
     * RSP is reserved.
     */
    a.caller_saved_gpr = reg_bit(0) | reg_bit(1) | reg_bit(2) | reg_range(8, 11);

    a.callee_saved_gpr = reg_bit(3) | reg_bit(5) | reg_bit(6) | reg_bit(7) | reg_range(12, 15);

    a.reserved_gpr = reg_bit(4); // RSP

    a.caller_saved_vec = reg_range(0, 5);
    a.callee_saved_vec = reg_range(6, 15);
    a.callee_saved_vec_bits = 128;

    a.stack_alignment = 16;
    a.entry_sp_mod_alignment = 8;

    /*
     * [RSP+0]  = return address
     * [RSP+8]  = shadow space
     * [RSP+40] = first stack argument
     */
    a.first_stack_arg_offset = 40;
    a.shadow_space = 32;

    return a;
}

AbiInfo make_aapcs64_abi() noexcept {
    AbiInfo a{};

    a.abi = TargetAbi::AAPCS64;
    a.arch = TargetArch::AARCH64;


    // X0-X7
    a.int_args = {gpr(0),gpr(1),gpr(2),gpr(3), gpr(4), gpr(5), gpr(6), gpr(7)};
    a.int_arg_count = 8;

    // V0-V7
    a.fp_args = {vec(0),vec(1),vec(2),vec(3),vec(4),vec(5),vec(6),vec(7)};
    a.fp_arg_count = 8;

    // X0-X1
    a.int_ret = {gpr(0),gpr(1)};
    a.int_ret_count = 2;

    // V0-V3
    a.fp_ret = {vec(0),vec(1),vec(2),vec(3)};
    a.fp_ret_count = 4;

    /*
     * Large memory results use X8 as the hidden result pointer.
     */
    a.sret.reg = gpr(8);          // X8
    a.sret.returns_pointer = false;
    a.sret.return_reg = gpr(0);   // X0

    /*
     * Caller-saved:
     *   X0-X17, X30 (LR)
     *
     * Callee-saved:
     *   X19-X29
     *
     * X18 is platform-reserved.
     */
    a.caller_saved_gpr = reg_range(0, 17) | reg_bit(30);

    a.callee_saved_gpr = reg_range(19, 29);

    a.reserved_gpr = reg_bit(18);

    /*
     * V0-V7 and V16-V31 are caller-saved.
     * V8-V15 are callee-saved, but only their low 64 bits
     * are required to be preserved.
     */
    a.caller_saved_vec = reg_range(0, 7) | reg_range(16, 31);

    a.callee_saved_vec = reg_range(8, 15);
    a.callee_saved_vec_bits = 64;

    a.stack_alignment = 16;
    a.entry_sp_mod_alignment = 0;

    // First stack argument is at SP on entry.
    a.first_stack_arg_offset = 0;

    return a;
}

SyscallAbiInfo make_linux_x86_64_syscall_abi() noexcept {
    SyscallAbiInfo a{};

    a.arch = TargetArch::X86_64;
    a.os = TargetOS::Linux;
    a.instruction = SyscallInstruction::Syscall;

    // RAX = syscall number.
    a.number_reg = gpr(0);

    /*
     * RDI, RSI, RDX, R10, R8, R9
     *
     * Note that the fourth syscall argument uses R10,
     * not RCX as in the normal SysV function ABI.
     */
    a.args = {gpr(7), gpr(6), gpr(2), gpr(10), gpr(8), gpr(9)};
    a.arg_count = 6;

    a.return_reg = gpr(0); // RAX

    /*
     * syscall destroys RCX and R11.
     * RAX contains the result.
     */
    a.clobbered_gpr = reg_bit(0) |  // RAX
                      reg_bit(1) |  // RCX
                      reg_bit(11);  // R11

    return a;
}

SyscallAbiInfo make_linux_aarch64_syscall_abi() noexcept {
    SyscallAbiInfo a{};

    a.arch = TargetArch::AARCH64;
    a.os = TargetOS::Linux;
    a.instruction = SyscallInstruction::Svc;

    // X8 = syscall number.
    a.number_reg = gpr(8);

    // X0-X5 = arguments.
    a.args = {gpr(0),gpr(1),gpr(2),gpr(3),gpr(4),gpr(5)};
    a.arg_count = 6;

    a.return_reg = gpr(0); // X0

    // Result is returned in X0.
    a.clobbered_gpr = reg_bit(0);

    return a;
}

const AbiInfo kSysVAbi = make_sysv_abi();
const AbiInfo kWin64Abi = make_win64_abi();
const AbiInfo kAAPCS64Abi = make_aapcs64_abi();

const SyscallAbiInfo kLinuxX86_64SyscallAbi = make_linux_x86_64_syscall_abi();
const SyscallAbiInfo kLinuxAArch64SyscallAbi = make_linux_aarch64_syscall_abi();

} // namespace

const AbiInfo& sysv_abi() {
    return kSysVAbi;
}

const AbiInfo& win64_abi() {
    return kWin64Abi;
}

const AbiInfo& aapcs64_abi() {
    return kAAPCS64Abi;
}

const AbiInfo& abi_info(TargetAbi abi, TargetArch arch) {
    switch (abi) {
        case TargetAbi::SysV:
            if (arch == TargetArch::X86_64)
                return kSysVAbi;
            break;

        case TargetAbi::Win64:
            if (arch == TargetArch::X86_64)
                return kWin64Abi;
            break;

        case TargetAbi::AAPCS64:
            if (arch == TargetArch::AARCH64)
                return kAAPCS64Abi;
            break;
    }

    /*
     * Invalid ABI/architecture combinations are programmer errors.
     * Returning a valid ABI here would hide backend bugs.
     */
    std::fprintf(stderr, "invalid ABI/arch combination: abi=%u arch=%u\n",
                 static_cast<unsigned>(abi), static_cast<unsigned>(arch));
    std::abort();
}

const SyscallAbiInfo* syscall_abi_info(TargetArch arch, TargetOS os) {
    if (os != TargetOS::Linux)
        return nullptr;

    switch (arch) {
        case TargetArch::X86_64: return &kLinuxX86_64SyscallAbi;
        case TargetArch::AARCH64: return &kLinuxAArch64SyscallAbi;
        case TargetArch::Unknown: return nullptr;
    }

    return nullptr;
}

const SyscallAbiInfo& linux_x86_64_syscall_abi() {
    return kLinuxX86_64SyscallAbi;
}

const SyscallAbiInfo& linux_aarch64_syscall_abi() {
    return kLinuxAArch64SyscallAbi;
}

} // namespace quant::codegen::mc