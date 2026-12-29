/* The painter of rooms. docs/map.md, "Rooms", has the method. */
#include <string.h>
#include "paint/paint.h"

const shapes_t shapes[4] = {
    { 0x61D8, 0x6278, 0x8072, { 0x7072, 0x7872 }, 0xECF1, 69, 1 },
    { 0x6298, 0x6338, 0x7F34, { 0x6F34, 0x7734 }, 0xECFF, 46, 1 },
    { 0x6298, 0x6338, 0x7678, { 0x6BF8, 0x7078 }, 0xECD1, 38, 0 },
    { 0x6298, 0x6338, 0x790E, { 0x6B0E, 0x710E }, 0xECC0, 36, 1 }
};

static const shapes_t *s;
static u8 row[34][4];       /* the bits of a block, with an empty row around */
static u8 cover[32][4];     /* what the block covers */
static uint32_t dice;

static u8 roll(void)
{
    u8 out = (u8)(dice >> 24) & 0x80;

    dice <<= 1;
    if (!out)
        dice ^= 0x1D872B41UL;
    return (u8)dice;
}

static u8 cell_front;       /* 0 or FRONT, for each pixel of the block */

/* 8 x 8 pixels of a block: its colours, and the black edge where it covers and
 * has no colour. `to` is the first of 8 lines, 256 apart. A row of `covers` is
 * 4 bytes after the one before. */
#ifdef HOST

static void cell_paint(const u8 *art, u8 *to, const u8 *covers)
{
    u8 x, y, bits;

    for (y = 8; y; --y, covers += 4, to += 256 - 8)
        for (x = 8, bits = *covers; x; --x, ++to, ++art, bits <<= 1)
            if (*art != CLEAR)
                *to = *art | cell_front;
            else if (bits & 0x80)
                *to = C_EDGE | cell_front;
}

#define line_fill(y)    memset(room_line(y), C_BLACK, 256)

#else

#include "dma/dma.h"

static void cell_paint(const u8 *art, u8 *to, const u8 *covers) __preserves_regs(iyh, iyl) __z88dk_callee __naked
{
    (void)art;
    (void)to;
    (void)covers;
    __asm
    MACRO CELL_PIXEL
    LOCAL clear, next
    ld a,(hl)
    inc hl
    cp 0xE3                     ; CLEAR
    jr z,clear
    or b
    ld (de),a
    sla c
    jr next
clear:
    sla c
    jr nc,next
    ld a,1                      ; C_EDGE
    or b
    ld (de),a
next:
    inc e
    ENDM

    pop af                      ; the return address
    pop hl                      ; art
    pop de                      ; to
    pop bc                      ; covers
    push af
    push bc
    ld a,(_cell_front)
    ld b,a
cell_row:
    ex (sp),hl
    ld c,(hl)
    add hl,4
    ex (sp),hl
    CELL_PIXEL
    CELL_PIXEL
    CELL_PIXEL
    CELL_PIXEL
    CELL_PIXEL
    CELL_PIXEL
    CELL_PIXEL
    CELL_PIXEL
    ld a,e
    sub 8
    ld e,a
    inc d
    ld a,d
    and 7
    jp nz,cell_row
    pop bc
    ret
    __endasm;
}

#define line_fill(y)    sp_dma_fill(room_line(y), 256, C_BLACK)

#endif

/* A pixel covers its 8 neighbours too: from the 34 rows of `row` to `cover`. */
#ifdef HOST

static void covers_make(void)
{
    u8 y, a, b, c, d;
    const u8 *q = row[0];
    u8 *to = cover[0];

    for (y = 32; y; --y) {
        a = q[0] | q[4] | q[8];
        b = q[1] | q[5] | q[9];
        c = q[2] | q[6] | q[10];
        d = q[3] | q[7] | q[11];
        q += 4;
        *to++ = a | a >> 1 | (u8)(a << 1) | b >> 7;
        *to++ = b | b >> 1 | (u8)(b << 1) | (u8)(a << 7) | c >> 7;
        *to++ = c | c >> 1 | (u8)(c << 1) | (u8)(b << 7) | d >> 7;
        *to++ = d | d >> 1 | (u8)(d << 1) | (u8)(c << 7);
    }
}

#else

static void covers_make(void) __preserves_regs(iyh, iyl) __naked
{
    __asm
    MACRO COVER_THREE to            ; the same column of three rows
    ld a,(hl)
    add hl,4
    or (hl)
    add hl,4
    or (hl)
    ld to,a
    ENDM

    push iy
    ld iy,_cover
    ld hl,_row
    ld a,32
cover_row:
    push af
    push hl
    COVER_THREE b
    add hl,-7
    COVER_THREE c
    add hl,-7
    COVER_THREE d
    add hl,-7
    COVER_THREE e
    ; a byte with those of its neighbours: the bits to the left, itself, the
    ; bits to the right
    ld a,c
    rla
    ld a,b
    rla
    or b
    ld h,a
    ld a,b
    srl a
    or h
    ld (iy+0),a
    ld a,d
    rla
    ld a,c
    rla
    or c
    ld h,a
    ld a,b
    rra
    ld a,c
    rra
    or h
    ld (iy+1),a
    ld a,e
    rla
    ld a,d
    rla
    or d
    ld h,a
    ld a,c
    rra
    ld a,d
    rra
    or h
    ld (iy+2),a
    ld a,e
    add a,a
    or e
    ld h,a
    ld a,d
    rra
    ld a,e
    rra
    or h
    ld (iy+3),a
    ld bc,4
    add iy,bc
    pop hl
    add hl,bc
    pop af
    dec a
    jp nz,cover_row
    pop iy
    ret
    __endasm;
}

#endif

static void block_paint(u8 col, u8 line, u8 id)
{
    u8 front = id >= 0xC0 ? FRONT : 0, set = id >= 0x60 && id < 0xC0;
    u8 cx, y, n;
    u8 ch[16];
    u8 *to, *q;
    const u8 *p;
    u16 at = s->blocks + 16 * (u16)(front ? id - 0xC0 : id), from;

    for (n = 0; n != 16; ++n)
        ch[n] = og(at + n);
    for (n = 0; n != 16; ++n) {
        q = &row[(n & 12) * 2 + 1][n & 3];
        if (!ch[n]) {               /* it is empty in both sets */
            for (y = 8; y; --y, q += 4)
                *q = 0;
            continue;
        }
        from = s->bits[set] + 8 * (u16)ch[n];
        if ((from & 0x1FFF) > 0x1FF8)
            for (y = 0; y != 8; ++y, q += 4)
                *q = og(from + y);
        else
            for (p = og_at(from), y = 8; y; --y, q += 4)
                *q = *p++;
    }
    covers_make();
    cell_front = front;
    for (n = 0; n != 16 && line < ROOM_LINES; line += 8) {
        to = room_line(line) + 8 * (u16)col;
        q = cover[n * 2];
        for (cx = col; !(cx & 32) && cx != col + 4; ++cx, ++n, ++q, to += 8)
            if (ch[n] || q[0] | q[4] | q[8] | q[12] | q[16] | q[20] | q[24] | q[28])
                cell_paint(tile_art(set, ch[n]), to, q);
        n = (n + 3) & 0x1C;
    }
}

void room_paint(u8 number, u8 r)
{
    u16 at, end, i;
    u8 v, x, y, pass, n, place, id;
    u8 *to;

    s = &shapes[number - 1];
    dice = r + 1;
    dice |= dice << 8;
    dice |= dice << 16;
    memset(row[0], 0, 4);
    memset(row[33], 0, 4);
    for (y = 0; y != ALL_LINES; ++y)
        line_fill(y);
    if (number != 1 || r != 0x1E)
        for (y = 0; y != ROOM_LINES; y += 4) {
            to = room_line(y) + (s->noise_from ? 8 : 0);
            for (n = 32; n; --n, to += 8) {
                v = roll();
                if (v & 0x20)
                    to[2] = C_NOISE;
                if (v & 0x02)
                    to[6] = C_NOISE;
                if (n == 32)
                    roll();
            }
        }
    for (n = 0; n != 32; ++n) {
        v = (roll() & 3) * 8;
        for (y = 0; y != 8; ++y) {
            place = og((number == 1 && r == 0x1E ? 0xC255 : s->ground) + v + y);
            to = room_line(ROOM_LINES + y) + 8 * (u16)n;
            for (x = 8; x; --x, place <<= 1)
                *to++ = place & 0x80 ? C_GROUND : C_GROUND + 1;
        }
    }
    at = s->rooms + 2 * (u16)(r ? r - 1 : s->count - 1);
    /* The last list has no end in the table. The original has this for it. */
    n = (u8)(og(at + 2) - og(at)) >> 1;
    if (n == 0x44)
        n = 0x19;
    at = s->lists + (og(at) | (u16)og(at + 1) << 8);
    end = at + 2 * (u16)n;
    for (pass = 0; pass != 2; ++pass)
        for (i = at; i != end; i += 2) {
            id = og(i + 1);
            if ((id >= 0xC0) != pass)
                continue;
            place = og(i);
            block_paint(place & 31, (place >> 5) * 16, id);
        }
}
