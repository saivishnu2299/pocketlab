#ifndef POCKET_LIBRARY_H
#define POCKET_LIBRARY_H
#include "cover.h"
#include "ui.h"
#include <limits.h>
#define MAX_APPS 128
#define RAIL 11
typedef struct {
    char id[64], name[96], description[256], path[PATH_MAX];
    int builtin;
    bool ready_signal;
    Cover cover;
    char hero[PATH_MAX], category[32], controls[160], version[32], needs[48], accent[8];
    char summary[160], preview[16];
    int revision_count, anchor;
    bool italic, favorite;
} MiniApp;

typedef struct {
    char session[33], stage[32], project[49];
    bool online;
} Studio;
extern const char *const kit_ids[], *const kit_names[];
enum { KIT_COUNT = 5 };
void library_release(void);
void library_draw(MiniApp *apps, int count, int index, bool list, bool reduced, float time,
                  bool still);
void library_details(MiniApp *app);
void library_create(const Studio *studio, int kit, float time);
void library_settings(int index, bool audio, bool reduced, const char *difficulty, int battery,
                      bool capture);
void library_guide(void);
void library_progress(const char *stage, const char *project);
void library_dialog(bool quit);
void library_launch(MiniApp *app);
#endif
