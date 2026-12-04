/*
 * Synthetic BIOS: the 256 KB image that stands in for the System Card when the player doesn't have the
 * BIOS file. It contains no code: the routines are the C ones (hle.h), called by address. Only the bytes
 * that something reads as data live here (our own values, except the sound tables):
 *   - interrupt vectors ($FFF6-$FFFF) and the CD RAM bank ($FFF5 = $80), which the game reads;
 *   - $E8F7 = RTI (default interrupt hook);
 *   - the entry table $E000-$E0FF filled with "JMP to itself";
 *   - the sound driver tables (bank 2): octave offsets, and the console's own note periods, tempos,
 *     envelopes and factory waveforms (psg_tables.inc, extracted by tools/trace/make_psg_tables.py; with
 *     approximations, instruments that use them sounded different from the console);
 *   - bank $1F, $DFB6: the license text that the disc's boot program checks, copied from the disc itself
 *     at startup (bios_synth_copyright).
 */
#include "bios/synth.h"

#include <string.h>

#define BANK(b, addr) ((size_t)(b) * 0x2000 + ((addr) & 0x1FFF))

static void put16(uint8_t *rom, size_t at, uint16_t v)
{
    rom[at] = (uint8_t)v;
    rom[at + 1] = (uint8_t)(v >> 8);
}

#include "bios/psg_tables.inc" /* k_psg_tables: the console's sound driver tables */

void bios_synth_build(uint8_t *rom)
{
    memset(rom, 0xFF, BIOS_SYNTH_SIZE);

    /* Bank 0: entries, default hook, vectors */
    for (int a = 0xE000; a < 0xE100; a += 3) {
        rom[BANK(0, a)] = 0x4C;
        put16(rom, BANK(0, a + 1), (uint16_t)a);
    }
    rom[BANK(0, 0xE8F7)] = 0x40; /* RTI */
    rom[BANK(0, 0xFFF5)] = 0x80; /* first CD RAM bank */
    put16(rom, BANK(0, 0xFFF6), 0xE74F); /* IRQ2 (CD) */
    put16(rom, BANK(0, 0xFFF8), 0xE889); /* IRQ1 (VDC) */
    put16(rom, BANK(0, 0xFFFA), 0xE6CC); /* timer */
    put16(rom, BANK(0, 0xFFFC), 0xE8F7); /* NMI */
    put16(rom, BANK(0, 0xFFFE), 0xE0F3); /* reset */

    /* Bank 2: sound driver tables (bios/hle_psg.c) */
    static const uint8_t octave[9] = {0x28, 0x00, 0x18, 0x30, 0x48, 0x60, 0x78, 0x90, 0xA8};
    memcpy(&rom[BANK(2, 0xC4F6)], octave, sizeof(octave));
    memcpy(&rom[BANK(2, 0xCF05)], octave, sizeof(octave));
    /* Periods ($D71A), tempos ($D7C4), envelope pointers ($D8A1), envelopes ($D8C1) and the 45 factory
     * waveforms ($D9A6): the console's own bytes (psg_tables.inc). Games choose instruments from these
     * tables, so approximations change how the chip music sounds. */
    memcpy(&rom[BANK(2, PSG_TABLES_START)], k_psg_tables, sizeof(k_psg_tables));
}

void bios_synth_copyright(uint8_t *rom, const uint8_t *text, int len)
{
    memcpy(&rom[BANK(0x1F, 0xDFB6)], text, (size_t)len);
}
