/**
  @file   main.cpp
  @author apfxtech
  @brief  application shell: viewport, input, timing, sound and saves

  Rooftop Rescue, Flipper Zero port

  apfxtech, 2026, license: MIT (see LICENSE)

  SPDX-License-Identifier: MIT
*/

#include <furi.h>
#include <furi_hal_rtc.h>
#include <gui/gui.h>
#include <input/input.h>
#include <storage/storage.h>

#include <string.h>

#include "audio.h"
#include "render.h"
#include "rooftop.h"

#define ROOFTOP_FRAME_RATE 60
#define BACK_EXIT_HOLD_MS  800
#define ROOFTOP_SAVE_PATH  APP_DATA_PATH("eeprom.bin")

typedef struct {
    FuriMutex* mutex;
    FuriMessageQueue* input_queue;
    ViewPort* view_port;
    Gui* gui;

    uint8_t held;
    uint8_t press_latch;
    bool back_down;
    bool back_as_b;
    uint32_t back_tick;
    bool exit_requested;

    uint16_t hiscore;
} RooftopApp;

bool platform_sound_default(void) {
    return !furi_hal_rtc_is_flag_set(FuriHalRtcFlagStealthMode);
}

static void hiscore_load(uint16_t* hiscore) {
    Storage* storage = (Storage*)furi_record_open(RECORD_STORAGE);
    File* file = storage_file_alloc(storage);

    if(storage_file_open(file, ROOFTOP_SAVE_PATH, FSAM_READ, FSOM_OPEN_EXISTING)) {
        storage_file_read(file, hiscore, sizeof(uint16_t));
        storage_file_close(file);
    }

    storage_file_free(file);
    furi_record_close(RECORD_STORAGE);
}

static void hiscore_store(uint16_t hiscore) {
    Storage* storage = (Storage*)furi_record_open(RECORD_STORAGE);
    File* file = storage_file_alloc(storage);

    if(storage_file_open(file, ROOFTOP_SAVE_PATH, FSAM_WRITE, FSOM_CREATE_ALWAYS)) {
        storage_file_write(file, &hiscore, sizeof(uint16_t));
        storage_file_close(file);
    }

    storage_file_free(file);
    furi_record_close(RECORD_STORAGE);
}

static uint8_t button_from_key(InputKey key) {
    switch(key) {
    case InputKeyUp:
        return ROOFTOP_UP;
    case InputKeyDown:
        return ROOFTOP_DOWN;
    case InputKeyLeft:
        return ROOFTOP_LEFT;
    case InputKeyRight:
        return ROOFTOP_RIGHT;
    case InputKeyOk:
        return ROOFTOP_A;
    case InputKeyBack:
        return ROOFTOP_B;
    default:
        return 0;
    }
}

static void back_becomes_b(RooftopApp* app) {
    if(app->back_as_b) return;
    app->back_as_b = true;
    app->held |= ROOFTOP_B;
    app->press_latch |= ROOFTOP_B;
}

static void input_apply(RooftopApp* app, const InputEvent* event) {
    if(event->key == InputKeyBack) {
        if(event->type == InputTypePress) {
            app->back_down = true;
            app->back_as_b = false;
            app->back_tick = furi_get_tick();
            if(app->held != 0) back_becomes_b(app);
        } else if(event->type == InputTypeRelease) {
            if(app->back_down && !app->back_as_b) app->press_latch |= ROOFTOP_B;
            app->held &= (uint8_t)~ROOFTOP_B;
            app->back_down = false;
            app->back_as_b = false;
        }
        return;
    }

    const uint8_t bit = button_from_key(event->key);
    if(!bit) return;

    if(event->type == InputTypePress) {
        app->held |= bit;
        app->press_latch |= bit;
        if(app->back_down) back_becomes_b(app);
    } else if(event->type == InputTypeRepeat) {
        app->held |= bit;
    } else if(event->type == InputTypeRelease) {
        app->held &= (uint8_t)~bit;
    }
}

static void back_gesture_check(RooftopApp* app) {
    if(!app->back_down || app->back_as_b) return;

    const uint32_t hold = furi_get_tick() - app->back_tick;
    if(hold >= furi_kernel_get_tick_frequency() * BACK_EXIT_HOLD_MS / 1000) {
        app->exit_requested = true;
    }
}

static void frame_advance(RooftopApp* app) {
    furi_mutex_acquire(app->mutex, FuriWaitForever);

    const uint8_t press = app->press_latch;
    app->press_latch = 0;
    rooftop_update(app->held, press);

    furi_mutex_release(app->mutex);

    if(rooftop_take_hiscore(&app->hiscore)) {
        hiscore_store(app->hiscore);
    }
}

static void draw_callback(Canvas* canvas, void* context) {
    RooftopApp* app = (RooftopApp*)context;

    furi_mutex_acquire(app->mutex, FuriWaitForever);
    gfx_blit(canvas);
    furi_mutex_release(app->mutex);
}

static void input_callback(InputEvent* event, void* context) {
    RooftopApp* app = (RooftopApp*)context;
    furi_message_queue_put(app->input_queue, event, 0);
}

extern "C" int32_t rooftop_app(void* p) {
    UNUSED(p);

    RooftopApp* app = (RooftopApp*)malloc(sizeof(RooftopApp));
    memset(app, 0, sizeof(RooftopApp));

    app->mutex = furi_mutex_alloc(FuriMutexTypeNormal);
    app->input_queue = furi_message_queue_alloc(16, sizeof(InputEvent));

    audio_init();
    hiscore_load(&app->hiscore);
    rooftop_start(app->hiscore);

    app->view_port = view_port_alloc();
    view_port_draw_callback_set(app->view_port, draw_callback, app);
    view_port_input_callback_set(app->view_port, input_callback, app);

    app->gui = (Gui*)furi_record_open(RECORD_GUI);
    gui_add_view_port(app->gui, app->view_port, GuiLayerFullscreen);

    const uint32_t period = furi_kernel_get_tick_frequency() / ROOFTOP_FRAME_RATE;
    uint32_t next_frame = furi_get_tick() + period;

    while(!app->exit_requested) {
        const uint32_t audio_wait = audio_update();

        int32_t remaining = (int32_t)(next_frame - furi_get_tick());
        if(remaining < 0) remaining = 0;

        uint32_t wait = (uint32_t)remaining;
        if(audio_wait < wait) wait = audio_wait;

        InputEvent event;
        if(wait > 0 && furi_message_queue_get(app->input_queue, &event, wait) == FuriStatusOk) {
            input_apply(app, &event);
            back_gesture_check(app);
            continue;
        }

        back_gesture_check(app);
        if(app->exit_requested) break;

        if((int32_t)(furi_get_tick() - next_frame) < 0) continue;

        next_frame += period;
        if((int32_t)(furi_get_tick() - next_frame) > (int32_t)period) {
            next_frame = furi_get_tick() + period;
        }

        frame_advance(app);
        view_port_update(app->view_port);
    }

    gui_remove_view_port(app->gui, app->view_port);
    furi_record_close(RECORD_GUI);
    view_port_free(app->view_port);

    audio_deinit();

    if(rooftop_take_hiscore(&app->hiscore)) {
        hiscore_store(app->hiscore);
    }

    furi_message_queue_free(app->input_queue);
    furi_mutex_free(app->mutex);

    free(app);

    return 0;
}
