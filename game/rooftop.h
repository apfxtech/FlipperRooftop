/**
  @file   rooftop.h
  @author apfxtech
  @brief  game interface for the application shell

  Rooftop Rescue, Flipper Zero port

  apfxtech, 2026, license: MIT (see LICENSE)

  SPDX-License-Identifier: MIT
*/

#pragma once

#include <stdbool.h>
#include <stdint.h>

#define ROOFTOP_UP    0x01
#define ROOFTOP_DOWN  0x02
#define ROOFTOP_LEFT  0x04
#define ROOFTOP_RIGHT 0x08
#define ROOFTOP_A     0x10
#define ROOFTOP_B     0x20

#ifdef __cplusplus
extern "C" {
#endif

void rooftop_start(uint16_t hiscore);
void rooftop_update(uint8_t held, uint8_t press_edges);
bool rooftop_take_hiscore(uint16_t* hiscore);

bool platform_sound_default(void);

#ifdef __cplusplus
}
#endif
