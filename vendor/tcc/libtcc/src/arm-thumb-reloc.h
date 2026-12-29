#ifndef TCC_ARM_THUMB_RELOC_H
#define TCC_ARM_THUMB_RELOC_H
#include <stdint.h>
#include <stddef.h>

/* Checked S + A - P arithmetic. Relocation addresses come from ELF and
   must not trigger signed-overflow undefined behaviour, even for malformed
   or adversarial object files. */
static inline int arm_thumb_reloc_displacement(int64_t addend,
                                                int64_t target,
                                                int64_t place,
                                                int64_t *result)
{
    int64_t sum;
    if (!result || (target > 0 && addend > INT64_MAX - target) ||
        (target < 0 && addend < INT64_MIN - target))
        return 0;
    sum = addend + target;
    if ((place > 0 && sum < INT64_MIN + place) ||
        (place < 0 && sum > INT64_MAX + place))
        return 0;
    *result = sum - place;
    return 1;
}

/* displacement is S + A - P; Thumb's architectural PC is P + 4. */
static inline int arm_thumb_reloc_pc11(uint16_t instruction,
                                       int64_t displacement,
                                       uint16_t *result)
{
    int64_t pc_relative;
    if (!result || (instruction & 0xf800u) != 0xe000u) return 0;
    if (displacement < INT64_MIN + 4) return 0;
    pc_relative = displacement - 4;
    if ((pc_relative & 1) || pc_relative < -2048 || pc_relative > 2046) return 0;
    *result = (uint16_t)((instruction & 0xf800u) |
                         (((uint16_t)(pc_relative >> 1)) & 0x07ffu));
    return 1;
}

static inline int arm_thumb_reloc_pc9(uint16_t instruction,
                                      int64_t displacement,
                                      uint16_t *result)
{
    int64_t pc_relative;
    if (!result || (instruction & 0xf000u) != 0xd000u ||
        ((instruction >> 8) & 0x0fu) >= 0x0eu) return 0;
    if (displacement < INT64_MIN + 4) return 0;
    pc_relative = displacement - 4;
    if ((pc_relative & 1) || pc_relative < -256 || pc_relative > 254) return 0;
    *result = (uint16_t)((instruction & 0xff00u) |
                         (((uint16_t)(pc_relative >> 1)) & 0x00ffu));
    return 1;
}
/* Apply a 16-bit Thumb branch relocation from its implicit addend and
   final symbol/place addresses. The relocation place is the instruction
   address; the helpers below account for the architectural PC bias. */
static inline int arm_thumb_reloc_pc11_to(uint16_t instruction,
                                          int64_t target_address,
                                          int64_t place_address,
                                          uint16_t *result)
{
    int64_t addend;
    if ((instruction & 0xf800u) != 0xe000u)
        return 0;
    addend = (int64_t)(instruction & 0x07ffu);
    if (addend & 0x0400)
        addend -= 0x0800;
    addend *= 2;
    {
        int64_t displacement;
        if (!arm_thumb_reloc_displacement(addend, target_address,
                                          place_address, &displacement))
            return 0;
        return arm_thumb_reloc_pc11(instruction, displacement, result);
    }
}

static inline int arm_thumb_reloc_pc9_to(uint16_t instruction,
                                         int64_t target_address,
                                         int64_t place_address,
                                         uint16_t *result)
{
    int64_t addend;
    unsigned condition;
    if ((instruction & 0xf000u) != 0xd000u)
        return 0;
    condition = (instruction >> 8) & 0x0fu;
    if (condition >= 0x0eu)
        return 0;
    addend = (int64_t)(instruction & 0x00ffu);
    if (addend & 0x0080)
        addend -= 0x0100;
    addend *= 2;
    {
        int64_t displacement;
        if (!arm_thumb_reloc_displacement(addend, target_address,
                                          place_address, &displacement))
            return 0;
        return arm_thumb_reloc_pc9(instruction, displacement, result);
    }
}

/* Address-sized relocation entry points validate ELF addresses before
   narrowing them to the signed arithmetic used by the displacement helpers. */
static inline int arm_thumb_reloc_pc11_addr(uint16_t instruction,
                                            uint64_t target_address,
                                            uint64_t place_address,
                                            uint16_t *result)
{
    if (target_address > (uint64_t)INT64_MAX ||
        place_address > (uint64_t)INT64_MAX)
        return 0;
    return arm_thumb_reloc_pc11_to(instruction,
        (int64_t)(target_address & ~(uint64_t)1),
        (int64_t)place_address, result);
}

static inline int arm_thumb_reloc_pc9_addr(uint16_t instruction,
                                           uint64_t target_address,
                                           uint64_t place_address,
                                           uint16_t *result)
{
    if (target_address > (uint64_t)INT64_MAX ||
        place_address > (uint64_t)INT64_MAX)
        return 0;
    return arm_thumb_reloc_pc9_to(instruction,
        (int64_t)(target_address & ~(uint64_t)1),
        (int64_t)place_address, result);
}

/* Decode the implicit signed ARMv4T Thumb BL addend (A). The two
   imm11 fields form a signed 22-bit halfword displacement. */
static inline int arm_thumb_reloc_bl22_addend(uint16_t first, uint16_t second,
                                               int64_t *addend)
{
    int64_t value;
    if (!addend || (first & 0xf800u) != 0xf000u ||
        (second & 0xf800u) != 0xf800u)
        return 0;
    value = (int64_t)(((first & 0x07ffu) << 11) |
                      (second & 0x07ffu));
    if (value & 0x200000)
        value -= 0x400000;
    *addend = value * 2;
    return 1;
}

/* Patch the ARMv4T two-halfword Thumb BL encoding (not Thumb-2 BL).
   displacement is S + A - P; the architectural Thumb PC is P + 4. */
static inline int arm_thumb_reloc_bl22(uint16_t first, uint16_t second,
                                       int64_t displacement,
                                       uint16_t *patched_first,
                                       uint16_t *patched_second)
{
    int64_t pc_relative;
    if (!patched_first || !patched_second ||
        (first & 0xf800u) != 0xf000u ||
        (second & 0xf800u) != 0xf800u)
        return 0;
    if (displacement < INT64_MIN + 4) return 0;
    pc_relative = displacement - 4;
    if ((pc_relative & 1) ||
        pc_relative < -4194304 || pc_relative > 4194302)
        return 0;
    *patched_first = (uint16_t)(0xf000u |
        (((uint64_t)pc_relative >> 12) & 0x07ffu));
    *patched_second = (uint16_t)(0xf800u |
        (((uint64_t)pc_relative >> 1) & 0x07ffu));
    return 1;
}


/* Apply an ARMv4T Thumb BL relocation from its implicit addend and
   final target/place addresses. This keeps the addend decode, PC bias and
   range validation in one independently testable operation. */
static inline int arm_thumb_reloc_bl22_to(uint16_t first, uint16_t second,
                                          int64_t target_address,
                                          int64_t place_address,
                                          uint16_t *patched_first,
                                          uint16_t *patched_second)
{
    int64_t addend, displacement;
    if (!arm_thumb_reloc_bl22_addend(first, second, &addend))
        return 0;
    if (!arm_thumb_reloc_displacement(addend, target_address,
                                      place_address, &displacement))
        return 0;
    return arm_thumb_reloc_bl22(first, second, displacement,
                                patched_first, patched_second);
}

/* ELF-facing BL relocation wrapper: validate address widths and remove
   the Thumb state tag before entering signed S + A - P arithmetic. */
static inline int arm_thumb_reloc_bl22_addr(uint16_t first, uint16_t second,
                                            uint64_t target_address,
                                            uint64_t place_address,
                                            uint16_t *patched_first,
                                            uint16_t *patched_second)
{
    if (target_address > (uint64_t)INT64_MAX ||
        place_address > (uint64_t)INT64_MAX)
        return 0;
    return arm_thumb_reloc_bl22_to(first, second,
        (int64_t)(target_address & ~(uint64_t)1),
        (int64_t)place_address, patched_first, patched_second);
}

/* A veneer must be appended to a section that contains the call site
   and has room for the complete relocated instruction. Subtract only after
   checking the lower bound so unsigned address arithmetic cannot wrap. */
static inline int arm_thumb_veneer_section_contains(uint64_t section_address,
                                                     size_t section_size,
                                                     uint64_t call_address,
                                                     size_t instruction_size)
{
    uint64_t offset;
    if (call_address < section_address)
        return 0;
    offset = call_address - section_address;
    return offset <= (uint64_t)section_size &&
           instruction_size <= section_size - (size_t)offset;
}

/* Test whether an unsigned address lies in a half-open address range.
   Subtraction after the lower-bound check avoids overflowing base + size. */
static inline int arm_thumb_address_in_range(uint64_t address,
                                              uint64_t base,
                                              uint64_t size)
{
    return address >= base && address - base < size;
}

/* ELF Thumb function values use bit zero as a state tag, not as part
   of the instruction address. Normalize it before checking section ranges. */
static inline int arm_thumb_code_address_in_range(uint64_t tagged_address,
                                                   uint64_t base,
                                                   uint64_t size)
{
    return arm_thumb_address_in_range(tagged_address & ~(uint64_t)1,
                                      base, size);
}

/* Convert a section-relative veneer offset to a signed relocation
   address without narrowing or overflowing ELF address arithmetic. */
static inline int arm_thumb_veneer_address(uint64_t section_address,
                                            size_t section_offset,
                                            size_t entry_offset,
                                            int64_t *result)
{
    uint64_t offset;
    if (!result || section_address > (uint64_t)INT64_MAX ||
        section_offset > (size_t)INT64_MAX ||
        entry_offset > (size_t)INT64_MAX)
        return 0;
    if ((uint64_t)section_offset > UINT64_MAX - (uint64_t)entry_offset)
        return 0;
    offset = (uint64_t)section_offset + (uint64_t)entry_offset;
    if (offset > (uint64_t)INT64_MAX ||
        section_address > (uint64_t)INT64_MAX - offset)
        return 0;
    *result = (int64_t)(section_address + offset);
    return 1;
}

/* Emit a Thumb-to-ARM interworking call veneer. Align BX PC so that its
   architectural PC points at the following ARM instruction. Returns the
   number of bytes written, or zero for invalid alignment/capacity. */
static inline size_t arm_thumb_interworking_veneer_size(size_t section_offset)
{
    if (section_offset & 1u)
        return 0;
    return ((4u - (section_offset & 3u)) & 3u) + 8u;
}

static inline size_t arm_thumb_emit_interworking_veneer(uint8_t *out,
                                                         size_t capacity,
                                                         size_t section_offset,
                                                         size_t *entry_offset)
{
    size_t padding, needed;
    if (!out || !entry_offset || (section_offset & 1u))
        return 0;
    padding = (4u - (section_offset & 3u)) & 3u;
    needed = padding + 8u;
    if (capacity < needed)
        return 0;
    if (padding) {
        out[0] = 0xc0; out[1] = 0x46; /* Thumb NOP */
    }
    out[padding] = 0x78; out[padding + 1] = 0x47; /* BX PC */
    out[padding + 2] = 0xc0; out[padding + 3] = 0x46; /* Thumb NOP */
    out[padding + 4] = 0xfe; out[padding + 5] = 0xff;
    out[padding + 6] = 0xff; out[padding + 7] = 0xea; /* ARM B placeholder */
    *entry_offset = padding;
    return needed;
}

/* Encode an ARM-state B relocation. displacement is S + A - P; ARM's
   architectural PC is P + 8. */
static inline int arm_thumb_interworking_branch24(int64_t displacement,
                                                  uint32_t *instruction)
{
    int64_t pc_relative;
    if (!instruction || displacement < INT64_MIN + 8)
        return 0;
    pc_relative = displacement - 8;
    if ((pc_relative & 3) || pc_relative < -33554432 ||
        pc_relative > 33554428)
        return 0;
    *instruction = 0xea000000u |
        ((uint32_t)(pc_relative / 4) & 0x00ffffffu);
    return 1;
}

/* Emit a complete ARMv4T Thumb-to-ARM veneer. Addresses are final linked
   addresses; target_address must be an ARM-state address. */
static inline size_t arm_thumb_emit_interworking_veneer_to(uint8_t *out,
                                                            size_t capacity,
                                                            size_t section_offset,
                                                            int64_t veneer_address,
                                                            int64_t target_address,
                                                            size_t *entry_offset)
{
    size_t entry, written;
    int64_t branch_pc, displacement;
    uint32_t branch;
    if (!out || !entry_offset || (section_offset & 1u))
        return 0;
    entry = (4u - (section_offset & 3u)) & 3u;
    /* Check both address additions and the target subtraction before doing
       signed arithmetic: malformed ELF addresses must not invoke UB. */
    if (!arm_thumb_reloc_displacement((int64_t)entry + 4,
                                      veneer_address, 0, &branch_pc) ||
        (branch_pc < INT64_MIN + 4) ||
        (((branch_pc - 4) & 3) != 0) ||
        !arm_thumb_reloc_displacement(target_address, 0, branch_pc,
                                      &displacement) ||
        !arm_thumb_interworking_branch24(displacement, &branch))
        return 0;
    written = arm_thumb_emit_interworking_veneer(out, capacity,
                                                  section_offset, &entry);
    if (!written)
        return 0;
    out[entry + 4] = (uint8_t)branch;
    out[entry + 5] = (uint8_t)(branch >> 8);
    out[entry + 6] = (uint8_t)(branch >> 16);
    out[entry + 7] = (uint8_t)(branch >> 24);
    *entry_offset = entry;
    return written;
}

#endif
