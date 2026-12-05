# Kata 09: Modbus RTU, Read Holding Registers (0x03)

Modbus RTU is the plain serial protocol a lot of substation and industrial gear speaks over RS-485. One master polls slaves by address. Each slave answers only when asked. Function 0x03 reads a block of 16-bit "holding registers". These usually hold measurements and settings: a gas concentration in ppm, an oil temperature in tenths of a degree.

```
 master (G2, SCADA gateway...)                 slave 0x11 (a sensor, a relay...)
   request  11 03 00 6B 00 03 76 87  ------->
                                     <-------  reply  11 03 06 AE41 5652 4340 49 AD
                                     <-------  or exception  11 83 02 C1 34
   (no reply within the timeout -> retry, then mark the slave offline)
```

Two byte orders live in the same frame. Register data is big-endian (hi, lo). The CRC is low byte first. Mixing them up is the classic first Modbus bug. All the details are in `modbus_rtu.h`.

## What to write
In `exercise.c`: `crc16_modbus`, `modbus_build_read_holding` and `modbus_parse_read_holding`.

## Run
```bash
make
```

## Traps this kata tests
- The CRC sent big-endian, or read back big-endian.
- `len - 2` before checking `len >= 5`.
- Missing the exception reply (function | 0x80).
- Trusting the byte count field without checking that the frame really is that long. This is how a slave can make the master read past the end of its buffer.
- Allowing slave 0 (broadcast) or more than 125 registers in a read.

## Check yourself
1. How does a Modbus RTU receiver know where one frame ends? (Look up the 3.5-character silent interval.) How would you detect it on an STM32 UART? (Look up the idle-line interrupt and the receiver timeout.)
2. A temperature of -12.5 °C is sent as one register in tenths of a degree. What is in the register, and how do you convert it back in C?
3. A 32-bit value spans two registers. Which goes first? (Answer: it depends on the device. Look for "word order" in the device's manual.)
4. What does Modbus TCP change in this frame, and what does it drop?

Reference: "MODBUS Application Protocol Specification V1.1b3" and "MODBUS over Serial Line V1.02" (free on modbus.org).
