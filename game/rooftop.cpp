//----------------------------------------------------------------------------
// ROOFTOP RESCUE
// (c) 2019 Bert vt Veer
//----------------------------------------------------------------------------

#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>

#include "audio.h"
#include "render.h"
#include "rooftop.h"

#include "classes.h"
#include "bitmaps.h"
#include "sounds.h"

Game game;

bool credits_active = false;
bool menu_active = false;
uint8_t menu_index = 0;
uint16_t scene_timer = 0;
uint16_t frame_count = 0;

static uint8_t buttons_held = 0;
static uint8_t buttons_pressed = 0;
static bool save_dirty = false;

static bool pressed(uint8_t button) {
    return (buttons_held & button) != 0;
}

static bool justPressed(uint8_t button) {
    return (buttons_pressed & button) != 0;
}

//----------------------------------------------------------------------------
// General drawing routines
//----------------------------------------------------------------------------

void drawBox(uint8_t x, uint8_t y, uint8_t w, uint8_t h, bool invert = false) {
    gfx_fill_rect(x + 1, y + 1, w - 2, h - 2, invert ? GfxDark : GfxLight);
    gfx_rect(x, y, w, h, invert ? GfxLight : GfxDark);
}

void drawCircle(uint8_t x, uint8_t y, uint8_t r, bool invert = false) {
    gfx_disc(x, y, r, invert ? GfxDark : GfxLight);
    gfx_circle(x, y, r + 1, invert ? GfxLight : GfxDark);
}

void drawText(uint8_t x, uint8_t y, const char* src, bool invert = false) {
    gfx_text_boxed(x, y, src, invert ? GfxLight : GfxDark, invert ? GfxDark : GfxLight);
}

//----------------------------------------------------------------------------
// Draw background / buildings / fires
//----------------------------------------------------------------------------

void drawBackground() {
    gfx_clear(GfxLight);
    gfx_sprite(0, 0, img_sky, 0);
    gfx_sprite(0, 64 - img_building_bg[1], img_building_bg, 0);
}

void drawFires(const Building& b) {
    for(uint8_t i = 0; i < BUILDING_MAX_FIRES; i++) {
        if(b.fires[i].active) {
            uint8_t frame = b.fires[i].current_frame;
            uint8_t fire_x = b.fires[i].x + b.offset_x;
            uint8_t fire_y = b.fires[i].y - img_flames[1] + b.offset_y;
            if(frame < 6)
                gfx_sprite_external_mask(
                    fire_x, fire_y, img_flames, img_flame_masks, frame, frame);
        }
    }
}

void drawBuilding(uint8_t idx, t_bitmap* img) {
    const Building& b = game.getBuilding(idx);
    uint8_t bx = b.x + b.offset_x;
    uint8_t by = b.y + b.offset_y;
    gfx_sprite(bx, by, img, 0);
    // Roof decoration
    if(idx == 3) {
        gfx_hline(bx + 20, by - 2, 6, GfxDark);
        gfx_pixel(bx + 20, by - 1, GfxDark);
        gfx_pixel(bx + 23, by - 1, GfxDark);
        gfx_pixel(bx + 25, by - 1, GfxDark);
    }
    drawFires(b);
}

void drawBuildingMasked(uint8_t idx, t_bitmap* img, t_bitmap* msk) {
    const Building& b = game.getBuilding(idx);
    uint8_t bx = b.x + b.offset_x;
    uint8_t by = b.y + b.offset_y;
    gfx_sprite_external_mask(bx, by, img, msk, 0, 0);
    // Roof decoration
    switch(idx) {
    case 0:
        gfx_hline(bx + 12, by - 1, 3, GfxDark);
        break;
    case 1:
        gfx_fill_rect(bx + 4, by - 2, 2, 2, GfxDark);
        break;
    case 2:
        gfx_vline(bx + 15, by - 3, 3, GfxDark);
        gfx_vline(bx + 17, by - 2, 2, GfxDark);
        break;
    }
    drawFires(b);
}

void drawBuildings() {
    drawBuildingMasked(0, img_building1, img_building1_mask);
    drawBuildingMasked(1, img_building2, img_building2_mask);
    drawBuildingMasked(2, img_building3, img_building3_mask);
    drawBuilding(3, img_building4);
    drawBuilding(4, img_building5);
    // Foreground buildings
    gfx_sprite(0, 64 - img_building_fg1[1] + 3, img_building_fg1, 0);
    gfx_sprite(22, 64 - img_building_fg2[1] + 2, img_building_fg2, 0);
    gfx_sprite(65, 64 - img_building_fg3[1] + 2, img_building_fg3, 0);
}

//----------------------------------------------------------------------------
// Draw interface elements
//----------------------------------------------------------------------------

void drawScorePanel() {
    uint16_t display_val = game.state == Game::TITLE ? game.hiscore : game.score;
    uint8_t scorex = display_val < 100 ? 108 : 102;
    uint8_t scorew = display_val < 100 ? 17 : 23;
    drawBox(scorex, 52, scorew, 13);
    if(display_val < 10)
        gfx_sprite(scorex + 6, 55, digits[display_val], 0);
    else if(display_val < 100) {
        gfx_sprite(scorex + 3, 55, digits[display_val / 10], 0);
        gfx_sprite(scorex + 9, 55, digits[display_val % 10], 0);
    } else {
        gfx_sprite(scorex + 3, 55, digits[display_val / 100], 0);
        gfx_sprite(scorex + 9, 55, digits[(display_val / 10) % 10], 0);
        gfx_sprite(scorex + 15, 55, digits[display_val % 10], 0);
    }
}

//----------------------------------------------------------------------------
// Game state initializers
//----------------------------------------------------------------------------

void startTitle() {
    game.buildings.init();
    game.setState(Game::TITLE);
}

void startGame() {
    srand(frame_count);
    game.setState(Game::PLAYING);
    game.chopper.moveTo(game.stops[game.chopper.current_stop]);
    game.chopper.timeout = 90;
}

//----------------------------------------------------------------------------
// Credits screen
//----------------------------------------------------------------------------

void runCredits() {
    int16_t top_y = 80 - scene_timer / 2;
    if(top_y > 13) scene_timer++;

    gfx_clear(GfxDark);
    drawText(25, top_y, "ROOFTOP RESCUE", true);
    drawText(34, top_y + 12, "VERSION 1.0", true);
    drawText(31, top_y + 32, "2019 BERT VEER", true);

    // (C) sign
    drawCircle(24, top_y + 35, 2, true);
    gfx_hline(23, top_y + 34, 3, GfxLight);
    gfx_pixel(23, top_y + 35, GfxLight);
    gfx_hline(23, top_y + 36, 3, GfxLight);

    if(justPressed(ROOFTOP_A)) {
        credits_active = false;
        menu_active = false;
        scene_timer = 0;
    }
}

//----------------------------------------------------------------------------
// Handle options screen
//----------------------------------------------------------------------------

void handleMenu() {
    drawBox(7, 4, 115, 58);
    drawText(26, 13, audio_enabled ? "SOUND: ON" : "SOUND: OFF");
    drawText(26, 24, game.state == Game::TITLE ? "START GAME" : "END GAME");
    drawText(26, 35, "RESET");
    drawText(26, 46, "CREDITS");
    gfx_bitmap(16, 13 + menu_index * 11, img_menu_cursor, 5, 8, GfxDark);

    if(justPressed(ROOFTOP_A)) {
        audio_tones(sfx_menuclick);
        switch(menu_index) {
        case 0:
            audio_enabled = !audio_enabled;
            break;
        case 1:
            if(game.state == Game::TITLE) {
                scene_timer = 0;
                game.setState(Game::FOREPLAY);
            } else {
                scene_timer = 0;
                game.setState(Game::GAMEOVER);
            }
            menu_active = false;
            break;
        case 2:
            audio_enabled = platform_sound_default();
            game.setState(Game::INIT);
            menu_active = false;
            break;
        case 3:
            credits_active = true;
            scene_timer = 0;
            break;
        }
    } else if(justPressed(ROOFTOP_B)) {
        audio_tones(sfx_menutoggle);
        menu_active = false;
    } else if(justPressed(ROOFTOP_UP)) {
        audio_tones(sfx_menuselect);
        menu_index = menu_index == 0 ? 3 : menu_index - 1;
    } else if(justPressed(ROOFTOP_DOWN)) {
        audio_tones(sfx_menuselect);
        menu_index = (menu_index + 1) % 4;
    }
}

//----------------------------------------------------------------------------
// Input during game
//----------------------------------------------------------------------------

void handleInput() {
    static bool wasNoroomSoundPlayed = false;
    bool rope_extended = false;

    if(pressed(ROOFTOP_LEFT))
        game.moveChopper(DIRECTION_LEFT);
    else if(pressed(ROOFTOP_RIGHT))
        game.moveChopper(DIRECTION_RIGHT);

    if(pressed(ROOFTOP_DOWN) || pressed(ROOFTOP_A)) {
        rope_extended = game.commandRope(ROPE_EXTEND);
        if(!rope_extended && game.chopper.dudes_onboard >= CHOPPER_CAPACITY &&
           !wasNoroomSoundPlayed) {
            audio_tones(sfx_noroom);
            wasNoroomSoundPlayed = true;
        }
    } else
        wasNoroomSoundPlayed = false;

    if(pressed(ROOFTOP_UP) || (pressed(ROOFTOP_A) && !rope_extended)) {
        game.commandRope(ROPE_RETRACT);
    }
}

//----------------------------------------------------------------------------
// Main loop
//----------------------------------------------------------------------------

void nextFrame() {
    if(credits_active)
        runCredits();
    else if(menu_active)
        handleMenu();
    else
        switch(game.state) {
        case Game::INIT:
            menu_active = false;
            menu_index = 0;
            game.hiscore = 0;
            save_dirty = true;
            scene_timer = 0;
            game.setState(Game::SPLASH);
            break;

        case Game::SPLASH:
            if(scene_timer++ < 120) {
                gfx_clear(GfxDark);
                gfx_sprite(54, 16, img_hocuspocus, 0);
            } else {
                scene_timer = 0;
                startTitle();
                return;
            }
            break;

        case Game::TITLE:
            if(scene_timer < 74) scene_timer++;
            if(scene_timer >= 25) {
                drawBackground();

                // Draw logo
                int8_t logo_y = 10 - cosf((scene_timer - 25) / 3.0f) * (37 - scene_timer / 2);
                gfx_sprite(21, logo_y, img_logo, 0);

                drawBuildings();
                drawScorePanel();

                // Draw 'press key'
                if(frame_count % 110 < 70 && scene_timer > 70) {
                    gfx_sprite_external_mask(20, 49, img_press_key, img_press_key_mask, 0, 0);
                }

                if(justPressed(ROOFTOP_A)) {
                    scene_timer = 0;
                    audio_tones(sfx_menuclick);
                    game.setState(Game::FOREPLAY);
                    return;
                }
                if(justPressed(ROOFTOP_B)) {
                    audio_tones(sfx_menutoggle);
                    menu_active = true;
                    return;
                }
            } else {
                gfx_clear(GfxDark);
            }
            break;

        case Game::FOREPLAY:
            gfx_clear(GfxDark);
            if(scene_timer++ > 60) {
                scene_timer = 0;
                audio_tones(sfx_startgame);
                startGame();
            }
            break;

        case Game::GAMEOVER_WAIT:
        case Game::GAMEOVER:
        case Game::PLAYING: {
            // Update game
            Chopper& chopper = game.chopper;
            if(game.state < Game::GAMEOVER_WAIT) {
                if(!chopper.rope.moving || chopper.timeout == 0) handleInput();
            }
            switch(game.update()) {
            case Game::END_GAME:
                startTitle();
                return;
            case Game::POINT_SCORED:
                if(!audio_playing()) audio_tones(sfx_score);
                break;
            case Game::DUDE_SPAWNED:
                audio_tones(sfx_spawn);
                break;
            case Game::UFO_SPAWNED:
                audio_tones(sfx_ufo);
                break;
            case Game::BUILDING_COLLAPSING:
                audio_tone(80 + rand() % 60);
                break;
            case Game::BUILDING_COLLAPSED:
            case Game::PLAYER_DIED:
                audio_stop();
                break;
            default:
                break;
            }
            if(game.spawn_timeout == 0) {
                if(game.dude_grabbed)
                    audio_tones(sfx_dudegrab);
                else if(chopper.rope.dude_enter)
                    audio_tones(sfx_dudeenter);
                else if(chopper.rope.stopped_moving)
                    audio_stop();
                else if(chopper.rope.moving && !audio_playing())
                    audio_tones(chopper.rope.target_length == 0 ? sfx_ropeup : sfx_ropedown);
            }

            // Start drawing
            drawBackground();

            // Draw ufo
            if(game.ufo.active) {
                gfx_sprite_external_mask(
                    game.ufo.x,
                    game.ufo.y,
                    img_ufo_bg,
                    img_ufo_masks,
                    0,
                    ufo_frames[game.ufo.current_frame]);
            }

            // Draw buildinfs/score
            drawBuildings();
            drawScorePanel();

            // Draw dudes
            for(uint8_t i = 0; i < MAX_DUDES; i++) {
                Dude& dude = game.dudes.items[i];
                if(dude.active && dude.state > DudeInfo::IN_CHOPPER) {
                    uint8_t dude_x = dude.global_x + dude.local_x;
                    uint8_t dude_y = dude.global_y;
                    uint8_t dude_frame = dude.current_frame + dude.dir * 4;
                    if(dude.lifetime > DUDE_ENTER_TIME || dude.lifetime % 6 > 2) {
                        gfx_sprite_external_mask(
                            dude_x,
                            dude_y,
                            img_dude_bg,
                            img_dude_masks,
                            0,
                            dude_frames[dude_frame]);
                    }
                }
            }

            // Draw chopper
            if(chopper.active) {
                if(!chopper.exploding || chopper.counter < 95) {
                    // Draw rotor
                    gfx_sprite_external_mask(
                        chopper.x,
                        chopper.y,
                        img_rotor_bg,
                        img_rotor_masks,
                        0,
                        rotor_frames[(chopper.counter / 2) % 6]);
                }
                if(!chopper.exploding) {
                    // Draw body
                    gfx_sprite_external_mask(
                        chopper.x,
                        chopper.y + 4,
                        img_chopper_bg,
                        img_chopper_masks,
                        0,
                        chopper_frames[chopper.current_frame]);
                    // Draw rope
                    const int16_t rope_length = (int16_t)roundf(chopper.rope.length);
                    for(int16_t i = 0; i < rope_length; i++) {
                        if(i % 3 > 0) gfx_pixel(chopper.rope.x, chopper.rope.y + i, GfxDark);
                        if(i > 0 && i == rope_length - 1)
                            gfx_hline(chopper.rope.x - 1, chopper.rope.y + i, 3, GfxDark);
                    }
                } else {
                    // Draw explosion
                    float fac = fmaxf(0.1f, 1.3f - chopper.counter / 120.0f);
                    if(fac > 0.2f) {
                        int8_t dir = chopper.current_frame < 3 ? 8 : -8;
                        int8_t offsy = chopper.counter / 14;
                        drawCircle(
                            chopper.x + 10 + (-1 + rand() % 3),
                            chopper.y + 4 + 4 + offsy,
                            fabsf(sinf(chopper.counter / 2.0f) * 6 * fac));
                        if(4 * fac > 1)
                            drawCircle(
                                chopper.x + 10 + dir + (-2 + rand() % 5),
                                chopper.y + 4 + 4,
                                fabsf(sinf(chopper.counter / 4.0f) * 4 * fac));
                        if(3 * fac > 1)
                            drawCircle(
                                game.ufo.x + 6 + (-1 + rand() % 3),
                                game.ufo.y + 6 + offsy,
                                fabsf(sinf(chopper.counter / 3.0f) * 7 * fac));
                        audio_tone(80 + rand() % 160);
                    } else
                        audio_stop();
                }
            }

            // Draw game over message
            if(game.state == Game::GAMEOVER) {
                if(game.gameover_counter == 60) {
                    audio_tones(sfx_gameover);
                    if(game.score > game.hiscore) {
                        game.hiscore = game.score;
                        save_dirty = true;
                    }
                }
                if(game.gameover_counter > GAMEOVER_MSG_FRAME &&
                   game.gameover_counter < GAMEOVER_DURATION - 60) {
                    drawText(40, 23, "GAME");
                    drawText(67, 23, "OVER");
                }
            } else if(justPressed(ROOFTOP_B)) {
                audio_tones(sfx_menutoggle);
                menu_active = true;
            }
            break;
        }

        default:
            break;
        }
}

//----------------------------------------------------------------------------
// Boot code
//----------------------------------------------------------------------------

void rooftop_start(uint16_t hiscore) {
    audio_enabled = platform_sound_default();
    game.hiscore = hiscore;

    // Add the buildings
    game.buildings.add(7, 64 - img_building1[1] + 4);
    game.buildings.add(29, 64 - img_building2[1] + 4);
    game.buildings.add(52, 64 - img_building3[1]);
    game.buildings.add(75, 64 - img_building4[1] + 1);
    game.buildings.add(128 - img_building5[0], 64 - img_building5[1] - 4);
    game.setState(Game::SPLASH);
}

void rooftop_update(uint8_t held, uint8_t press_edges) {
    frame_count++;
    buttons_held = held;
    buttons_pressed = press_edges;
    nextFrame();
}

bool rooftop_take_hiscore(uint16_t* hiscore) {
    if(!save_dirty) return false;
    *hiscore = game.hiscore;
    save_dirty = false;
    return true;
}
