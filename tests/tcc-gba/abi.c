#include <stdint.h>

/* ABI probes: keep these externally visible for symbol/disassembly checks. */
volatile uint32_t gba_probe_sink;

uint32_t gba_add4(uint32_t a, uint32_t b, uint32_t c, uint32_t d)
{
    return a + b + c + d;
}

uint64_t gba_wide(uint32_t a, uint32_t b)
{
    return ((uint64_t)a << 32) | b;
}

struct gba_pair {
    uint32_t first;
    uint32_t second;
};

struct gba_pair gba_struct(struct gba_pair in, uint32_t add)
{
    in.first += add;
    in.second ^= add;
    return in;
}

float gba_soft_add(float a, float b)
{
    return a + b;
}

double gba_soft_mul(double a, double b)
{
    return a * b;
}

void gba_mmio_store(volatile uint32_t *address, uint32_t value)
{
    *address = value;
}
