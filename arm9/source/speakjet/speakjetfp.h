/*
 * Experimental fixed-point SpeakJet implementation.
 * Copyright (c) 2026 Andrew Davie
 * SPDX-License-Identifier: MIT
 */
#ifndef SPEAKJETFP_H
#define SPEAKJETFP_H

#include "speakjet.h"
#include <stdio.h>

/* Can be disabled for developer recovery builds. */
#ifndef SJFP_ENABLE_WIZARD_ROM
#define SJFP_ENABLE_WIZARD_ROM 1
#endif

#ifdef __cplusplus
extern "C" {
#endif

/* Select 11025, 16000, 22050, 44100 or 48000 Hz output (power-on default: 48000).
 * Returns false without changes for unsupported rates. Changing the rate
 * restarts the output sample-clock phase, not the chip's synthesis clock. */
bool sjfp_set_sample_rate(sj_chip *sj, uint32_t rate);

/* Optional standalone allophone/effect PCM at the native 8026 Hz chip rate.
 * Build before playback; the caller owns the bank and must outlive attached
 * chips. Power-on clears the attachment. No full-synthesis fallback is used. */
typedef struct sjfp_pcm_bank sjfp_pcm_bank;
sjfp_pcm_bank* sjfp_new_pcm_bank(void);
/* Called before generation and after each table, including completion.
 * The callback may update loading UI; it is never called during playback. */
typedef void (*sjfp_pcm_progress)(void* context, unsigned completed, unsigned total);
sjfp_pcm_bank* sjfp_new_pcm_bank_progress(sjfp_pcm_progress progress, void* context);
void sjfp_free_pcm_bank(sjfp_pcm_bank* bank);
size_t sjfp_pcm_bank_bytes(const sjfp_pcm_bank* bank);
void sjfp_set_pcm_bank(sj_chip* sj, const sjfp_pcm_bank* bank);

/* Extract supported Gorf/Wizard/rubyQ/Stratovox/Frantic/StratO Gems speech streams and render
 * complete words. Unsupported ROMs return NULL without generating tables.
 * Ownership and power-on attachment rules are the same as the phoneme bank. */
typedef struct sjfp_rom_bank sjfp_rom_bank;
enum sjfp_rom_result {
  SJFP_ROM_OK, SJFP_ROM_UNSUPPORTED, SJFP_ROM_NOMEM, SJFP_ROM_TIMEOUT,
  SJFP_ROM_INVALID_CACHE, SJFP_ROM_IO
};
/* Shared allophone banks are independent of ROM identity, output rate and gain.
 * These use the same cache I/O status codes as complete-word banks. Bump their
 * disk version when synthesis tables or allophone-grid semantics change. */
sjfp_pcm_bank* sjfp_load_pcm_bank(FILE* file, enum sjfp_rom_result* result,
                                sjfp_pcm_progress progress, void* context);
bool sjfp_save_pcm_bank(FILE* file, const sjfp_pcm_bank* bank,
                       sjfp_pcm_progress progress, void* context);
sjfp_rom_bank* sjfp_new_rom_bank(const uint8_t* image, size_t size,
                               enum sjfp_rom_result* result,
                               sjfp_pcm_progress progress, void* context);
/* Returning true from the periodically polled abort callback discards all
 * partial tables and returns SJFP_ROM_TIMEOUT. */
typedef bool (*sjfp_rom_abort)(void* context);
sjfp_rom_bank* sjfp_new_rom_bank_bounded(const uint8_t* image, size_t size,
                                       enum sjfp_rom_result* result,
                                       sjfp_pcm_progress progress, void* context,
                                       sjfp_rom_abort abort, void* abort_context);
/* Versioned, little-endian disk banks, bound to the ROM's 32-character MD5.
 * The caller owns/closes the stream. Loading never extracts or synthesizes.
 * Bump the disk version when synthesis or ROM matching semantics change. */
sjfp_rom_bank* sjfp_load_rom_bank(FILE* file, const char* md5,
                                enum sjfp_rom_result* result,
                                sjfp_pcm_progress progress, void* context);
bool sjfp_save_rom_bank(FILE* file, const sjfp_rom_bank* bank, const char* md5,
                       sjfp_pcm_progress progress, void* context);
void sjfp_free_rom_bank(sjfp_rom_bank* bank);
size_t sjfp_rom_bank_bytes(const sjfp_rom_bank* bank);
void sjfp_set_rom_bank(sj_chip* sj, const sjfp_rom_bank* bank);
bool sjfp_rom_mismatch(const sj_chip* sj);

#if ATARIVOX_PROFILE
typedef struct sjfp_rom_stats {
  uint32_t cached, full, no_prefix, misses;
  uint8_t prefix[8];
  unsigned prefix_length;
  bool attached;
} sjfp_rom_stats;
/* Native sounding ticks, not CPU percentages. Taking a snapshot clears it. */
sjfp_rom_stats sjfp_take_rom_stats(sj_chip* sj);
#endif

/* Q15 samples at the selected output rate. Values may exceed +/-32768, just as
 * sj_render's floating-point samples may exceed +/-1 before clipping. */
bool sj_render_q15(sj_chip *sj, int32_t *buf, size_t n);

#ifdef __cplusplus
}
#endif

#endif
