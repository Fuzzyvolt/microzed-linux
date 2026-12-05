/*
 * crc.h - two CRCs you meet in real protocols, computed bit by bit (no table).
 * Do not change this file; write exercise.c.
 *
 * A CRC is fully described by 5 parameters. Both are tested against the
 * standard "check value": the CRC of the 9 ASCII bytes "123456789".
 *
 *                     CRC-16/CCITT-FALSE       CRC-32 (IEEE 802.3, zip, Ethernet)
 *   width             16                       32
 *   polynomial        0x1021                   0x04C11DB7 (0xEDB88320 reflected)
 *   initial value     0xFFFF                   0xFFFFFFFF
 *   reflected (LSB    no: MSB first            yes: LSB first
 *    first)?
 *   final XOR         0x0000                   0xFFFFFFFF
 *   check "123456789" 0x29B1                   0xCBF43926
 *
 * CRC-16, MSB first, per byte:
 *     crc ^= byte << 8
 *     8 times: if bit 15 is set, crc = (crc << 1) ^ 0x1021, else crc = crc << 1
 *
 * CRC-32 reflected, per byte:
 *     crc ^= byte
 *     8 times: if bit 0 is set, crc = (crc >> 1) ^ 0xEDB88320, else crc = crc >> 1
 */
#ifndef CRC_H
#define CRC_H

#include <stddef.h>
#include <stdint.h>

#define CRC16_CCITT_INIT 0xFFFFu

/*
 * Continue a CRC-16/CCITT-FALSE over more bytes. Start with CRC16_CCITT_INIT.
 * Feeding "1234" then "56789" must give the same result as "123456789":
 * that is how a UART receiver checks a frame byte by byte as it arrives.
 */
uint16_t crc16_ccitt_update(uint16_t crc, const uint8_t *data, size_t len);

/* CRC-16/CCITT-FALSE of a whole buffer. */
uint16_t crc16_ccitt_false(const uint8_t *data, size_t len);

/* CRC-32 (IEEE) of a whole buffer. */
uint32_t crc32_ieee(const uint8_t *data, size_t len);

#endif /* CRC_H */
