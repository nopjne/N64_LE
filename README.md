# Little Endian Test (Config.BE + LDL/LDR)

N64 ROM ([libdragon](https://github.com/DragonMinded/libdragon)) that toggles **CP0 Config.BE** and exercises **LDL/LDR**, **LB/LH/LW/LD**, and **SB** against a 16-byte RAM buffer (`0x00`..`0x0F`), first with BE cleared, then with BE set.

## What it does

1. Fill the 16-byte cart test region in RDRAM (see [input buffer](#input-buffer) below).
2. Jump to **`be_cart.bin`** in cartridge ROM at physical **`0x10000000 + BE_CART_ROM_OFFSET`**, uncached virtual **`0xB0201000`** (`VirtualUncachedAddr`). Main game code stays in RDRAM at `0x80000000` (not cart).
3. Keep the data buffer in uncached RDRAM (`UncachedAddr`).

**Memory map (N64brew):** `0x80000000` = cached RDRAM (pass-through). Cart ROM = physical `0x10000000`…, uncached CPU view `0xB0000000`… (KSEG1 OR `0xA0000000 | phys`). PI bus does not support cached cart access.

`BE_CART_ROM_OFFSET` in [be_cart.h](be_cart.h) must match [Makefile](Makefile).

## Build

Requires an [n64 toolchain](https://github.com/anacierdem/libdragon) install (libdragon `n64.mk`).

```bash
export N64_INST=/path/to/n64-toolchain
cd /path/to/little_endian_test
make
```

Output: `little_endian_test.z64`

Optional targets: `make disasm`, `make clean`.

Machine-specific paths and emulator notes: [LOCAL.MD](LOCAL.MD) (not checked in).

## Run / output

Load `little_endian_test.z64` in an N64 emulator or flash cart. The ROM prints pass/fail lines on screen — each row shows actual values, an `exp` expected line, and **PASS** / **FAIL**.

![CEN64 test output](docs/cen64-test-output.png)

Most rows should be green **PASS**. Mismatches are highlighted in red (e.g. **SB0C** store-byte into cached memory in the screenshot above).

## Expected values

Golden values are in `expected` in [main.c](main.c). On-screen labels match the tables below.

### Input buffer

16 bytes at `test_buf + 16` (uncached for cart tests). Prefix bytes `0xF0`..`0xFF` occupy `test_buf[0..15]` for **SB0U**.

| +0 | +1 | +2 | +3 | +4 | +5 | +6 | +7 | +8 | +9 | +A | +B | +C | +D | +E | +F |
|----|----|----|----|----|----|----|----|----|----|----|----|----|----|----|-----|
| 03 | 02 | 01 | 00 | 07 | 06 | 05 | 04 | 0B | 0A | 09 | 08 | 0F | 0E | 0D | 0C |

### LDL/LDR (`L+0` … `L+7`)

Buffer base for row *n* is `test_buf + 16 + n`. **L+0** is the only LDL/LDR row checked for **PASS**.

| Row | LDL/LDR BE=0 | LDL/LDR BE=1 |
|-----|--------------|--------------|
| L+0 | `0706050403020100` | `0400000000000003` |
| L+1 | `0807060504030201` | `0B0A09080F0E0302` |
| L+2 | `0908070605040302` | `0A09080F0E030201` |
| L+3 | `0A09080706050403` | `09080F0E03020100` |
| L+4 | `0B0A090807060504` | `080F0E0302010007` |
| L+5 | `0C0B0A0908070605` | `0F0E030201000706` |
| L+6 | `0D0C0B0A09080706` | `0E03020100070605` |
| L+7 | `0E0D0C0B0A090807` | `0302010007060504` |

### LB (`B+0` … `B+7`)

Eight `LB` results per row: **LE** = BE=0, **BE** = BE=1.

| Row | LB BE=0 (+0 … +7) | LB BE=1 (+0 … +7) |
|-----|-------------------|-------------------|
| B+0 | `00 01 02 03 04 05 06 07` | `03 02 01 00 07 06 05 04` |
| B+1 | `01 02 03 04 05 06 07 08` | `02 01 00 07 06 05 04 0B` |
| B+2 | `02 03 04 05 06 07 08 09` | `01 00 07 06 05 04 0B 0A` |
| B+3 | `03 04 05 06 07 08 09 0A` | `00 07 06 05 04 0B 0A 09` |
| B+4 | `04 05 06 07 08 09 0A 0B` | `07 06 05 04 0B 0A 09 08` |
| B+5 | `05 06 07 08 09 0A 0B 0C` | `06 05 04 0B 0A 09 08 0F` |
| B+6 | `06 07 08 09 0A 0B 0C 0D` | `05 04 0B 0A 09 08 0F 0E` |
| B+7 | `07 08 09 0A 0B 0C 0D 0E` | `04 0B 0A 09 08 0F 0E 0D` |

### LH

| | halfword 0 | halfword 1 | halfword 2 | halfword 3 |
|---|------------|------------|------------|------------|
| BE=0 | `0100` | `0302` | `0504` | `0706` |
| BE=1 | `0302` | `0100` | `0706` | `0504` |

### LW

| | word 0 | word 1 |
|---|--------|--------|
| BE=0 | `03020100` | `07060504` |
| BE=1 | `03020100` | `07060504` |

### LD

| | value |
|---|-------|
| BE=0 | `0001020304050607` |
| BE=1 | `0302010007060504` |

### Config (`cfg`)

| | expected |
|---|----------|
| BE0 (after clear) | `0` |
| BE1 (after set) | `1` |
| `rb` (readback) | power-on Config.BE bit |

### SB (`SB0C` / `SB0U`)

After cart **SB** tests (`0xC8` at offset `+0xC`, `0xC9` at `+0x8` in cached path).

**SB0C** — cached view of the 16-byte cart test region:

| +0 | +1 | +2 | +3 | +4 | +5 | +6 | +7 | +8 | +9 | +A | +B | +C | +D | +E | +F |
|----|----|----|----|----|----|----|----|----|----|----|----|----|----|----|-----|
| 07 | 06 | 05 | 04 | 03 | 02 | 01 | 00 | 0F | 0E | 0D | C8 | 0B | 0A | 09 | C9 |

**SB0U** — uncached prefix `test_buf[0..15]`:

| +0 | +1 | +2 | +3 | +4 | +5 | +6 | +7 | +8 | +9 | +A | +B | +C | +D | +E | +F |
|----|----|----|----|----|----|----|----|----|----|----|----|----|----|----|-----|
| F0 | F1 | F2 | F3 | F4 | F5 | F6 | F7 | F8 | F9 | FA | FB | 00 | FD | FE | FF |

## Files

| File | Role |
|------|------|
| `main.c` | Init, buffer, on-screen results |
| `be_ldl_ldr.S` | Cart ROM blob (`.text.be_cart` → `be_cart.bin`) |
| `be_cart.h` | Cart PI offset and result structs |

## Interpretation

Same physical bytes in RAM; **Config.BE** changes how the CPU merges bytes into the GPR after LDL/LDR (and affects LB/LH/LW/LD/SB behavior). Compare `reg_be0` (BE=0) vs `reg_be1` (BE=1) on hardware or in an accurate emulator.
