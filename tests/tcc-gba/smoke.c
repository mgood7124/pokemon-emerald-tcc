/* Minimal no-libc test for TCC's integrated ARM ELF object writer. */
typedef unsigned int u32;
volatile u32 emerald_smoke_sink;
u32 emerald_smoke_add(u32 a, u32 b) { return a + b; }
void emerald_smoke_store(u32 *p, u32 v) { *p = v; }
