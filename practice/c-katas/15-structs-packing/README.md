# Kata 15: structs, packing, unions, bit-fields, a command table

A struct in memory is not the bytes you'd guess from its fields. The compiler adds padding so that each field is aligned, and the C standard leaves some details, like the order of bit-fields, to each compiler. This decides how much RAM a table of structs takes, and why you never `memcpy` a struct onto a wire. Unions and function pointers are the other two tools you'll see in every driver and protocol stack.

```
 struct quiz_a { uint8_t flag; uint32_t value; uint8_t crc; };

 offset   0      1   2   3   4  5  6  7   8     9  10  11
        [flag][ padding ][  value     ][crc][ padding  ]   sizeof = 12

 same fields, biggest first (quiz_b):
        [  value     ][flag][crc][pad]                     sizeof = 8

 __attribute__((packed)) (quiz_c):
        [flag][  value     ][crc]                          sizeof = 6
               ^ offset 1: value is misaligned
```

The rule: each field starts at a multiple of its alignment, and the size is rounded up to the largest alignment, so that the next element of an array is aligned too. On gcc for x86-64 and ARM, `uint16_t` aligns to 2 and `uint32_t` to 4.

## What to write
In `exercise.c`, five parts. The pictures and the rules are in `structs.h`.
1. `struct_layout`: compute offsets and `sizeof` the way the compiler does. Then fill in `predict_sizeof[]` and `predict_offsetof[]`. Predict first, then run.
2. `reading_to_wire`: a struct to an 8-byte big-endian message, with shifts.
3. `float_bits` (type punning with a union) and `msg_parse` (a tagged union).
4. `cmd_dispatch`: call a handler from a table of function pointers, with a bounds check.
5. `predict_bitfield_word`: where gcc puts bit-fields.

## Run
```bash
make
```

## Packed structs and unaligned access
`packed` removes the padding, so `quiz_c.value` sits at offset 1. Reading `s.value` is fine: the compiler knows the field is misaligned and reads it byte by byte if it has to. The danger is a pointer:

```c
uint32_t *p = &s.value;     /* gcc warns: taking address of packed member */
*p = 5;                     /* the compiler now thinks p is 4-byte aligned */
```

On a Cortex-M0, an unaligned 32-bit access is a HardFault. On the Cortex-M7 and the Zynq's Cortex-A9, a plain `LDR` works (slowly), but `LDRD` and `LDM` still fault. Some compilers merge two loads into one `LDRD`, so the same code can crash after you change the optimisation level. If you need packed data, read it with shifts (kata 02), or `memcpy` it into an aligned variable.

## Lock a layout down
When a struct must match a fixed layout (a register block, a file header), make the compiler check it:

```c
_Static_assert(sizeof(struct quiz_b) == 8, "quiz_b changed size");
_Static_assert(offsetof(struct quiz_b, flag) == 4, "quiz_b.flag moved");
```

A wrong guess becomes a build error instead of a field bug. CMSIS does the same with its register structs: `RESERVED` arrays fill the gaps so each register lands at its documented offset.

## Traps this kata tests
- **Forgetting the tail padding**: `{u32, u8, u8}` is 8 bytes, not 6.
- **Rounding up with the last field's alignment** instead of the largest one.
- **`memcpy(out, r, sizeof *r)` onto the wire**: 12 bytes instead of 8, in the CPU's byte order, with whatever was in the padding. The test fills the padding with 0xAA, as leftover stack data would.
- **`(uint32_t)f` instead of a union**: that converts the number (1.0f becomes 1). It doesn't give you the bits.
- **Reading `frame[1]` before checking `len`**: the test gives `msg_parse` a buffer of exactly `len` bytes, so AddressSanitizer catches it.
- **Not setting the tag**: whoever reads the message later switches on `type`.
- **`type > table_len` instead of `>=`**: `table[3]` in a 3-entry table is past the end. Its "function pointer" is whatever bytes are there, and calling it jumps to a random address.
- **Calling a `NULL` entry**: a jump to address 0. On a Cortex-M, bit 0 of a branch address must be 1 (Thumb code), so this is an `INVSTATE` UsageFault, which project 05's handler shows as a HardFault.

## Check yourself
1. You have 1000 `quiz_a` records in RAM. How many bytes does reordering the fields save? Why doesn't the compiler reorder them for you?
2. Why is `sizeof(struct quiz_e)` 12 and not 9? What would it be if `quiz_b` were packed?
3. A colleague sends a struct over UART with `uart_write(&r, sizeof r)` from the STM32, and the Zynq reads it with `read(fd, &r, sizeof r)`. Both are ARM and little-endian, built with gcc. Does it work today? Name two changes that would break it.
4. CMSIS defines `GPIO_TypeDef` as a struct of `volatile uint32_t` fields at fixed offsets. Why does that work without `packed`? What would break if a field were `uint16_t`?
5. Why are bit-fields fine for flags inside one program, but wrong for a register or a wire format? (Two reasons: bit order, and how the compiler reads and writes the word.)
6. Reading a union member other than the one last written is fine in C and undefined in C++. What's the portable way to get a float's bits in both?
7. The command table is `const`. Where does the linker put it (kata 14)? Why does that matter for safety, compared with a table in RAM?

## References
- C11 standard (draft N1570, free online): 6.7.2.1 (structs, bit-fields, padding), 6.5.2.3 (unions, footnote 95 on type punning), 6.7.2.1p15 (no padding at the start).
- GCC manual: "Common Type Attributes" (`packed`, `aligned`) and the warning `-Waddress-of-packed-member`.
- PM0253 (Cortex-M7 programming manual): "Address alignment" lists which instructions allow unaligned access.
- The Lost Art of Structure Packing, Eric S. Raymond (catb.org/esr/structure-packing).
