# MIPS Allegrex backend foundation

This directory starts the PSP MIPS backend with bounds-checked MIPS32 instruction
encoders and explicit little-endian instruction serialization. It currently
covers the common R, signed-I, unsigned-I, and J encoding formats.

This is **not yet an integrated TinyCC backend**: it is not included in
libtcc's CMake source list, does not perform register allocation or instruction
selection, and does not implement MIPS ELF relocations, the O32 ABI, Allegrex
VFPU instructions, or PSP PRX metadata. Keeping it isolated prevents a
partially implemented target from being advertised as usable.

The encoder intentionally rejects out-of-range fields and jump targets outside
the 256 MiB region selected by PC+4. It emits instruction bytes little-endian,
as required by PSP MIPS ELF.
