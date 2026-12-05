# Kata 08: firmware image check and A/B slot choice

Before a device writes a field update to flash, it must prove the file is complete, intended for this hardware, not corrupted, and not an unwanted downgrade. Then a bootloader needs a rule to get back to working firmware if the new one never comes up. This is the core of "make the firmware field-updatable".

```
 download --> [ check header ] --> [ check payload ] --> write to the INACTIVE slot
                 magic, version,      length, CRC-32        |
                 header CRC, hw_id                          v
                                                  reboot, boot_attempts++
                                                            |
                         new firmware says "confirmed" <----+----> never confirms after 3 tries
                         (keep it)                                 bootloader rolls back
```

The layout, the order of the checks and the slot rules are in `fw_image.h`. `crc32_given.c` is your kata 03 CRC-32.

## What to write
In `exercise.c`: `read_u16_le` and `read_u32_le`, then `fw_check_image` and `fw_choose_boot_slot`.

## Run
```bash
make
```

## Traps this kata tests
- Reading header fields before checking that `image_len >= 24`.
- Trusting `hw_id` or `payload_len` before the header CRC has passed. A corrupted byte must give `FW_ERR_HEADER_CRC`, not `FW_ERR_WRONG_HW`.
- Widening each byte before the shift: in `p[3] << 24`, a byte of 0x80 or more overflows `int`.
- The length check written as `FW_HEADER_SIZE + payload_len == image_len`. With a 32-bit `size_t`, as on your Zynq, `24 + 0xFFFFFFF0` wraps to 8. Compare against `image_len - FW_HEADER_SIZE` instead.
- Treating re-installing the same version as a downgrade.
- Rolling back to a slot that was never confirmed.
- Trusting `confirmed` on a slot that is not `valid`.

## Check yourself
1. A CRC catches transmission errors, but not someone sending a deliberately modified image. What would you add, and where does the key live? (Look up signed images in U-Boot FIT or MCUboot.)
2. Why write the new image to the inactive slot instead of over the running one?
3. Power fails halfway through writing slot B. Walk through the next boot.
4. Which variable must survive reboots (`boot_attempts`, `confirmed`), and where would you keep it on an STM32? On the G2's embedded Linux?
5. How is this different from what Calisto's "irreversible" update suggests?

References: the MCUboot design document (docs.mcuboot.com) describes slots, confirmation and rollback. The U-Boot documentation covers "bootcount" and FIT signature verification.
