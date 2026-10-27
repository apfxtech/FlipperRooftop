/**
  @file   audio.h
  @author apfxtech
  @brief  tone sequence player on the Flipper speaker

  Rooftop Rescue, Flipper Zero port

  apfxtech, 2026, license: MIT (see LICENSE)

  SPDX-License-Identifier: MIT
*/

#pragma once

#include <stdbool.h>
#include <stdint.h>

#define TONES_END        0x8000
#define TONES_REPEAT     0x8001
#define TONE_HIGH_VOLUME 0x8000

#ifdef __cplusplus
extern "C" {
#endif

extern bool audio_enabled;

void audio_init(void);
void audio_deinit(void);
uint32_t audio_update(void);

void audio_tones(const uint16_t* sequence);
void audio_tone(uint16_t frequency);
void audio_stop(void);
bool audio_playing(void);

#ifdef __cplusplus
}
#endif
