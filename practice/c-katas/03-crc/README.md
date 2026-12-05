# Kata 03: CRC-16/CCITT-FALSE and CRC-32

A CRC is the remainder of a polynomial division, computed one bit at a time with shifts and XORs. To know which CRC you need, you need 5 parameters: width, polynomial, initial value, reflected or not, and final XOR. The table is in `crc.h`. Every CRC variant has a "check value", the CRC of the ASCII string `"123456789"`. Test against it first.

```
CRC-16, MSB first (not reflected)          CRC-32, LSB first (reflected)
  crc ^= byte << 8                           crc ^= byte
  repeat 8x:                                 repeat 8x:
    top = crc & 0x8000                         low = crc & 1
    crc <<= 1                                  crc >>= 1
    if top: crc ^= 0x1021                      if low: crc ^= 0xEDB88320
                                             at the end: crc ^= 0xFFFFFFFF
```

## What to write
`crc16_ccitt_update`, `crc16_ccitt_false` and `crc32_ieee` in `exercise.c`.

## Run
```bash
make
```

## Traps this kata tests
- Wrong initial value or a missing final XOR. The check value catches both.
- Bits above bit 15 that survive in a wider variable. Keep `crc` a `uint16_t` and cast after each shift.
- An update function that cannot be called in pieces. The test feeds `"1234"` and then `"56789"`, and also one byte at a time.

## Check yourself
1. Why is 0xEDB88320 the "reflected" form of 0x04C11DB7?
2. A table-driven CRC trades 512 bytes (CRC-16) or 1 KiB (CRC-32) of flash for speed. When is the bitwise loop the better choice on an MCU?
3. Modbus RTU uses CRC-16/MODBUS. Look up its 5 parameters. What would change in your code?

Reference: the parameters and check values are listed in the "Catalogue of parametrised CRC algorithms" (reveng.sourceforge.io/crc-catalogue).
