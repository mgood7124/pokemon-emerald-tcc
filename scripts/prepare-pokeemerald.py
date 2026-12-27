#!/usr/bin/env python3
"""Retired GCC-cc1 integration.

The production design uses TCC's native driver for every build stage. This
legacy adapter rewrote pokeemerald's Makefile to depend on GCC's cc1 interface
and GCC runtime discovery, so it is intentionally disabled.
"""
raise SystemExit(
    "The GCC cc1 adapter is retired. Do not patch the Emerald Makefile; "
    "the TCC-native build driver is not implemented yet."
)
