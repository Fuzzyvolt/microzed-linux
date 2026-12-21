# Hints: Project 05: HardFault report

Try on your own first, for 15 to 20 minutes. Then read **one** nudge, for the part you are stuck on, and go back to your code. The steps further down are nearly the answer: open them only if the nudge was not enough.

## Nudges

- **`fault_capture`**: The frame is an array of 8 words, in the order drawn in `hardfault.h`. For the two address registers, look for the VALID bits in CFSR: what should the field be when the bit is not set?
- **`fault_name`**: The list in the header is data: pairs of a bit and a name. How do you store pairs in C, and walk through them in order?
- **`fault_print`**: Which two lines will you use most when something crashes? Start with those. Look in `board.h` for the functions that print a string and a hex number, and don't use `printf` here.

## Steps (nearly the answer)

<details>
<summary>fault_capture</summary>

```text
r0..xpsr from frame[0..7] (the order is in hardfault.h)
cfsr = SCB->CFSR, hfsr = SCB->HFSR
bfar = SCB->BFAR only if cfsr has SCB_CFSR_BFARVALID_Msk, else 0
mmfar = SCB->MMFAR only if cfsr has SCB_CFSR_MMARVALID_Msk, else 0
```

</details>

<details>
<summary>fault_name</summary>

```text
the first CFSR bit set, in the order of the list in
hardfault.h; then HFSR VECTTBL; then FAULT_UNKNOWN.
Tip: a table of { mask, name } pairs and a loop is shorter than 17 ifs.
```

</details>

<details>
<summary>fault_print</summary>

```text
the report described in hardfault.h, with uart_puts and
uart_put_hex32. Use build/exercise.elf in the addr2line line.
```

</details>
