static float height = 370, velocity, gate = 940, t;
static int score, best;
static bool playing, lost;
static void start(FILE *f) {
    if (f && fscanf(f, "%d", &best) != 1)
        best = 0;
}
static void save(FILE *f) {
    fprintf(f, "%d\n", best);
}
static void frame(float dt) {
    dt = fminf(.045f, dt);
    t += dt;
    if (hit[A]) {
        if (!playing) {
            height = 370;
            score = 0;
            gate = 940;
            lost = false;
            playing = true;
        }
        velocity = -315;
    }
    int gap = 380 + 108 * sinf(t * .9f + score * 1.7f);
    if (playing) {
        velocity += 800 * dt;
        height += velocity * dt;
        gate -= dt * fminf(560, 275 + score * 18);
        if (height < 143 || height > 624 ||
            (gate < 240 && gate > 132 && fabsf(height - gap) > 83)) {
            lost = true;
            playing = false;
        } else if (gate < 0) {
            gate = 970;
            score++;
            if (score > best)
                best = score;
        }
    }
    stars(t, 0, 111, 1024, 538, 128, .8f);
    roundrect(gate, 117, 48, gap - 217, 14, coral);
    roundrect(gate, gap + 100, 48, 550 - gap, 14, coral);
    circle(210, height, 35, RGBA(105, 215, 251, 36));
    triangle(181, height - 16, 239, height, 181, height + 16, MINT);
    triangle(180, height - 9, 152 + 6 * sinf(62 * t), height, 180, height + 9, coral);
    textf(42, 135, 56, true, PAPER, "%02d  /  Best %02d", score, best);
    if (!playing)
        display_type(352, 327, 536, 74, true, PAPER, lost ? "Fly again?" : "Into orbit");
    banner(playing ? "IN FLIGHT"
           : lost  ? "LANDED"
                   : "READY",
           "A   Tap to thrust through the gates");
}
