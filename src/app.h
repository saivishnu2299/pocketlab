#ifndef POCKET_APP_SDK_H
#define POCKET_APP_SDK_H
/* Call after presenting the first usable frame. Tell the deploy tool this app
 * supports readiness with "ready": "file" in app.json. */
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
static inline int pocketlab_ready(void) {
    const char *path = getenv("POCKETLAB_READY_FILE"), *session = getenv("POCKETLAB_SESSION");
    if (!path || !session)
        return 0;
    char tmp[4096];
    snprintf(tmp, sizeof tmp, "%s.tmp", path);
    FILE *f = fopen(tmp, "w");
    if (!f)
        return -1;
    int ok = fprintf(f, "%s\n", session) > 0 && fflush(f) == 0;
    if (ok)
        ok = fsync(fileno(f)) == 0;
    if (fclose(f))
        ok = 0;
    return ok ? rename(tmp, path) : -1;
}

/* Optional diagnostics. Keep only the most recent 600 samples in memory.
   Explicit opt-in expires when PocketLAB exits. Never record text input. */
static struct {
    unsigned time[600], buttons[600], count;
    int enabled;
} pl_trace;
static inline void pocketlab_frame(unsigned ticks, unsigned buttons) {
    if (!pl_trace.enabled) {
        const char *active = getenv("POCKETLAB_CAPTURE");
        pl_trace.enabled = active && *active == '1' ? 1 : -1;
    }
    if (pl_trace.enabled != 1)
        return;
    unsigned i = pl_trace.count++ % 600;
    pl_trace.time[i] = ticks;
    pl_trace.buttons[i] = buttons;
}
static inline void pocketlab_trace_save(void) {
    const char *dir = getenv("POCKETLAB_APP_DATA");
    if (!pl_trace.count || !dir)
        return;
    char path[4096];
    snprintf(path, sizeof path, "%s/frames.csv", dir);
    FILE *f = fopen(path, "w");
    if (!f)
        return;
    fprintf(f, "time_ms,buttons\n");
    unsigned first = pl_trace.count > 600 ? pl_trace.count - 600 : 0;
    for (unsigned i = first; i < pl_trace.count; i++)
        fprintf(f, "%u,%u\n", pl_trace.time[i % 600], pl_trace.buttons[i % 600]);
    fclose(f);
}
#endif
