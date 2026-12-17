/* Exercise the production event and scene handlers in a disposable library. */
#define main pocketlab_shell_main
#include "../src/main.c"
#undef main
#include <assert.h>

static void tap(SDL_Keycode keycode) {
    SDL_Event event = {.type = SDL_KEYDOWN};
    event.key.keysym.sym = keycode;
    assert(SDL_PushEvent(&event) == 1);
    event.type = SDL_KEYUP;
    assert(SDL_PushEvent(&event) == 1);
    events();
    act(.02f, &snapshot);
    now += .03f;
    render(&snapshot);
    SDL_RenderPresent(renderer);
}

int main(int argc, char **argv) {
    assert(argc == 2);
    snprintf(root, sizeof root, "%s", argv[1]);
    snprintf(data_dir, sizeof data_dir, "%s/data", root);
    snprintf(asset_dir, sizeof asset_dir, "assets");
    mkdir(data_dir, 0755);
    assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
    assert(control_init(root));
    char value[16];
    assert(json_string("{\"name\":\"ready\",\"description\":\"Demo\",\"ready\" : \"file\"}",
                       "ready", value, sizeof value));
    assert(!strcmp(value, "file"));
    assert(!json_string("{\"name\":\"ready\",\"description\":\"file\"}", "ready", value,
                        sizeof value));
    catalog();
    assert(video_init(true));
    assert(app_count == 2 && !capture);
    tap(SDLK_RIGHT);
    assert(selected == 1);
    tap(SDLK_y);
    assert(list_mode);
    tap(SDLK_x);
    assert(scene == DETAILS);
    tap(SDLK_x);
    assert(selected == 0 && apps[0].favorite && !strcmp(apps[0].id, "starfall"));
    tap(SDLK_x);
    assert(selected == 1 && !apps[1].favorite);
    tap(SDLK_ESCAPE);
    tap(SDLK_c);
    assert(scene == SETTINGS && joybutton(6) == SELECT_KEY);
    tap(SDLK_UP);
    tap(SDLK_RETURN);
    assert(capture);
    tap(SDLK_ESCAPE);
    tap(SDLK_p);
    assert(scene == CREATE && joybutton(7) == START);
    tap(SDLK_RETURN);
    char request[PATH_MAX], lease[PATH_MAX];
    snprintf(request, sizeof request, "%s/control/create", data_dir);
    snprintf(lease, sizeof lease, "%s/control/studio", data_dir);
    assert(access(request, F_OK) != 0);
    FILE *f = fopen(lease, "w");
    assert(f);
    fprintf(f, "1234567890abcdef1234567890abcdef ready studio\n");
    fclose(f);
    poll_studio();
    assert(studio.online && !busy());
    for (int i = 0; i < KIT_COUNT; i++)
        tap(SDLK_DOWN);
    tap(SDLK_DOWN);
    tap(SDLK_RETURN);
    f = fopen(request, "r");
    assert(f);
    char content[96];
    assert(fgets(content, sizeof content, f));
    fclose(f);
    assert(!strcmp(content, "1234567890abcdef1234567890abcdef orbit\n"));
    unlink(lease);
    poll_studio();
    assert(!studio.online);
    tap(SDLK_ESCAPE);
    tap(SDLK_y);
    for (int i = 0; i < 60; i++)
        tap(SDLK_LEFT);
    assert(scene == LIBRARY && !list_mode && selected == 1);
    tap(SDLK_RETURN);
    assert(scene == INTRO);
    tap(SDLK_ESCAPE);
    tap(SDLK_LEFT);
    tap(SDLK_RETURN);
    assert(scene == DETECTOR);
    tap(SDLK_y);
    assert(scene == HELP);
    tap(SDLK_ESCAPE);
    assert(scene == DETECTOR);
    tap(SDLK_ESCAPE);
    tap(SDLK_y);
    assert(scene == LIBRARY && list_mode);
    /* Without hero artwork the background uses a thumbnail. Rapid index
       browsing must retain at most the active and outgoing covers. */
    app_count = 2 + 2 * RAIL;
    for (int i = 2; i < app_count; i++) {
        snprintf(apps[i].path, sizeof apps[i].path, "%s", root);
        snprintf(apps[i].name, sizeof apps[i].name, "Fixture %d", i);
    }
    for (int i = 1; i < app_count; i++) {
        tap(SDLK_RIGHT);
        assert(selected == i);
        int retained = 0;
        for (int j = 2; j < app_count; j++)
            retained += apps[j].cover.texture != NULL;
        assert(retained <= 2);
        if (i >= 2)
            assert(apps[i].cover.texture);
    }
    control_close();
    video_destroy();
    SDL_Quit();
    puts("Library controls, favorites, Studio and rapid navigation passed.");
    return 0;
}
