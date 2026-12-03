#ifndef PSO_SETTINGS_H
#define PSO_SETTINGS_H

/* Settings is a compositional use-case module.  It deliberately only wraps
 * existing controls, so it inherits the current PSO theme and input model. */
#include "psomenu.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    PSO_SETTING_TOGGLE,
    PSO_SETTING_NUMBER,
    PSO_SETTING_CHOICE,
    PSO_SETTING_ACTION
} PsoSettingKind;

typedef struct {
    PsoSettingKind kind;
    const char *label;
    const char *help; /* Optional host-rendered contextual help. */
    union {
        bool *toggle;
        struct { int *value, minimum, maximum, step; } number;
        struct { const char *const *items; int count; int *selected; } choice;
    } value;
} PsoSetting;

/* State is caller-owned, like PsoList.  activated is the index of the last
 * action row, or -1 when no action has been selected in the current frame. */
typedef struct { PsoScrollView scroll; int activated; bool initialized; } PsoSettingsView;

void pso_settings_view_init(PsoSettingsView *view);
/* Draw a focus-aware, scrollable preference list.  Returns true when a bound
 * value changes or an action row is activated.  Read `activated` after drawing
 * to dispatch an action; it is reset to -1 at the start of each call. */
bool pso_settings_view(Pso *p, SDL_Rect viewport, PsoSettingsView *view,
                       const PsoSetting *settings, int count);

#ifdef __cplusplus
}
#endif
#endif
