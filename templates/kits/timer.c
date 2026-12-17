static int minutes = 25;
// Single precision accumulates seconds of drift over a long session at 60 Hz.
static double remaining = 1500;
static bool ticking;
static void start(FILE *f) {
    int n;
    double r;
    if (f && fscanf(f, "%d%lf", &n, &r) == 2 && n > 0 && n <= 90 && r >= 0 && r <= n * 60) {
        minutes = n;
        remaining = r;
    }
}
static void save(FILE *f) {
    fprintf(f, "%d %.2f\n", minutes, remaining);
}
static void update_timer(float dt) {
    int change = hit[RIGHT] - hit[LEFT] + 5 * (hit[UP] - hit[DOWN]);
    if (!ticking && change) {
        minutes = (int)clampf(minutes + change, 1, 90);
        remaining = minutes * 60;
    }
    if (hit[X]) {
        ticking = false;
        remaining = minutes * 60;
    }
    if (hit[A]) {
        if (!remaining)
            remaining = minutes * 60;
        ticking = !ticking;
    }
    if (ticking) {
        remaining = fmax(0, remaining - dt);
        if (!remaining)
            ticking = false;
    }
}
static void frame(float dt) {
    update_timer(dt);
    for (int i = 0; i < 120; i++) {
        float angle = i * .05235988f;
        float x = sinf(angle), y = -cosf(angle);
        Color c = i < remaining * 2 / minutes ? MINT : RGB(37, 47, 61);
        line(512 + x * (i % 5 ? 215 : 201), 375 + y * (i % 5 ? 215 : 201), 512 + x * 232,
             375 + y * 232, c);
    }
    int sec = (int)ceil(remaining);
    textf(376, 308, 112, true, PAPER, "%02d:%02d", sec / 60, sec % 60);
    text(455, 434, 34, true, coral, !remaining ? "Done" : ticking ? "Focus" : "Paused");
    banner("FOCUS TIMER", "A   Start / pause       X   Reset       D-pad   Adjust while paused");
}
