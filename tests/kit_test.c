/* Test the generated app code without a clock, display, joystick or audio device. */
#include <assert.h>
#include <unistd.h>
#define main starter_main
#ifdef TEST_COUNTER
static int fail_sync(int fd) {
    assert(fd >= 0);
    return -1;
}
#define fsync fail_sync
#endif
#include "app.c"
#undef main

int main(void) {
#ifdef TEST_TIMER
    minutes = 90;
    remaining = minutes * 60;
    ticking = true;
    for (int i = 0; i < 108000; i++) {
        update_timer(.016f);
        update_timer(.017f);
        update_timer(.017f);
        if (i == 107998)
            assert(ticking && fabs(remaining - .05) < .001);
    }
    assert(remaining < .001);
    update_timer(.016f);
    assert(!ticking);
#elif defined(TEST_PULSE)
    playing = true;
    update_pattern(.15f);
    update_pattern(.04f);
    assert(step == 1);
    float before = phase;
    hit[X] = true;
    update_pattern(0);
    hit[X] = false;
    update_pattern(2);
    assert(!playing && step == 1 && phase == before);
    hit[X] = true;
    update_pattern(0);
    assert(playing && step == 1 && phase == before);
#elif defined(TEST_COUNTER)
    FILE *file = fopen("count.txt", "w");
    assert(file && fprintf(file, "37\n") > 0 && !fclose(file));
    count = 42;
    checkpoint("count.txt");
    file = fopen("count.txt", "r");
    assert(file);
    start(file);
    fclose(file);
    assert(count == 37 && access("count.txt.tmp", F_OK) != 0);
#endif
    return 0;
}
