#include "library.h"
#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const Color white = {248, 248, 246, 255}, ink = {6, 11, 23, 255},
                   orange = {255, 79, 36, 255}, soft = {165, 182, 201, 255},
                   rule = {59, 73, 90, 255};

/* Decode on one worker. Texture creation and destruction stay on the renderer
   thread. Catalog refresh and renderer teardown both drain the worker. */
typedef struct {
    int id;
    SDL_Texture *texture;
    bool loaded;
} Slide;
static Slide slides[3];
static struct {
    SDL_Thread *thread;
    SDL_atomic_t done;
    int id;
    char path[PATH_MAX];
    SDL_Surface *surface;
} job;
static int last = -1, previous = -1;
static float switched;
static SDL_Texture *shade;
static int decode(void *unused) {
    (void)unused;
    job.surface = cover_read_bmp(job.path);
    SDL_AtomicSet(&job.done, 1);
    return 0;
}
static void join(void) {
    if (job.thread)
        SDL_WaitThread(job.thread, NULL);
    job.thread = NULL;
}
void library_release(void) {
    join();
    SDL_FreeSurface(job.surface);
    job.surface = NULL;
    for (int i = 0; i < 3; i++) {
        SDL_DestroyTexture(slides[i].texture);
        slides[i] = (Slide){0};
    }
    SDL_DestroyTexture(shade);
    shade = NULL;
    last = previous = -1;
}
static Slide *lookup(int id) {
    for (int i = 0; i < 3; ++i)
        if (slides[i].loaded && slides[i].id == id)
            return &slides[i];
    return NULL;
}
static void install_slide(int id, int current, int count) {
    int slot = 0;
    for (int i = 0; i < 3; i++) {
        int d = abs(slides[i].id - current);
        if (!slides[i].loaded || (d > 1 && d < count - 1)) {
            slot = i;
            break;
        }
    }
    Slide *s = &slides[slot];
    SDL_DestroyTexture(s->texture);
    *s = (Slide){id, NULL, true};
    if (job.surface) {
        s->texture = SDL_CreateTextureFromSurface(renderer, job.surface);
        if (s->texture)
            SDL_SetTextureBlendMode(s->texture, SDL_BLENDMODE_BLEND);
        SDL_FreeSurface(job.surface);
        job.surface = NULL;
    }
}
static void warm(MiniApp *apps, int pos, int count, bool first) {
    if (job.thread) {
        if (!SDL_AtomicGet(&job.done))
            return;
        join();
        int d = abs(job.id - pos);
        if (d <= 1 || d == count - 1)
            install_slide(job.id, pos, count);
        else {
            SDL_FreeSurface(job.surface);
            job.surface = NULL;
        }
    }
    int ids[] = {pos, (pos + 1) % count, (pos + count - 1) % count};
    for (int k = 0; k < 3; k++) {
        int id = ids[k];
        if (lookup(id))
            continue;
        job.id = id;
        snprintf(job.path, sizeof job.path, "%s", apps[id].hero);
        if (!job.path[0]) {
            install_slide(id, pos, count);
            continue;
        }
        SDL_AtomicSet(&job.done, 0);
        if (first && !k) {
            decode(NULL);
            install_slide(id, pos, count);
        } else {
            job.thread = SDL_CreateThread(decode, "artwork", NULL);
            if (!job.thread) {
                decode(NULL);
                install_slide(id, pos, count);
            }
            break;
        }
    }
}
static Color accent(const MiniApp *a) {
    unsigned r, g, b;
    if (strlen(a->accent) == 6 && sscanf(a->accent, "%02x%02x%02x", &r, &g, &b) == 3)
        return RGB(r, g, b);
    return orange;
}
static void load_cover(MiniApp *a) {
    if (!a->builtin)
        cover_load(&a->cover, renderer, a->path, a->id, a->name);
}
/* The Create chooser and the resulting library entry share the same artwork.
   These previews are drawn locally. They never execute an installed app. */
static void preview(int kit, float time, int cx, int cy) {
    Color colors[] = {orange, MINT, RGB(165, 140, 255)};
    if (kit == 0) {
        const unsigned pattern[] = {0x1111, 0x1010, 0x4444};
        int cursor = (int)(time * 7) % 16;
        for (int i = 0; i < 16; i++) {
            int x = cx - 237 + i * 30;
            for (int j = 0; j < 3; j++) {
                int y = cy - 68 + j * 49;
                Color c = pattern[j] & (1 << i) ? colors[j] : RGB(38, 46, 71);
                if (i == cursor)
                    roundrect(x - 2, y - 2, 28, 45, 6, PAPER);
                roundrect(x, y, 24, 41, 5, c);
            }
            int h = 6 + 14 * (1 + sinf(i * 3.6f + time * 5));
            fill(x + 9, cy + 112 - h, 6, h, colors[i % 3]);
        }
        mono(cx - 236, cy - 119, 23, MINT, "01   /   16 STEPS");
    } else if (kit == 1) {
        stars(time, cx - 246, cy - 137, 488, 270, 88, .85f);
        float y = cy + 35 * sinf(2.2f * time);
        for (int j = 0; j < 3; j++) {
            int x = cx + 207 - j * 50;
            int gap = cy + 31 * sinf(time * 2 + j * .73f);
            Color c = RGBA(255, 88, 47, 255 - j * 74);
            roundrect(x, cy - 133, 31, 78 + gap - cy, 10, c);
            roundrect(x, gap + 55, 31, 78 + cy - gap, 10, c);
        }
        triangle(cx - 77, y - 25, cx - 192 + 32 * sinf(time * 9), y, cx - 77, y + 25, orange);
        triangle(cx - 78, y - 53, cx + 69, y, cx - 78, y + 53, MINT);
        triangle(cx - 78, y - 30, cx - 19, y, cx - 78, y + 30, ink);
    } else if (kit == 2) {
        for (int j = 0; j < 16; j++) {
            float x = 0, y = 0;
            Color c = colors[(j / 6 + 1) % 3];
            c.a = 193;
            for (int i = 0; i <= 180; i++) {
                float u = i * .034906585f, r = 1 + .19f * sinf(5 * u + time + j * .077f);
                float a = cx + 190 * r * sinf(u + time * .18f + j * .023f);
                float b = cy + 105 * r * cosf(u + time * .18f + j * .022f);
                if (i)
                    line(x, y, a, b, c);
                x = a;
                y = b;
            }
        }
    } else if (kit == 3) {
        for (int i = 0; i < 120; i++) {
            float angle = i * .05235988f, x = sinf(angle), y = -cosf(angle);
            int r = i % 5 ? 119 : 106;
            line(cx + x * r, cy + y * r, cx + 131 * x, cy + 131 * y, i < 91 ? MINT : rule);
        }
        textf(cx - 92, cy - 42, 80, true, white, "24:%02d", 59 - (int)time % 60);
    } else {
        char s[4];
        snprintf(s, sizeof s, "%03d", ((int)time + 42) % 1000);
        for (int i = 0; i < 3; i++) {
            int x = cx - 194 + 134 * i;
            roundrect(x, cy - 92, 119, 184, 12, i == 2 ? orange : RGB(32, 44, 64));
            display_type(x + 22, cy - 62, 82, 138, false, white, (char[]){s[i], 0});
            fill(x, cy, 119, 3, ink);
        }
    }
}

static void background(MiniApp *a, int i, Uint8 opacity, float time) {
    Slide *s = lookup(i);
    if (s && s->texture) {
        SDL_SetTextureAlphaMod(s->texture, opacity);
        SDL_RenderCopy(renderer, s->texture, NULL, NULL);
    } else if (!a->builtin) {
        for (int k = 0; k < KIT_COUNT; k++)
            if (!strcmp(a->preview, kit_ids[k])) {
                preview(k, time, 716, 295);
                if (opacity < 255)
                    fill(425, 100, 599, 380, RGBA(6, 11, 23, 255 - opacity));
                return;
            }
        load_cover(a);
        SDL_Texture *cover = a->cover.texture;
        if (!cover)
            return;
        SDL_SetTextureAlphaMod(cover, opacity);
        SDL_SetTextureColorMod(cover, 50, 63, 87);
        cover_draw(&a->cover, renderer, &(SDL_Rect){0, 0, 1024, 768});
        SDL_SetTextureColorMod(cover, 255, 255, 255);
        cover_draw(&a->cover, renderer, &(SDL_Rect){432, 160, 592, 280});
        SDL_SetTextureAlphaMod(cover, 255);
    }
}
static void vignette(void) {
    if (!shade) {
        SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, 128, 96, 32, SDL_PIXELFORMAT_RGBA32);
        if (!s)
            return;
        for (int y = 0; y < 96; y++)
            for (int x = 0; x < 128; x++) {
                float left = clampf((68.f - x) / 35, 0, 1);
                float bottom = clampf((y - 49.f) / 31, 0, 1);
                float top = clampf((12.f - y) / 12, 0, 1);
                Uint8 alpha = (Uint8)(255 * fmaxf(bottom * .97f, fmaxf(top * .60f, left * .76f)));
                ((Uint32 *)s->pixels)[128 * y + x] = SDL_MapRGBA(s->format, 4, 9, 20, alpha);
            }
        shade = SDL_CreateTextureFromSurface(renderer, s);
        SDL_FreeSurface(s);
        if (shade)
            SDL_SetTextureBlendMode(shade, SDL_BLENDMODE_BLEND);
    }
    if (shade)
        SDL_RenderCopy(renderer, shade, NULL, NULL);
}
static void brand(const char *label) {
    fill(36, 28, 26, 26, orange);
    fill(42, 40, 14, 3, white);
    fill(48, 34, 3, 15, white);
    display_type(74, 19, 190, 40, false, white, "PocketLAB");
    if (label)
        mono(270, 31, 20, soft, label);
}
static void bottom(void) {
    line(32, 686, 992, 686, rule);
}
static void key(int x, const char *button, const char *label) {
    int y = 722, w = 36;
    if (!strcmp(button, "D")) {
        roundrect(x, y - 9, 47, 18, 9, white);
        roundrect(x + 14, y - 19, 19, 38, 9, white);
        triangle(x + 23, y - 16, x + 18, y - 9, x + 28, y - 9, ink);
        triangle(x + 23, y + 16, x + 18, y + 9, x + 28, y + 9, ink);
        triangle(x + 4, y, x + 12, y - 6, x + 12, y + 6, ink);
        triangle(x + 43, y, x + 35, y - 6, x + 35, y + 6, ink);
        w = 50;
    } else if (strlen(button) == 1) {
        circle(x + 18, y, 16, white);
        text(x + 18 - text_width(button, 24, true) / 2, y - 12, 24, true, ink, button);
    } else {
        w = 86;
        roundrect(x, y - 15, w, 30, 15, orange);
        text(x + (w - text_width(button, 23, true)) / 2, y - 12, 23, true, ink, button);
    }
    display_type(x + w + 12, y - 18, 200, 33, false, white, label);
}
static void action(int y, const char *label) {
    int w = 84 + (int)text_width(label, 29, true);
    roundrect(36, y, w, 52, 26, PAPER);
    circle(66, y + 26, 15, ink);
    text(59, y + 14, 24, true, PAPER, "A");
    display_type(94, y + 10, w - 68, 29, false, ink, label);
}
static void cap(char *to, size_t cap, const char *s) {
    size_t n = 0;
    for (; *s && n + 1 < cap; s++)
        to[n++] = (char)toupper((unsigned char)*s);
    to[n] = 0;
}
static void title(const MiniApp *a, int x, int y) {
    char title[96], tag[64];
    cap(title, sizeof title, a->name);
    cap(tag, sizeof tag, a->category[0] ? a->category : "Mini app");
    Color highlight = accent(a);
    fill(x + 4, y + 11, 43, 3, highlight);
    for (int j = 0; tag[j] && j < 23; j++)
        mono(x + 65 + j * 17, y, 23, white, (char[]){tag[j], 0});
    char *split = NULL;
    int best = INT_MAX;
    for (char *p = title; *p; p++)
        if (*p == ' ' && p != title && p[1]) {
            int diff = abs((int)(p - title) - (int)strlen(p + 1));
            if (diff < best) {
                split = p;
                best = diff;
            }
        }
    if (split)
        *split++ = 0;
    display_type(x, y + 22, 395, 97, a->italic, white, title);
    if (split)
        display_type(x, y + 84, 395, 109, a->italic, highlight, split);
    int top = y + (split ? 190 : 125);
    const char *desc = a->summary[0] ? a->summary : a->description;
    char first[256];
    snprintf(first, sizeof first, "%s", desc);
    char *tail = NULL;
    if (text_width(first, 29, false) > 422) {
        char *p = first + strlen(first);
        while (p > first && text_width(first, 29, false) > 422) {
            do {
                --p;
            } while (p > first && *p != ' ');
            if (p == first) {
                if (tail)
                    *(tail - 1) = ' ';
                tail = NULL;
                break;
            }
            if (tail)
                *(tail - 1) = ' ';
            *p = 0;
            tail = p + 1;
        }
    }
    text_fit(x, top, 422, 29, false, white, first);
    if (tail)
        text_fit(x, top + 33, 422, 29, false, white, tail);
    action(top + (tail ? 90 : 59), "Launch");
}
static void tile(MiniApp *a, int x, int y, int w, Color rim) {
    if (a->builtin) {
        roundrect(x, y, w, w, 10, a->builtin == 1 ? RGB(29, 55, 49) : PAPER);
        if (a->builtin == 1)
            chip_art(x + w / 2, y + w / 2, .26f, RGB(83, 110, 91), RGB(183, 207, 172), 0, true);
        else {
            ship_art(x + w / 2, y + 53, 2, 0, BLUE);
            ship_art(x + 20, y + 21, 1, 2, orange);
            ship_art(x + w - 20, y + 21, 1, 1, orange);
        }
        return;
    }
    load_cover(a);
    SDL_Rect r = {x, y, w, w};
    int width, height;
    if (a->anchor && a->cover.texture &&
        !SDL_QueryTexture(a->cover.texture, NULL, NULL, &width, &height) && width >= height) {
        int start = clampf(width * a->anchor / 100 - height / 2, 0, width - height);
        SDL_RenderCopy(renderer, a->cover.texture, &(SDL_Rect){start, 0, height, height}, &r);
    } else
        cover_draw(&a->cover, renderer, &r);
    for (int b = 0; b < 10; b++) {
        int t = 10 - (int)sqrtf(100 - (10 - b) * (10 - b));
        fill(x, y + b, t, 1, rim);
        fill(x + w - t, y + b, t, 1, rim);
        fill(x, y + w - 1 - b, t, 1, rim);
        fill(x + w - t, y + w - 1 - b, t, 1, rim);
    }
}
/* Keep only the visible thumbnails and the outgoing cover for the crossfade.
   Index view has no rail, but can still use a cover as its background. */
static void trim_covers(MiniApp *apps, int n, int first, int visible) {
    for (int i = 0; i < n; i++)
        if (apps[i].cover.checked && (i < first || i >= first + visible) && i != previous)
            cover_free(&apps[i].cover);
}
static void rail(MiniApp *apps, int n, int pos) {
    int first = pos - RAIL / 2;
    if (first > n - RAIL)
        first = n - RAIL;
    if (first < 0)
        first = 0;
    trim_covers(apps, n, first, RAIL);
    int x = 31;
    for (int i = first; i < n && i < first + RAIL; i++, x += 89) {
        if (i == pos)
            roundrect(x - 4, 558, 89, 89, 13, orange);
        else
            roundrect(x - 1, 561, 83, 83, 11, rule);
        tile(&apps[i], x, 562, 81, i == pos ? orange : ink);
        if (apps[i].favorite) {
            circle(x + 69, 572, 7, ink);
            circle(x + 69, 572, 4, orange);
        }
    }
    if (n < RAIL - 1) {
        line(x + 20, 578, x + 20, 626, rule);
        mono(x + 47, 591, 21, soft, "START  +");
    }
}
static void index_view(MiniApp *apps, int n, int pos) {
    trim_covers(apps, n, pos, 1);
    fill(0, 0, 470, 686, RGBA(6, 11, 23, 245));
    brand("/ Index");
    int start = (pos / RAIL) * RAIL;
    for (int i = start; i < n && i < start + RAIL; i++) {
        int y = 84 + (i - start) * 53;
        bool active = i == pos;
        if (active)
            roundrect(24, y, 426, 49, 7, orange);
        char s[8];
        snprintf(s, sizeof s, "%02d", i + 1);
        mono(36, y + 14, 21, active ? ink : soft, s);
        text_fit(86, y + 8, 328, 32, true, active ? ink : white, apps[i].name);
        if (apps[i].favorite)
            circle(430, y + 24, 5, active ? ink : orange);
    }
    roundrect(496, 471, 496, 194, 13, RGBA(5, 10, 22, 230));
    text_fit(519, 491, 450, 38, true, white, apps[pos].name);
    text_fit(519, 543, 450, 25, false, soft, apps[pos].description);
    key(36, "A", "Open");
    text(518, 604, 27, true, white, "X   Details");
}
void library_draw(MiniApp *apps, int count, int index, bool list, bool reduced, float time,
                  bool still) {
    bool changed = last != index;
    if (changed) {
        previous = last;
        last = index;
        switched = time;
    }
    warm(apps, index, count, previous < 0 || still);
    float t = (reduced || still || previous < 0) ? 1 : clampf((time - switched) / .19f, 0, 1);
    float ease = t * (2 - t);
    fill(0, 0, 1024, 768, ink);
    if (t < 1)
        background(&apps[previous], previous, 255, reduced ? 0 : time);
    background(&apps[index], index, (Uint8)(255 * ease), reduced ? 0 : time);
    vignette();
    if (!reduced && apps[index].builtin == 2)
        stars(time, 420, 40, 540, 440, 30, .6f);
    if (list)
        index_view(apps, count, index);
    else {
        brand(NULL);
        title(&apps[index], 38 + (int)(17 * (1 - ease)), 132);
        rail(apps, count, index);
    }
    char count_label[24];
    snprintf(count_label, sizeof count_label, "%02d / %02d", index + 1, count);
    mono(991 - strlen(count_label) * 13, 25, 29, white, count_label);
    bottom();
    key(list ? 232 : 83, "D", "Browse");
    key(list ? 502 : 449, "Y", list ? "Focus" : "View");
    key(740, "START", "+ Create");
}

const char *const kit_ids[] = {"pulse", "orbit", "canvas", "timer", "counter"};
const char *const kit_names[] = {"Pulse", "Orbit", "Afterglow", "Focus", "Counter"};
static const char *const kit_desc[] = {
    "A pocket sequencer. Place kicks, snares and hats on a sixteen-step grid.",
    "Thread a tiny ship through moving gates. Chase your best run.",
    "Paint a moving ribbon of light. Change its shape and color as you draw.",
    "Set a focus interval. Pause, reset and pick up where you left off.",
    "Keep count with one button. Your tally stays on the Brick."};
static void page(const char *section, const char *heading) {
    fill(0, 0, 1024, 768, ink);
    brand(section);
    line(36, 78, 988, 78, rule);
    display_type(36, 103, 948, 68, false, white, heading);
    bottom();
}
static void row(int y, const char *name, const char *value, bool active) {
    if (active)
        roundrect(36, y, 952, 64, 10, PAPER);
    else
        line(42, y + 64, 981, y + 64, rule);
    if (active)
        fill(55, y + 19, 5, 26, orange);
    text(78, y + 14, 34, true, active ? ink : white, name);
    mono(693, y + 20, 23, active ? ink : soft, value);
}
void library_settings(int index, bool audio, bool reduced, const char *difficulty, int battery,
                      bool capture) {
    page("/ Settings", "Preferences");
    if (battery >= 0)
        textf(855, 25, 28, true, white, "%d%%", battery);
    row(215, "Sound", audio ? "On" : "Off", index == 0);
    row(295, "Motion", reduced ? "Reduced" : "Full", index == 1);
    row(375, "Starfall difficulty", difficulty, index == 2);
    row(455, "Quick guide", "Open", index == 3);
    row(535, "Development capture", capture ? "On this session" : "Off", index == 4);
    mono(38, 637, 22, soft, "PocketLAB 2.0   /   Brick Pro");
    key(40, "D", "Select");
    key(355, "A", "Change");
    key(748, "B", "Back");
}
void library_guide(void) {
    page("/ Guide", "Make it yours.");
    const char *names[] = {"Browse", "Create", "Revise", "Connect a board"};
    const char *help[] = {"D-pad selects. A opens. X shows controls and favorites. Y changes view. "
                          "Select opens settings.",
                          "Use the bottom USB-C port. Keep USB Storage closed. Run ./pocketlab "
                          "studio --usb on your computer, then press Start.",
                          "Ask your coding agent to change the same project. Saved data stays with "
                          "the app ID. Try it unplugged.",
                          "Use the rear HOST port for accessories. The detector asks before a chip "
                          "check can restart a board."};
    for (int i = 0; i < 4; i++) {
        int y = 207 + i * 112;
        text(39, y, 28, true, orange, names[i]);
        wrapped(253, y, 716, 26, white, help[i]);
        line(40, y + 87, 986, y + 87, rule);
    }
    key(40, "B", "Back");
}
void library_details(MiniApp *a) {
    page("/ Details", "");
    text_fit(36, 107, 940, 60, true, white, a->name);
    SDL_RenderSetClipRect(renderer, &(SDL_Rect){40, 183, 920, 110});
    wrapped(40, 190, 914, 24, white, a->description);
    SDL_RenderSetClipRect(renderer, NULL);
    mono(40, 307, 22, soft, "CONTROLS");
    wrapped(40, 344, 920, 25, white,
            a->controls[0] ? a->controls
                           : "Use the controls shown in the app. Menu returns to PocketLAB.");
    mono(40, 458, 22, soft, "REQUIREMENTS");
    text_fit(40, 492, 936, 28, true, white, a->needs[0] ? a->needs : "See the app guide");
    textf(40, 568, 23, true, soft, "%s   /   %s", a->id, a->version[0] ? a->version : "Local");
    if (!a->builtin)
        textf(40, 608, 24, false, white, "%d retained build%s", a->revision_count,
              a->revision_count == 1 ? "" : "s");
    key(40, "A", "Open");
    key(263, "X", a->favorite ? "Unpin" : "Pin first");
    key(566, "Y", "Settings");
    key(856, "B", "Back");
}
void library_create(const Studio *studio, int kit, float time) {
    page("/ Create", studio->online ? "Pick a starting point." : "Connect your computer.");
    if (studio->online) {
        const char *genres[] = {"Sequencer", "Arcade", "Light painting", "Timer", "Utility"};
        mono(755, 31, 22, MINT, "STUDIO CONNECTED");
        for (int k = 0; k < KIT_COUNT; k++) {
            int y = 201 + k * 88;
            if (k == kit)
                roundrect(36, y, 375, 80, 12, PAPER);
            else
                line(46, y + 80, 400, y + 80, rule);
            mono(57, y + 25, 24, k == kit ? ink : soft, (char[]){'0', '1' + k, 0});
            text(110, y + 18, 37, true, k == kit ? ink : white, kit_names[k]);
            if (k == kit)
                circle(378, y + 40, 7, orange);
        }
        preview(kit, time, 715, 345);
        mono(467, 512, 24, MINT, genres[kit]);
        wrapped(467, 551, 512, 28, white, kit_desc[kit]);
        key(40, "D", "Choose");
        key(383, "A", "Build & open");
        key(850, "B", "Back");
    } else {
        text(40, 211, 32, true, white, "01    Plug a data cable into the bottom USB-C port.");
        text(119, 261, 27, false, soft, "Leave the card inside. Keep USB Storage closed.");
        text(40, 345, 32, true, white, "02    Open the PocketLAB SDK on your computer.");
        roundrect(116, 406, 766, 74, 12, RGB(28, 41, 58));
        mono(142, 426, 32, MINT, "./pocketlab studio --usb");
        text(40, 539, 32, true, white, "03    Choose a starter here or ask your coding agent.");
        text(119, 588, 27, false, soft, "Your new app will open on the Brick.");
        key(40, "B", "Back");
        key(735, "Y", "Guide");
    }
}
void library_progress(const char *stage, const char *project) {
    const char *label = !strcmp(stage, "building")    ? "Building on your computer"
                        : !strcmp(stage, "sending")   ? "Sending files"
                        : !strcmp(stage, "verifying") ? "Checking files"
                        : !strcmp(stage, "opening")   ? "Opening app"
                        : !strcmp(stage, "failed")    ? "Build interrupted"
                                                      : "Starting up";
    page("/ Create", label);
    text_fit(40, 292, 920, 46, true, white, project);
    const char *names[] = {"building", "sending", "verifying", "opening"};
    int step = -1;
    for (int i = 0; i < 4; i++)
        if (!strcmp(names[i], stage))
            step = i;
    for (int i = 0; i < 4; i++)
        fill(40 + 237 * i, 397, 224, 8, i <= step ? orange : rule);
    wrapped(40, 458, 905, 29, soft,
            !strcmp(stage, "failed")
                ? "Read the message on your computer. Your project is still there."
                : "Leave the USB cable connected while the app arrives.");
}
void library_launch(MiniApp *a) {
    page("/ Library", "Opening");
    text_fit(40, 299, 928, 62, true, white, a->name);
    fill(40, 402, 100, 6, accent(a));
}
void library_dialog(bool quit) {
    page(quit ? "/ Exit" : "/ ESP32 detector", quit ? "Return to the Brick?" : "Verify this chip?");
    wrapped(40, 247, 915, 37, white,
            quit ? "Your apps and saved scores will be here when you return."
                 : "Verification restarts the selected board and asks its ROM for a chip identity. "
                   "It never writes firmware.");
    if (!quit)
        wrapped(40, 434, 907, 28, soft,
                "A USB bridge alone cannot identify an ESP32. If automatic reset is unavailable, "
                "hold BOOT and tap RESET before retrying.");
    key(40, "A", quit ? "Exit" : "Verify + restart");
    key(683, "B", "Cancel");
}
