// Each bit is a step. The three lanes are kick, snare and closed hat.
static unsigned notes[] = {0x1111, 0x1010, 0x4444};
static int x, y, bpm = 110, step;
static bool playing;
static float phase;
static void start(FILE *f) {
    unsigned a, b, c;
    int n;
    if (f && fscanf(f, "%x%x%x%d", &a, &b, &c, &n) == 4 && n >= 60 && n <= 180) {
        notes[0] = a;
        notes[1] = b;
        notes[2] = c;
        bpm = n;
    }
    SDL_AudioSpec spec = {.freq = 44100, .format = AUDIO_S16SYS, .channels = 1, .samples = 512};
    if (!SDL_InitSubSystem(SDL_INIT_AUDIO))
        audio = SDL_OpenAudioDevice(NULL, 0, &spec, NULL, 0);
}
static void save(FILE *f) {
    fprintf(f, "%x %x %x %d\n", notes[0], notes[1], notes[2], bpm);
}
static void sound_step(void) {
    if (!audio)
        return;
    Sint16 pcm[11200];
    int n = 44100 * 15 / bpm;
    for (int i = 0; i < n; i++) {
        float t = i / 44100.f, v = 0, noise = rand() * (2.f / (float)RAND_MAX) - 1;
        if (notes[0] & (1u << step))
            v += .54f * sinf(320 * t + 12 * (1 - expf(-55 * t))) * expf(-23 * t);
        if (notes[1] & (1u << step))
            v += .29f * noise * expf(-32 * t);
        if (notes[2] & (1u << step))
            v += .15f * noise * expf(-96 * t);
        pcm[i] = (Sint16)(32000 * v);
    }
    SDL_QueueAudio(audio, pcm, n * sizeof *pcm);
}
static void update_pattern(float dt) {
    x = (16 + x + hit[RIGHT] - hit[LEFT]) % 16;
    y = (3 + y + hit[DOWN] - hit[UP]) % 3;
    if (hit[A])
        notes[y] ^= 1u << x;
    if (hit[Y])
        bpm = bpm >= 180 ? 60 : bpm + 5;
    if (hit[X] || hit[START]) {
        playing = !playing;
        if (audio) {
            if (playing && !SDL_GetQueuedAudioSize(audio))
                sound_step();
            SDL_PauseAudioDevice(audio, !playing);
        }
    }
    if (playing)
        phase += dt;
    if (playing && (audio ? SDL_GetQueuedAudioSize(audio) < 2500 : phase > 15.f / bpm)) {
        step = (step + 1) % 16;
        phase = 0;
        sound_step();
    }
}
static void frame(float dt) {
    update_pattern(dt);
    banner(audio ? (playing ? "PLAYING" : "PATTERN   01") : "AUDIO OFF",
           "D-pad   Move       A   Toggle       X   Play / pause       Y   Tempo");
    textf(42, 145, 60, true, PAPER, "%03d BPM", bpm);
    const char *names[] = {"KICK", "SNARE", "HAT"};
    Color colors[] = {coral, MINT, RGB(166, 144, 253)};
    for (int i = 0; i < 16; i++) {
        int u = 164 + 51 * i;
        if (playing && i == step)
            fill(u, 239, 42, 5, PAPER);
        for (int j = 0; j < 3; j++) {
            int v = 262 + j * 110;
            if (!i)
                mono(42, v + 30, 26, colors[j], names[j]);
            if (x == i && y == j)
                roundrect(u - 4, v - 4, 50, 96, 11, PAPER);
            roundrect(u, v, 42, 88, 8,
                      (notes[j] & (1u << i)) ? colors[j]
                                             : (i % 4 == 0 ? RGB(49, 55, 83) : RGB(29, 34, 55)));
        }
        textf(u + 8, 592, 24, true, i == step ? PAPER : grey, "%02d", i + 1);
    }
}
