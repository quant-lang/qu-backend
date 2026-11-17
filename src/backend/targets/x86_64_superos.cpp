#include "backend/target.h"
#include "backend/code_emitter.h"

namespace quant::codegen {
    namespace {
        // SUPER OS: a small x86-64 hobby OS with a ring-3 userland.
        //
        // ABI:
        //   ELF64 executable, non-PIE, loaded at 0x400000.
        //   Syscalls: int 0x80, number in RAX, args in
        //   RDI, RSI, RDX, R10, R8, R9, result in RAX.
        //
        // Syscall numbers:
        //   0  read(fd, buf, len)
        //   1  write(fd, buf, len)
        //   9  mmap(addr, len, prot, flags, fd, off)
        //   11 munmap(addr, len)
        //   12 sbrk(increment)
        //   24 yield()
        //   39 getpid()
        //   60 exit(code)
        class X64SuperOsTarget final : public Target {
        public:
            std::string_view name() const override {
                return "x86_64-superos";
            }

            mc::TargetArch arch() const override {
                return mc::TargetArch::X86_64;
            }

            mc::TargetOS os() const override {
                return mc::TargetOS::SuperOS;
            }

            mc::TargetAbi abi() const override {
                return mc::TargetAbi::SysV;
            }

            mc::ObjectFormat object_format() const override {
                return mc::ObjectFormat::ELF;
            }

            uint64_t image_base() const override {
                return 0x400000;
            }

            void emit_entry(CodeEmitter& out, const std::string& entry_name) const override {
                auto& text = out.x86();
                text.call_rel32(entry_name);
                text.mov_r64_r64(x86::RDI, x86::RAX);
                text.mov_r64_imm(x86::RAX, 60);   // SYS_EXIT
                text.int80();
            }

            void emit_exit(CodeEmitter& out, int value) const override {
                auto& text = out.x86();
                text.mov_r64_imm(x86::RDI, value);
                text.mov_r64_imm(x86::RAX, 60);   // SYS_EXIT
                text.int80();
            }

            void emit_mem_reserve(CodeEmitter& out, uint64_t size) const override {
                auto& text = out.x86();
                // mmap(0, size, PROT_READ|PROT_WRITE, MAP_PRIVATE|MAP_ANONYMOUS, -1, 0)
                text.mov_r64_imm(x86::RDI, 0);
                text.mov_r64_imm(x86::RSI, size);
                text.mov_r64_imm(x86::RDX, 3);
                text.mov_r64_imm(x86::R10, 0x22);
                text.mov_r64_imm(x86::R8, -1);
                text.mov_r64_imm(x86::R9, 0);
                text.mov_r64_imm(x86::RAX, 9);
                text.int80();
            }

            void emit_mem_release(CodeEmitter& out) const override {
                auto& text = out.x86();
                text.mov_r64_imm(x86::RAX, 11);   // SYS_MUNMAP
                text.int80();
            }

            bool supports_syscalls() const override {
                return true;
            }

            void emit_syscall(CodeEmitter& out, uint64_t ir_number) const override {
                auto& text = out.x86();
                text.mov_r64_r64(x86::R10, x86::RCX);
                text.mov_r64_imm(x86::RAX, static_cast<int64_t>(map_syscall(ir_number)));
                text.int80();
                text.ret();
            }

            uint64_t map_syscall(uint64_t ir_number) const override {
                return ir_number;
            }

            void declare_runtime_imports(CodeEmitter&) const override {}

            bool entry_emitted_first() const override {
                return false;
            }

            std::string_view stdlib_root() const override {
                return "std/superos";
            }

            bool load_format_runtime() const override {
                return true;
            }

            bool validate_syscall(uint64_t n) const override {
                switch (n) {
                    case 0:  // read
                    case 1:  // write
                    case 9:  // mmap
                    case 11: // munmap
                    case 12: // sbrk
                    case 24: // yield
                    case 39: // getpid
                    case 60: // exit
                        return true;
                    default:
                        return false;
                }
            }

            std::string syscall_abi_name() const override { return "SUPER OS"; }

            std::string syscall_surface() const override {
                return "0=read, 1=write, 9=mmap, 11=munmap, 12=sbrk, "
                       "24=yield, 39=getpid, 60=exit";
            }

            LinkSpec link_spec() const override {
                return {"", "ld.lld",
                        "--image-base=0x400000 -static -z noexecstack",
                        true, false};
            }

            std::string static_stdlib_name() const override {
                return "";
            }
        };
    } // namespace

    const Target* make_x86_64_superos() {
        static const X64SuperOsTarget target;
        return &target;
    }
} // namespace quant::codegen
