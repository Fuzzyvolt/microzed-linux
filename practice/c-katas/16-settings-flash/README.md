# Kata 16: settings in flash that survive a power cut

Almost every device keeps a few settings: a calibration, a serial number, a boot counter. A small MCU has no EEPROM and no file system, so they go in a sector of its own flash. Flash has strict rules, and power can fail in the middle of a write. This kata builds a settings store that copes with both. You'll run the same code on the STM32's real flash in project 09.

```
 flash rules                         the store: an append-only log

 erase: whole sector -> all 0xFF     sector 0                      sector 1
 program: only 1 -> 0                [seq 7][seq 8][seq 9~][ FF ]  [ FF  FF  FF  FF ]
 STM32H7: 32-byte flash word,          ok     ok    TORN    free     erased
          programmed ONCE per erase
                                     load: newest VALID record wins -> seq 8
 power can fail at any byte          save: next free slot          -> slot 3, seq 10
                                     full: erase sector 1, write there (ping-pong)
```

Why not just erase the sector and write the settings at its start? Two reasons:
1. **Wear.** A sector survives about 10 000 erases. Erasing on every save of a boot counter wears it out in 10 000 boots. Appending 64-byte records to a 128 KB sector needs one erase every 2048 saves.
2. **Power cuts.** Between the erase and the end of the write, there are no settings in flash at all. A power cut there sends the device back to factory defaults. With a log, the old record stays until the new one is complete, and with two sectors, the same holds when one sector is full.

The CRC at the end of each record is the "commit": the last bytes written. Until they're in flash, the record doesn't count.

## What to write
In `exercise.c`:
1. `settings_decode`: payload bytes to `settings_t`, for version 2 and the older version 1 (migration).
2. `ss_record_build` and `ss_record_parse`: one record in a 64-byte slot.
3. `ss_load`: scan every slot, keep the newest valid record, work out where the next one goes.
4. `ss_save`: append a record, and move to the other sector when this one is full.

The rules are in `settings_store.h`. Read `fake_flash.h` too: it's the flash the tests use, and it fails the test if your code breaks a flash rule. `settings_given.c` has the defaults, the v2 encoder, CRC-32 (kata 03) and the little-endian helpers (kata 02).

## Run
```bash
make
```

A `FLASH RULE BROKEN` line means your code did something that would corrupt real flash, such as programming a flash word a second time. The line says where.

## The flash-ops table
The store never touches flash directly. It calls three functions through a `flash_ops_t` (kata 15's function-pointer table):

```c
ops->erase_sector(ops->ctx, sector);
ops->program(ops->ctx, sector, offset, data, len);
ops->read(ops->ctx, sector, offset, data, len);
```

The tests pass a fake that keeps the flash in RAM. Project 09 passes functions that drive the STM32's flash controller. The store code is the same file. That's how you test flash logic, including power cuts, on a laptop.

## Traps this kata tests
- **"Blank" means all 64 bytes are 0xFF**, not just the magic. A slot whose first flash word is 0xFF but whose second isn't is still used: you can't program it.
- **Using `len` before checking it.** A corrupt `len` of 200 makes the CRC read past the slot. The test's slot is exactly 64 bytes, so AddressSanitizer catches it.
- **CRC over the payload only.** Then a changed `seq` or `version` goes unnoticed.
- **Newest by position instead of by `seq`.** After the store wraps from sector 1 back to sector 0, the newest record is near the start.
- **Next slot = after the newest valid record.** A torn record can come after it, and its flash words are spent. Append after the last *used* slot.
- **A failed save that doesn't use up its slot and its `seq`.** The program may have written a complete record before it reported the error. The next record must go elsewhere, with a higher `seq`.
- **Migration that sets the new fields to 0.** A v1 record has no `alarm_limit_dc`, and 0.0 °C is not a safe alarm limit. New fields get their defaults.
- **Erasing the sector you're in** instead of the other one, or erasing on every save.
- **One sector only.** It works, and the test shows what it costs: a power cut right after the erase loses everything.

## Check yourself
1. Draw both sectors at the moment the power fails during a ping-pong move. Which record loads at the next boot?
2. A `uint32_t` sequence number at 10 saves a second: when does it wrap? What would you change if it could?
3. Why is the CRC the last thing written, and not the first? What if the flash controller wrote the 32-byte flash words in any order?
4. The STM32H7 keeps ECC for each flash word. A word torn in the middle of programming can fail its ECC check, and reading it then raises a bus fault, not just a bad CRC. How would you protect `ss_load` from that? (Look up `DBECCERR` in RM0468.)
5. Firmware v3 adds a field and writes version 3 records. The user downgrades to v2. What does v2 load? Is that what you want?
6. You save a setting that didn't change. What would you add to avoid a useless write?
7. Where else is this pattern used? (Hint: ST's "EEPROM emulation" application notes, the Linux `ubifs` and `jffs2` file systems, and the A/B slots of kata 08.)

## References
- RM0468 (STM32H723/733/725/735/730 reference manual): "Embedded flash memory (FLASH)": flash words, programming, ECC.
- ST AN3969 and AN4894: EEPROM emulation in STM32 flash (the same log idea, with pages).
- Kata 03 (CRC-32), kata 08 (image check, A/B slots), kata 15 (function-pointer tables).
