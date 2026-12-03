#include "pso_ui.h"
#include <assert.h>

int main(void)
{
    assert(SDL_Init(SDL_INIT_VIDEO) == 0);
    SDL_Surface *surface = SDL_CreateRGBSurfaceWithFormat(0, 640, 480, 32, SDL_PIXELFORMAT_RGBA32);
    SDL_Renderer *renderer = surface ? SDL_CreateSoftwareRenderer(surface) : NULL;
    Pso *ui = renderer ? pso_create(renderer, "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf", 16) : NULL;
    assert(ui);

    bool enabled = false;
    int volume = 5, mode = 0;
    const char *const modes[] = { "Automatic", "Manual" };
    PsoSetting settings[] = {
        { PSO_SETTING_TOGGLE, "Enabled", "Switch the feature", {.toggle = &enabled} },
        { PSO_SETTING_NUMBER, "Volume", "A stepped value", {.number = {&volume, 0, 10, 2}} },
        { PSO_SETTING_CHOICE, "Mode", "Select a mode", {.choice = {modes, 2, &mode}} },
        { PSO_SETTING_ACTION, "Reset", "Dispatch this in the host", {.toggle = NULL} }
    };
    PsoSettingsView view;
    pso_settings_view_init(&view);

    pso_begin(ui, 0.0); pso_action(ui, PSO_OK);
    assert(pso_settings_view(ui, (SDL_Rect){8, 8, 360, 240}, &view, settings, 4));
    assert(enabled && view.activated == -1); pso_end(ui);

    pso_focus_set(ui, 1); pso_begin(ui, 1.0); pso_action(ui, PSO_RIGHT);
    assert(pso_settings_view(ui, (SDL_Rect){8, 8, 360, 240}, &view, settings, 4));
    assert(volume == 7 && view.activated == -1); pso_end(ui);

    pso_focus_set(ui, 3); pso_begin(ui, 2.0); pso_action(ui, PSO_OK);
    assert(pso_settings_view(ui, (SDL_Rect){8, 8, 360, 240}, &view, settings, 4));
    assert(view.activated == 3); pso_end(ui);

    pso_destroy(ui); SDL_DestroyRenderer(renderer); SDL_FreeSurface(surface); SDL_Quit();
    return 0;
}
