#!/bin/sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
CC=${CC:-cc}
ENCODE_OUT=$(mktemp "${TMPDIR:-/tmp}/tcc-mips-encode.XXXXXX")
RELOC_OUT=$(mktemp "${TMPDIR:-/tmp}/tcc-mips-reloc.XXXXXX")
ABI_OUT=$(mktemp "${TMPDIR:-/tmp}/tcc-mips-abi.XXXXXX")
ELF_OUT=$(mktemp "${TMPDIR:-/tmp}/tcc-mips-elf32.XXXXXX")
CODEGEN_OUT=$(mktemp "${TMPDIR:-/tmp}/tcc-mips-codegen.XXXXXX")
FRAME_OUT=$(mktemp "${TMPDIR:-/tmp}/tcc-mips-frame.XXXXXX")
CALL_OUT=$(mktemp "${TMPDIR:-/tmp}/tcc-mips-call.XXXXXX")
PARAM_OUT=$(mktemp "${TMPDIR:-/tmp}/tcc-mips-param.XXXXXX")
RETURN_OUT=$(mktemp "${TMPDIR:-/tmp}/tcc-mips-return.XXXXXX")
trap 'rm -f "$ENCODE_OUT" "$RELOC_OUT" "$ABI_OUT" "$ELF_OUT" "$CODEGEN_OUT" "$FRAME_OUT" "$CALL_OUT" "$PARAM_OUT" "$RETURN_OUT"' EXIT HUP INT TERM
MIPS_DIR="$ROOT/vendor/tcc/libtcc/src/mips"
"$CC" -std=c99 -Wall -Wextra -Werror -I"$MIPS_DIR" \
    "$MIPS_DIR/mips-encode.c" "$ROOT/tests/tcc-mips-encode.c" \
    -o "$ENCODE_OUT"
"$ENCODE_OUT"
"$CC" -std=c99 -Wall -Wextra -Werror -I"$MIPS_DIR" \
    "$MIPS_DIR/mips-reloc.c" "$ROOT/tests/tcc-mips-reloc.c" \
    -o "$RELOC_OUT"
"$RELOC_OUT"
"$CC" -std=c99 -Wall -Wextra -Werror -I"$MIPS_DIR" \
    "$MIPS_DIR/mips-abi.c" "$ROOT/tests/tcc-mips-abi.c" \
    -o "$ABI_OUT"
"$ABI_OUT"
"$CC" -std=c99 -Wall -Wextra -Werror -I"$MIPS_DIR" \
    "$MIPS_DIR/mips-elf32.c" "$ROOT/tests/tcc-mips-elf32.c" \
    -o "$ELF_OUT"
"$ELF_OUT"
"$CC" -std=c99 -Wall -Wextra -Werror -I"$MIPS_DIR" \
    "$MIPS_DIR/mips-encode.c" "$MIPS_DIR/mips-codegen.c" \
    "$ROOT/tests/tcc-mips-codegen.c" -o "$CODEGEN_OUT"
"$CODEGEN_OUT"
"$CC" -std=c99 -Wall -Wextra -Werror -I"$MIPS_DIR" \
    "$MIPS_DIR/mips-encode.c" "$MIPS_DIR/mips-codegen.c" \
    "$MIPS_DIR/mips-frame.c" "$ROOT/tests/tcc-mips-frame.c" -o "$FRAME_OUT"
"$FRAME_OUT"
"$CC" -std=c99 -Wall -Wextra -Werror -I"$MIPS_DIR" "$MIPS_DIR/mips-encode.c" "$MIPS_DIR/mips-codegen.c" "$MIPS_DIR/mips-call.c" "$ROOT/tests/tcc-mips-call.c" -o "$CALL_OUT"
"$CALL_OUT"
"$CC" -std=c99 -Wall -Wextra -Werror -I"$MIPS_DIR" "$MIPS_DIR/mips-encode.c" "$MIPS_DIR/mips-codegen.c" "$MIPS_DIR/mips-param.c" "$ROOT/tests/tcc-mips-param.c" -o "$PARAM_OUT"
"$PARAM_OUT"
"$CC" -std=c99 -Wall -Wextra -Werror -I"$MIPS_DIR" "$MIPS_DIR/mips-encode.c" "$MIPS_DIR/mips-codegen.c" "$MIPS_DIR/mips-return.c" "$ROOT/tests/tcc-mips-return.c" -o "$RETURN_OUT"
"$RETURN_OUT"
echo "MIPS Allegrex encoder, codegen, O32 parameter/call/return/frame/ABI, relocation, and ELF32 writer tests passed ($CC)"
