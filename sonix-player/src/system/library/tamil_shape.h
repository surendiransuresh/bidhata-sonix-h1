#ifndef TAMIL_SHAPE_H
#define TAMIL_SHAPE_H

#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

// Tamil syllables are replaced by private-use codes (U+E000 + consonant*16 +
// sign) that tamil.otf carries as ready-made, shaped glyphs.

static int tamil_sign(uint32_t c) {
    switch (c) {
    case 0x0BBE: return 1;  case 0x0BBF: return 2;  case 0x0BC0: return 3;
    case 0x0BC1: return 4;  case 0x0BC2: return 5;  case 0x0BC6: return 6;
    case 0x0BC7: return 7;  case 0x0BC8: return 8;  case 0x0BCA: return 9;
    case 0x0BCB: return 10; case 0x0BCC: return 11; case 0x0BCD: return 12;
    default: return 0;
    }
}

static bool tamil_is_cons(uint32_t c) {
    switch (c) {
    case 0x0B95: case 0x0B99: case 0x0B9A: case 0x0B9C: case 0x0B9E:
    case 0x0B9F: case 0x0BA3: case 0x0BA4: case 0x0BA8: case 0x0BA9:
    case 0x0BAA: case 0x0BAE: case 0x0BAF: case 0x0BB0: case 0x0BB1:
    case 0x0BB2: case 0x0BB3: case 0x0BB4: case 0x0BB5: case 0x0BB7:
    case 0x0BB8: case 0x0BB9:
        return true;
    default:
        return false;
    }
}

static size_t tamil_put(char *w, uint32_t c) {
    if (c < 0x80) { w[0] = (char)c; return 1; }
    if (c < 0x800) { w[0] = (char)(0xC0 | (c >> 6)); w[1] = (char)(0x80 | (c & 0x3F)); return 2; }
    if (c < 0x10000) {
        w[0] = (char)(0xE0 | (c >> 12)); w[1] = (char)(0x80 | ((c >> 6) & 0x3F));
        w[2] = (char)(0x80 | (c & 0x3F)); return 3;
    }
    w[0] = (char)(0xF0 | (c >> 18)); w[1] = (char)(0x80 | ((c >> 12) & 0x3F));
    w[2] = (char)(0x80 | ((c >> 6) & 0x3F)); w[3] = (char)(0x80 | (c & 0x3F)); return 4;
}

// Returns a new malloc'd string, or NULL when nothing changed (or on failure).
static char *tamil_visual_order(const char *s) {
    size_t len = strlen(s), n = 0;
    uint32_t *cp = malloc((len + 1) * sizeof(*cp));
    char *res = malloc(len + 8);
    if (!cp || !res) { free(cp); free(res); return NULL; }

    for (const unsigned char *p = (const unsigned char *)s; *p;) {
        uint32_t c; int k;
        if (*p < 0x80)            { c = *p; k = 1; }
        else if ((*p >> 5) == 6)  { c = *p & 0x1F; k = 2; }
        else if ((*p >> 4) == 14) { c = *p & 0x0F; k = 3; }
        else                      { c = *p & 0x07; k = 4; }
        for (int i = 1; i < k && p[i]; i++) c = (c << 6) | (p[i] & 0x3F);
        p += k; cp[n++] = c;
    }

    char *w = res; bool changed = false; size_t i = 0;
    while (i < n) {
        uint32_t c = cp[i];
        uint32_t n1 = i + 1 < n ? cp[i + 1] : 0, n2 = i + 2 < n ? cp[i + 2] : 0,
                 n3 = i + 3 < n ? cp[i + 3] : 0;
        int idx = -1, sgn = 0; size_t used = 0;
        if (c == 0x0B95 && n1 == 0x0BCD && n2 == 0x0BB7) {          // kssa
            idx = 37; used = 3; sgn = tamil_sign(n3);
        } else if (c == 0x0BB8 && n1 == 0x0BCD && n2 == 0x0BB0 && n3 == 0x0BC0) { // sri
            w += tamil_put(w, 0xE000 + 38 * 16); i += 4; changed = true; continue;
        } else if (tamil_is_cons(c)) {
            idx = (int)(c - 0x0B95); used = 1; sgn = tamil_sign(n1);
        }
        if (idx >= 0 && sgn) {
            w += tamil_put(w, 0xE000 + (uint32_t)idx * 16 + (uint32_t)sgn);
            i += used + 1; changed = true; continue;
        }
        if (idx == 37) {
            w += tamil_put(w, 0xE000 + 37 * 16); i += 3; changed = true; continue;
        }
        w += tamil_put(w, c); i++;
    }
    *w = 0;
    free(cp);
    if (!changed) { free(res); return NULL; }
    return res;
}

#endif
