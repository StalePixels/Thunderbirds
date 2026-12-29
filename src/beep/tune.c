/* A player for the music of the original. docs/map.md, "The tune", has its
 * format. It runs in the interrupt, and also on a computer for the test. */
#include <stdint.h>

#include "beep/tune.h"

#define NOTES       0xC041      /* a period of 2 bytes for each note */
#define SONG        0xCB29      /* a sequence of 2 bytes for each channel */
#define PART_LOW    0xCAF3      /* where the parts are */
#define PART_HIGH   0xCB0E
#define SOUNDS      0xCB82      /* 10 bytes each */
#define ORNAMENTS   0xCBA2      /* 8 bytes each */

typedef struct {
    uint16_t sequence, part, at;
    uint16_t sound;
    uint8_t repeat, up, ended, wait, on, note;
    uint8_t ornament, orn_plays, orn_new, orn_on, orn_wait, orn_left;
    uint16_t orn_at;
    uint8_t slot[8];            /* the sounds that the parts name */
} channel_t;

typedef struct {
    uint16_t period, move, step;
    uint16_t sound;
    uint8_t level, gate, delay, count, stage, flags;
} voice_t;

#define F_TONE      1
#define F_NOISE     2
#define F_SHAPE     4           /* the AY's own envelope */

static channel_t channels[3];
static voice_t voices[3];
static uint8_t mixer, playing;

static const uint8_t tone_mask[3] = { 0xFE, 0xFD, 0xFB };
static const uint8_t noise_mask[3] = { 0xF7, 0xEF, 0xDF };
static const uint8_t mute[3] = { 0x09, 0x12, 0x24 };

static channel_t *c;
static voice_t *v;
static uint8_t which;

static uint16_t word(uint16_t a)
{
    return tune_byte(a) | (uint16_t)tune_byte(a + 1) << 8;
}

static void silence(void)
{
    uint8_t n;

    mixer |= 0x3F;
    ay(7, mixer);
    ay(8, 0);
    ay(9, 0);
    ay(10, 0);
    ay(11, 1);
    ay(12, 0);
    ay(13, 0);
    for (n = 0; n != 3; ++n)
        voices[n].flags = 0;
}

void tune_start(void)
{
    uint8_t n, k;

    silence();
    for (n = 0; n != 3; ++n) {
        c = &channels[n];
        c->sequence = word(SONG + 2 * n);
        c->sound = SOUNDS;
        c->repeat = c->wait = 1;
        c->up = c->ornament = 0;        /* an ornament that plays goes on */
        c->ended = c->on = 0xFF;
        for (k = 0; k != 8; ++k)
            c->slot[k] = 10 * k;
    }
    playing = 0xFF;
}

/* --- a voice ----------------------------------------------------------------*/

static void voice_off(void)
{
    v->level = 0;
    mixer |= mute[which];
    v->flags = 0;
}

static void voice_on(uint8_t length)
{
    uint8_t n, f = tune_byte(v->sound + 9), m = mixer | mute[which];

    v->gate = length;
    v->delay = tune_byte(v->sound + 5);
    n = (tune_byte(v->sound + 6) & 0x7F) >> 1;
    v->count = n ? n : 1;
    v->step = word(v->sound + 7);
    v->move = 0;
    v->flags = f;
    if (f & F_TONE)
        m &= tone_mask[which];
    if (f & F_NOISE)
        m &= noise_mask[which];
    mixer = m;
    v->stage = 0;
    if (f & F_SHAPE) {
        ay(13, tune_byte(v->sound));
        ay(11, tune_byte(v->sound + 4));
        ay(12, 0);
        v->level = 0xFF;
    }
}

/* The pitch goes up and down after a delay. */
static void voice_wave(void)
{
    uint8_t n;

    if (v->delay) {
        if (v->delay == 0xFF || --v->delay)
            return;
    }
    v->move += v->step;
    if (--v->count)
        return;
    n = tune_byte(v->sound + 6);
    if (!n)
        return;
    if (n & 0x80) {
        v->delay = 0xFF;
        return;
    }
    v->count = n;
    v->step = -v->step;
}

static void voice_step(void)
{
    uint8_t n, top;

    if ((mixer & mute[which]) == mute[which])
        return;
    if (v->gate && v->gate != 0xFF)
        --v->gate;
    voice_wave();
    if (tune_byte(v->sound + 9) & F_SHAPE) {
        if (!v->gate)
            voice_off();
        return;
    }
    switch (v->stage) {
    case 0:
        n = v->level + tune_byte(v->sound);
        top = tune_byte(v->sound + 4);
        if (n >= top) {
            n = top;
            v->stage = 1;
        }
        v->level = n;
        break;
    case 1:
        n = v->level + tune_byte(v->sound + 1);
        top = tune_byte(v->sound + 2);
        if ((n & 0x80) || n < top) {
            n = top;
            v->stage = 2;
        }
        v->level = n;
        break;
    case 2:
        if (!v->gate)
            v->stage = 3;
        break;
    default:
        n = v->level + tune_byte(v->sound + 3);
        if (n & 0x80)
            voice_off();
        else
            v->level = n;
    }
}

static void voices_play(void)
{
    uint8_t n, noise = 0;
    uint16_t p;

    if ((mixer & 0x3F) == 0x3F)
        return;
    for (which = 0; which != 3; ++which) {
        v = &voices[which];
        voice_step();
    }
    ay(7, mixer);
    for (n = 0; n != 3; ++n) {
        p = voices[n].period + voices[n].move;
        ay(2 * n, (uint8_t)p);
        ay(2 * n + 1, (uint8_t)(p >> 8));
        if (voices[n].flags & F_NOISE)
            noise = (uint8_t)p;
    }
    ay(6, noise >> 3 | (uint8_t)(noise << 5));
    for (n = 0; n != 3; ++n)
        ay(8 + n, (voices[n].level < 0x7F ? voices[n].level : 0x7F) >> 3);
}

/* --- a channel --------------------------------------------------------------*/

static void pitch(uint8_t note)
{
    v->period = word(NOTES + (uint8_t)(2 * note));
}

static void ornament_step(void)
{
    uint16_t at;
    uint8_t b;

    if ((v->flags & 0x80) || !c->orn_on)
        return;
    if (!c->orn_plays) {
        c->orn_on = 0;
        return;
    }
    if (!c->orn_new) {
        if (--c->orn_wait)
            return;
        if (--c->orn_left) {
            b = tune_byte(++c->orn_at);
            c->orn_wait = b & 7;
            pitch((b >> 3) + c->note);
            return;
        }
    }
    at = ORNAMENTS + 8 * (uint16_t)c->orn_plays;
    b = tune_byte(at);
    if (!(b & 0x80) && !c->orn_new) {
        c->orn_left = 1;
        return;
    }
    c->orn_new = 0;
    c->orn_wait = b >> 3 & 7;
    c->orn_left = (b & 7) + 1;
    c->orn_at = at;
    pitch(c->note);
}

/* A byte from 0x80 on in a part. */
static void command(void)
{
    uint8_t a = tune_byte(c->at);

    if (a == 0xFF) {
        c->ended = 0xFF;
        return;
    }
    ++c->at;
    if (a < 0x88)
        c->sound = SOUNDS + c->slot[a & 7];
    else if (a < 0xC0)
        c->ornament = a & 0x0F;
    else if (a != 0xC2)
        c->at += 3;
}

/* The next part of the sequence. Returns 0 at its end. */
static uint8_t part_next(void)
{
    uint8_t a;

    if (--c->repeat) {
        c->at = c->part;
        c->ended = 0;
        return 1;
    }
    c->repeat = 1;
    for (;;) {
        a = tune_byte(c->sequence);
        if (a == 0xFF) {
            c->on = 0;
            return 0;
        }
        ++c->sequence;
        if (a < 0x80)
            break;
        if (a == 0xFE)
            c->up = tune_byte(c->sequence++);
        else if (a < 0xC0)
            c->repeat = a & 0x1F;
        else
            c->slot[a & 7] = tune_byte(c->sequence++);
    }
    c->ended = 0;
    c->part = c->at = tune_byte(PART_LOW + a) | (uint16_t)tune_byte(PART_HIGH + a) << 8;
    return 1;
}

static void channel_step(void)
{
    uint8_t a;

    ornament_step();
    if (c->ended && !part_next())
        return;
    if (--c->wait) {
        if (tune_byte(c->at) & 0x80)
            command();
        return;
    }
    while ((a = tune_byte(c->at)) & 0x80) {
        command();
        if (c->ended && !part_next())
            return;
    }
    ++c->at;
    if (a == 0x7F) {
        c->wait = tune_byte(c->at++);
        return;
    }
    if (a == 0x7E) {
        v->period = word(c->at);
        c->at += 2;
    } else {
        c->note = a + c->up + 12;
        pitch(c->note);
    }
    c->orn_plays = c->ornament;     /* a part can name the next one early */
    c->orn_on = c->orn_new = 1;
    c->wait = tune_byte(c->at++);
    v->sound = c->sound;
    voice_on(c->wait);
}

void tune_step(void)
{
    if (!tune_on) {
        if (playing)
            silence();
        playing = 0;
        return;
    }
    if (playing < 2)
        tune_start();
    voices_play();
    if (!(channels[0].on | channels[1].on | channels[2].on)) {
        playing = (mixer & 0x3F) != 0x3F;
        return;
    }
    for (which = 0; which != 3; ++which) {
        c = &channels[which];
        v = &voices[which];
        channel_step();
    }
}
