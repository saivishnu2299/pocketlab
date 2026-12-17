/* Personal PocketLAB project. Edit the functions below, then run or watch over USB. */
#include "app.h"
#include "ui.h"
#include <errno.h>
#include <math.h>
#include <signal.h>
#include <string.h>
#define APP_TITLE "My app"
static const Color bg = {9, 13, 25, 255}, grey = {147, 160, 189, 255}, coral = {255, 91, 56, 255};
static volatile sig_atomic_t done;
static void stop(int sig) {
    (void)sig;
    done = 1;
}
enum { LEFT, RIGHT, UP, DOWN, A, X, Y, START, KEYS };
static bool hit[KEYS], held[KEYS];
static SDL_AudioDeviceID audio;
static void key(int k, bool down) {
    if (k < 0)
        return;
    if (down && !held[k])
        hit[k] = true;
    held[k] = down;
}
static void banner(const char *label, const char *controls) {
    text_fit(42, 31, 641, 50, true, PAPER, APP_TITLE);
    mono(703, 50, 25, grey, label);
    line(42, 103, 982, 103, RGB(47, 55, 76));
    line(42, 664, 982, 664, RGB(47, 55, 76));
    text_fit(42, 696, 780, 30, true, PAPER, controls);
    text(863, 696, 30, true, grey, "B   Exit");
}

/* PROJECT */

static void checkpoint(const char *path) {
    char temp[4100];
    snprintf(temp, sizeof temp, "%s.tmp", path);
    FILE *f = fopen(temp, "w");
    if (!f)
        return;
    save(f);
    int failed = ferror(f) || fflush(f) || fsync(fileno(f));
    if (fclose(f) || failed || rename(temp, path))
        unlink(temp);
}
static void inputs(SDL_Joystick **pad) {
    memset(hit, 0, sizeof hit);
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        if (e.type == SDL_QUIT)
            done = 1;
        if (e.type == SDL_JOYDEVICEADDED && !*pad)
            *pad = SDL_JoystickOpen(e.jdevice.which);
        if (e.type == SDL_JOYDEVICEREMOVED && *pad &&
            SDL_JoystickInstanceID(*pad) == e.jdevice.which) {
            SDL_JoystickClose(*pad);
            *pad = NULL;
            memset(held, 0, sizeof held);
        }
        if (e.type == SDL_JOYHATMOTION) {
            int h = e.jhat.value;
            key(LEFT, h & SDL_HAT_LEFT);
            key(RIGHT, h & SDL_HAT_RIGHT);
            key(UP, h & SDL_HAT_UP);
            key(DOWN, h & SDL_HAT_DOWN);
        }
        if (e.type == SDL_JOYAXISMOTION && e.jaxis.axis < 2) {
            key(e.jaxis.axis ? UP : LEFT, e.jaxis.value < -16000);
            key(e.jaxis.axis ? DOWN : RIGHT, e.jaxis.value > 16000);
        }
        if (e.type == SDL_JOYBUTTONDOWN || e.type == SDL_JOYBUTTONUP) {
            int b = e.jbutton.button;
            bool down = e.type == SDL_JOYBUTTONDOWN;
            if (down && (b == 0 || b == 8 || b == 15))
                done = 1;
            key(b == 1 ? A : b == 2 ? Y : b == 3 ? X : b == 7 ? START : -1, down);
        }
        if (e.type == SDL_KEYDOWN || e.type == SDL_KEYUP) {
            int k = e.key.keysym.sym;
            if (k == SDLK_ESCAPE || k == SDLK_TAB)
                done = 1;
            key(k == SDLK_LEFT                        ? LEFT
                : k == SDLK_RIGHT                     ? RIGHT
                : k == SDLK_UP                        ? UP
                : k == SDLK_DOWN                      ? DOWN
                : k == SDLK_RETURN || k == SDLK_SPACE ? A
                : k == SDLK_x                         ? X
                : k == SDLK_y                         ? Y
                : k == SDLK_p                         ? START
                                                      : -1,
                e.type == SDL_KEYDOWN);
        }
    }
}
int main(void) {
    signal(SIGTERM, stop);
    signal(SIGINT, stop);
    const char *root = getenv("POCKETLAB_ROOT"), *data = getenv("POCKETLAB_APP_DATA");
    if (!root || !data)
        return 1;
    char assets[4096], path[4096];
    snprintf(assets, sizeof assets, "%s/assets", root);
    snprintf(path, sizeof path, "%s/count.txt", data);
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_JOYSTICK | SDL_INIT_TIMER))
        return 1;
    Uint32 flags = SDL_WINDOW_SHOWN;
#ifdef __linux__
    flags |= SDL_WINDOW_FULLSCREEN_DESKTOP;
#endif
    SDL_Window *w = SDL_CreateWindow(APP_TITLE, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                     1024, 768, flags);
    if (!w)
        return 1;
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1");
    renderer = SDL_CreateRenderer(w, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!renderer)
        renderer = SDL_CreateRenderer(w, -1, SDL_RENDERER_SOFTWARE);
    if (!renderer || !ui_init(assets))
        return 1;
    SDL_RenderSetLogicalSize(renderer, 1024, 768);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_ShowCursor(SDL_DISABLE);
    SDL_Joystick *pad = NULL;
    FILE *f = fopen(path, "r");
    if (!f && errno != ENOENT) {
        perror("Cannot open saved state");
        return 1;
    }
    start(f);
    if (f) {
        int failed = ferror(f);
        if (fclose(f) || failed) {
            fprintf(stderr, "Cannot read saved state. Leaving it unchanged.\n");
            return 1;
        }
    }
    Uint32 previous = SDL_GetTicks(), last_save = previous;
    bool ready = false;
    while (!done) {
        Uint32 tick = SDL_GetTicks();
        float dt = (tick - previous) * .001f;
        previous = tick;
        inputs(&pad);
        fill(0, 0, 1024, 768, bg);
        frame(dt);
        const char *preview = getenv("POCKETLAB_PREVIEW");
        if (preview && !ready) {
            SDL_Surface *framebuffer =
                SDL_CreateRGBSurfaceWithFormat(0, 1024, 768, 32, SDL_PIXELFORMAT_RGBA32);
            if (!framebuffer ||
                SDL_RenderReadPixels(renderer, NULL, framebuffer->format->format,
                                     framebuffer->pixels, framebuffer->pitch) ||
                SDL_SaveBMP(framebuffer, preview))
                return 1;
            SDL_FreeSurface(framebuffer);
            done = 1;
        }
        SDL_RenderPresent(renderer);
        if (!ready) {
            pocketlab_ready();
            ready = true;
        }
        unsigned keys = 0;
        for (int i = 0; i < KEYS; i++)
            if (held[i])
                keys |= 1u << i;
        pocketlab_frame(SDL_GetTicks(), keys);
        if (tick - last_save > 5000) {
            checkpoint(path);
            last_save = tick;
        }
        Uint32 cost = SDL_GetTicks() - tick;
        if (cost < 15)
            SDL_Delay(15 - cost);
    }
    checkpoint(path);
    pocketlab_trace_save();
    if (audio)
        SDL_CloseAudioDevice(audio);
    if (pad)
        SDL_JoystickClose(pad);
    ui_destroy();
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(w);
    SDL_Quit();
    return 0;
}
