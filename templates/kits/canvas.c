static int palette, shape;
static float t, dx, dy;
static bool freeze;
static void start(FILE *f) {
    int a, b;
    if (f && fscanf(f, "%d%d", &a, &b) == 2 && a >= 0 && a < 4 && b >= 0 && b < 5) {
        palette = a;
        shape = b;
    }
}
static void save(FILE *f) {
    fprintf(f, "%d %d\n", palette, shape);
}
static void frame(float dt) {
    if (hit[A])
        palette = (palette + 1) % 4;
    if (hit[X])
        shape = (shape + 1) % 5;
    if (hit[Y])
        freeze = !freeze;
    if (!freeze)
        t += fminf(.05f, dt);
    dx += dt * (held[RIGHT] - held[LEFT]);
    dy += dt * (held[DOWN] - held[UP]);
    Color colors[] = {MINT, coral, RGB(170, 129, 253), RGB(255, 220, 95)};
    SDL_Rect box = {0, 109, 1024, 545};
    SDL_RenderSetClipRect(renderer, &box);
    for (int j = 0; j < 18; j++) {
        float x = 0, y = 0;
        Color c = colors[(palette + j / 9) % 4];
        c.a = (j % 9 == 4) ? 255 : 105;
        for (int i = 0; i <= 400; i++) {
            float u = i * .015708f, r = 1 + .22f * sinf((3 + shape) * u + t + j * .044f + dy * 4);
            float nx = 512 + 340 * r * sinf(u + dx + t * .31f + j * .012f);
            float ny = 377 + 196 * r * cosf(u + dy + sinf(t * .57f) * .6f + j * .024f);
            if (i)
                line(x, y, nx, ny, c);
            x = nx;
            y = ny;
        }
    }
    SDL_RenderSetClipRect(renderer, NULL);
    banner(freeze ? "HOLD" : "LIVE",
           "D-pad   Bend       A   Palette       X   Shape       Y   Freeze");
}
