/* The start-up, then the title and the missions. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>
#include <intrinsic.h>

#include "irq/irq.h"
#include "mem/mem.h"
#include "spooge.h"
#include "game/game.h"
#include "rules/bank.h"
#include "view/view.h"
#include "late/effects.h"
#include "beep/speaker.h"

/* Room for the table of 32 bytes, which starts at a multiple of 32. */
static uint8_t vectors[63];
uint8_t line_number;

#define RULES(f)    ((uint8_t)(uint16_t)sp_far16(f, SP_BANK16(mission_number > 2 ? BANK_LATE : BANK_RULES)))
#define VIEW(f)     ((uint8_t)(uint16_t)sp_far16(f, SP_BANK16(BANK_VIEW)))

static const uint8_t groups[4] = { GROUP_M1, GROUP_M2, GROUP_M3, GROUP_M4 };
static const uint8_t screens[4] = { GROUP_SCREEN1, GROUP_SCREEN2, GROUP_SCREEN3, GROUP_SCREEN4 };
static const uint8_t rooms[4] = { SET_ROOM1, SET_ROOM2, SET_ROOM3, SET_ROOM4 };
static const uint8_t people[4] = { SET_PEOPLE1, SET_PEOPLE2, SET_PEOPLE3, SET_PEOPLE4 };
static const uint8_t panels[4] = { SET_PANEL1, SET_PANEL2, SET_PANEL3, SET_PANEL4 };

/* A mission from the card. Its screen shows first. */
static void mission_load(void)
{
    uint8_t m = mission_number - 1;

    card_begin();
    load_group(screens[m]);
    VIEW(view_dark);            /* a palette shows when it loads */
    card_begin();
    load_palette(rooms[m], RPC_SELECT_LAYER_2_PALETTE_0);
    load_palette(people[m], RPC_SELECT_SPRITES_PALETTE_0);
    load_palette(panels[m], RPC_SELECT_LAYER_2_PALETTE_1);
    VIEW(view_screen);
    card_begin();
    load_group(groups[m]);
    card_end();
    VIEW(view_mission);
    sp_far16(effects_make, SP_BANK16(BANK_LATE));
    ZXN_NEXTREG(0x43, 0x04);
}

/* The title again, as the start-up shows it. */
static void title_load(void)
{
    ZXN_NEXTREG(0x43, 0x00);
    card_begin();
    sp_far8(loading_load, SPO_PAGE_DISK);
    card_end();
    ZXN_NEXTREG(0x43, 0x00);
}

/* The messages at the end of a mission: the number of the rules' end, and what
 * each mission says to it. 0: no message. */
static const uint8_t end_says[4][5] = {
    { 0, 7, 8, 11, 0 }, { 0, 7, 8, 11, 15 }, { 0, 7, 8, 11, 15 }, { 0, 0, 12, 11, 0 }
};

static void say(uint8_t n)
{
    line_number = n;
    VIEW(line_tell);
}

static uint8_t fire(void)
{
    keys_read();
    return keys_now & FIRE;
}

/* A line until its end, or until fire when `skip` is 1. */
static void say_out(uint8_t n, uint8_t skip)
{
    say(n);
    while (message_on) {
        VIEW(view_wait);
        if (skip && fire())
            return;
    }
}

/* The end of a mission. Its message comes again until fire. */
static void ending(uint8_t end)
{
    uint8_t m = mission_number - 1, n = end_says[m][end];

    if (end == 1 && m != 2) {
        /* Who is in trouble. */
        if (who[0].dead != who[1].dead && !(m == 0 && m1.saved))
            say_out((m == 0 ? 12 : m == 1 ? 13 : 16) + (who[0].dead ? 0 : 1), 0);
        if (m == 3)
            n = m4.fuse ? 13 : m4.disarmed ? 14 : 15;
    }
    for (;;) {
        say(n);
        do {
            VIEW(view_wait);
            if (fire())
                return;
        } while (message_on);
        if (end == 2 && (m == 2 || m == 3))
            n = 9;
    }
}

/* Returns 1 to play again, 0 to leave for the title. */
static uint8_t mission_play(void)
{
    uint8_t end;

    if (VIEW(page_wheel))
        return 0;
    if (mission_number > 2)
        sp_far16(begin_late, SP_BANK16(BANK_LATE));
    else
        sp_far16(begin_early, SP_BANK16(BANK_RULES));
    VIEW(view_panel);
    for (;;) {
        keys_read();
        end = RULES(pass);
        VIEW(view_pass);
        if (key_leave)
            return 0;
        if (key_again)
            return 1;
        if (key_pause) {
            while (row(5) & 1)
                VIEW(view_wait);
            say(10);
            while (!(row(5) & 1))
                VIEW(view_wait);
            while (row(5) & 1)
                VIEW(view_wait);
            VIEW(line_empty);
        }
        if (end) {
            ending(end);
            return 1;
        }
    }
}

int main(void)
{
    uint8_t r;

    intrinsic_di();
    ZXN_NEXTREG(REG_TURBO_MODE, 0x03);      /* 28 MHz */
    sp_far8(boot_run, SPO_PAGE_BOOT);
    sp_far8(sound_start, PAGE_BEEP);
    load_group(GROUP_MUSIC);
    tune_ready = 1;
    VIEW(view_start);
    sp_irq_im2_on((void *)(((uint16_t)vectors + 31) & 0xFFE0), sp_video_is_60hz() ? frame_60 : frame_50);
    for (;;) {
        card_begin();
        load_group(GROUP_TITLE);
        card_end();
        VIEW(page_title_keep);
        mission_number = VIEW(page_title);
        mission_load();
        while (!fire())
            frame_wait();
        for (;;) {
            if (VIEW(page_controls))
                break;
            if (mission_number != 1) {
                r = VIEW(page_password);
                if (r == 2)
                    break;
                if (!r)
                    continue;
            }
            while (mission_play())
                ;
            break;
        }
        VIEW(view_leave);
        title_load();
    }
}
