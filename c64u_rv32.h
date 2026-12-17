// c64u_rv32.h - an RV32IM interpreter with the semantics of rvlite.
// Ported to C++ from UE2-C64U-Emulator by Jondalar (GPL-3.0-or-later),
// crates/rv32/src/lib.rs, commit f5f8cbe, with the same choices and the
// same lines of the rvlite VHDL by Gideon cited there.

#pragma once
#include <cstdint>

namespace rv32 {

enum class Exit { Stepped, Interrupt, Wfi, Ebreak, Illegal };

constexpr uint16_t MSTATUS = 0x300, MISA = 0x301, MIE = 0x304, MTVEC = 0x305, MSCRATCH = 0x340, MEPC = 0x341, MCAUSE = 0x342,
                   MTVAL = 0x343, MIP = 0x344, MARCHID = 0xF12, MIMPID = 0xF13;
constexpr uint32_t MSTATUS_MIE = 1u << 3, MSTATUS_MPIE = 1u << 7, MIE_MEIE = 1u << 11, MIP_MEIP = 1u << 11;
constexpr uint32_t MISA_VALUE = 0x40000100u, MARCHID_VALUE = 0x13u, MIMPID_VALUE = 0x475A0001u;
constexpr uint32_t MCAUSE_MEI = 0x8000000Bu, MCAUSE_ECALL_M = 11, MCAUSE_BREAKPOINT = 3, MCAUSE_ILLEGAL = 2;
constexpr uint32_t MSTATUS_STORED = MSTATUS_MIE | MSTATUS_MPIE;

struct Csrs {
    uint32_t mstatus = 0, mie = 0, mtvec = 0, mscratch = 0, mepc = 0, mcause = 0, mtval = 0;
};


template <class Bus>
struct Cpu {
    uint32_t x[32] = {0};
    uint32_t pc = 0;
    Csrs csr;
    bool meip = false;
    uint64_t insns = 0;
    uint32_t illegal_insn = 0;

    explicit Cpu(uint32_t entry) : pc(entry) {}

    Exit step(Bus& bus) {
        if (meip && (csr.mie & MIE_MEIE) && (csr.mstatus & MSTATUS_MIE)) {
            trap(MCAUSE_MEI);
            return Exit::Interrupt;
        }
        const uint32_t p = pc;
        const uint32_t insn = bus.fetch(p);
        insns++;
        const uint32_t rd = (insn >> 7) & 31, f3 = (insn >> 12) & 7;
        const uint32_t rs1 = x[(insn >> 15) & 31], rs2 = x[(insn >> 20) & 31];
        const uint32_t imm_i = (uint32_t)((int32_t)insn >> 20);
        uint32_t next = p + 4;
        switch (insn & 0x7f) {
        case 0x03: {
            const uint32_t a = rs1 + imm_i;
            switch (f3) {
            case 0: x[rd] = (uint32_t)(int32_t)(int8_t)bus.read8(a); break;
            case 1: x[rd] = (uint32_t)(int32_t)(int16_t)bus.read16(a); break;
            case 4: x[rd] = bus.read8(a); break;
            case 5: x[rd] = bus.read16(a); break;
            default: x[rd] = bus.read32(a); break;
            }
            break;
        }
        case 0x0f: break;
        case 0x13: {
            const uint32_t sh = (insn >> 20) & 31;
            switch (f3) {
            case 0: x[rd] = rs1 + imm_i; break;
            case 1: x[rd] = rs1 << sh; break;
            case 2: x[rd] = (int32_t)rs1 < (int32_t)imm_i; break;
            case 3: x[rd] = rs1 < imm_i; break;
            case 4: x[rd] = rs1 ^ imm_i; break;
            case 5: x[rd] = (insn & (1u << 30)) ? (uint32_t)((int32_t)rs1 >> sh) : rs1 >> sh; break;
            case 6: x[rd] = rs1 | imm_i; break;
            default: x[rd] = rs1 & imm_i; break;
            }
            break;
        }
        case 0x17: x[rd] = p + (insn & 0xfffff000u); break;
        case 0x23: {
            const uint32_t imm_s = ((uint32_t)((int32_t)insn >> 20) & ~0x1fu) | ((insn >> 7) & 0x1f);
            const uint32_t a = rs1 + imm_s;
            switch (f3 & 3) {
            case 0: bus.write8(a, (uint8_t)rs2); break;
            case 1: bus.write16(a, (uint16_t)rs2); break;
            default: bus.write32(a, rs2); break;
            }
            break;
        }
        case 0x33:
            if (insn & (1u << 25)) {
                x[rd] = mul_div(f3, rs1, rs2);
            } else {
                switch (f3) {
                case 0: x[rd] = (insn & (1u << 30)) ? rs1 - rs2 : rs1 + rs2; break;
                case 1: x[rd] = rs1 << (rs2 & 31); break;
                case 2: x[rd] = (int32_t)rs1 < (int32_t)rs2; break;
                case 3: x[rd] = rs1 < rs2; break;
                case 4: x[rd] = rs1 ^ rs2; break;
                case 5: x[rd] = (insn & (1u << 30)) ? (uint32_t)((int32_t)rs1 >> (rs2 & 31)) : rs1 >> (rs2 & 31); break;
                case 6: x[rd] = rs1 | rs2; break;
                default: x[rd] = rs1 & rs2; break;
                }
            }
            break;
        case 0x37: x[rd] = insn & 0xfffff000u; break;
        case 0x63: {
            bool t;
            switch (f3) {
            case 0: t = rs1 == rs2; break;
            case 1: t = rs1 != rs2; break;
            case 2: t = false; break;
            case 3: t = true; break;
            case 4: t = (int32_t)rs1 < (int32_t)rs2; break;
            case 5: t = (int32_t)rs1 >= (int32_t)rs2; break;
            case 6: t = rs1 < rs2; break;
            default: t = rs1 >= rs2; break;
            }
            if (t) {
                const uint32_t imm_b = ((uint32_t)((int32_t)insn >> 19) & ~0xfffu) | ((insn << 4) & 0x800) |
                                       ((insn >> 20) & 0x7e0) | ((insn >> 7) & 0x1e);
                next = (p + imm_b) & ~3u;
            }
            break;
        }
        case 0x67: x[rd] = next; next = (rs1 + imm_i) & ~3u; break;
        case 0x6f: {
            const uint32_t imm_j = ((uint32_t)((int32_t)insn >> 11) & ~0xfffffu) | (insn & 0xff000u) | ((insn >> 9) & 0x800) |
                                   ((insn >> 20) & 0x7fe);
            x[rd] = next;
            next = (p + imm_j) & ~3u;
            break;
        }
        case 0x73: return system(insn, rd, rs1);
        default:
            trap(MCAUSE_ILLEGAL);
            illegal_insn = insn;
            return Exit::Illegal;
        }
        x[0] = 0;
        pc = next;
        return Exit::Stepped;
    }

    uint32_t csr_read(uint16_t a) const {
        switch (a) {
        case MSTATUS: return csr.mstatus & MSTATUS_STORED;
        case MISA: return MISA_VALUE;
        case MIE: return csr.mie & MIE_MEIE;
        case MTVEC: return csr.mtvec;
        case MSCRATCH: return csr.mscratch;
        case MEPC: return csr.mepc;
        case MCAUSE: return csr.mcause;
        case MIP: return meip ? MIP_MEIP : 0;
        case MARCHID: return MARCHID_VALUE;
        case MIMPID: return MIMPID_VALUE;
        default: return 0;
        }
    }

    void csr_write(uint16_t a, uint32_t v) {
        switch (a) {
        case MSTATUS: csr.mstatus = v & MSTATUS_STORED; break;
        case MIE: csr.mie = v & MIE_MEIE; break;
        case MTVEC: csr.mtvec = v & ~3u; break;
        case MSCRATCH: csr.mscratch = v; break;
        case MEPC: csr.mepc = v; break;
        default: break;
        }
    }

    Exit system(uint32_t insn, uint32_t rd, uint32_t rs1) {
        const uint32_t f3 = (insn >> 12) & 7, top = insn >> 20;
        if (f3 == 0) {
            if (top == 0x000) { trap(MCAUSE_ECALL_M); return Exit::Stepped; }
            if (top == 0x001) { trap(MCAUSE_BREAKPOINT); return Exit::Ebreak; }
            if (top == 0x302) { mret(); return Exit::Stepped; }
            if (top == 0x105) { pc += 4; return Exit::Wfi; }
        } else if (f3 != 4) {

            const uint32_t src = (f3 & 4) ? (uint32_t)(((int32_t)(insn << 12)) >> 27) : rs1;
            const uint32_t old = csr_read((uint16_t)top);
            const uint32_t nw = (f3 & 3) == 1 ? src : (f3 & 3) == 2 ? (old | src) : (old & ~src);
            csr_write((uint16_t)top, nw);
            x[rd] = old;
            x[0] = 0;
        }
        pc += 4;
        return Exit::Stepped;
    }

    void trap(uint32_t cause) {
        const uint32_t mpie = (csr.mstatus & MSTATUS_MIE) ? MSTATUS_MPIE : 0;
        csr.mstatus = (csr.mstatus & ~MSTATUS_STORED) | mpie;
        csr.mepc = pc;
        csr.mcause = cause;
        pc = csr.mtvec & ~3u;
    }

    void mret() {
        const uint32_t mie = (csr.mstatus & MSTATUS_MPIE) ? MSTATUS_MIE : 0;
        csr.mstatus = (csr.mstatus & ~MSTATUS_STORED) | MSTATUS_MPIE | mie;
        pc = csr.mepc & ~3u;
    }

    static uint32_t mul_div(uint32_t f3, uint32_t a, uint32_t b) {
        switch (f3) {
        case 0: return a * b;
        case 1: return (uint32_t)(((int64_t)(int32_t)a * (int64_t)(int32_t)b) >> 32);
        case 2: return (uint32_t)(((int64_t)(int32_t)a * (int64_t)b) >> 32);
        case 3: return (uint32_t)(((uint64_t)a * (uint64_t)b) >> 32);
        case 4:
            if (b == 0) return 0xffffffffu;
            if (a == 0x80000000u && b == 0xffffffffu) return a;
            return (uint32_t)((int32_t)a / (int32_t)b);
        case 5: return b == 0 ? 0xffffffffu : a / b;
        case 6:
            if (b == 0) return a;
            if (a == 0x80000000u && b == 0xffffffffu) return 0;
            return (uint32_t)((int32_t)a % (int32_t)b);
        default: return b == 0 ? a : a % b;
        }
    }
};

}
