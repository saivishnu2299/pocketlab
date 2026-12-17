static int count;
static float glow;
static void start(FILE *f) {
    if (f && fscanf(f, "%d", &count) != 1)
        count = 0;
}
static void save(FILE *f) {
    fprintf(f, "%d\n", count);
}
static void frame(float dt) {
    if (hit[A] && count < 999999)
        count++;
    if (hit[X] && count > 0)
        count--;
    if (hit[A] || hit[X])
        glow = 1;
    glow = fmaxf(0, glow - dt * 4);
    char value[16];
    snprintf(value, sizeof value, "%03d", count);
    for (int i = 0; i < 10; i++)
        roundrect(46 + 94 * i, 545, 85, 10, 5, i < count % 10 ? coral : RGB(48, 55, 74));
    text(46, 180, 36, true, grey, "YOUR TALLY");
    text(39, 221, 234 + 12 * glow, true, PAPER, value);
    banner("SAVED LOCALLY", "A   Add one       X   Undo one");
}
