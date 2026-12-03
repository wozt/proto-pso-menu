/* Reusable settings page: all values remain owned by the host application. */
#include "pso_settings.h"
#include <stdlib.h>

int main(void)
{
    if (SDL_Init(SDL_INIT_VIDEO) != 0) return 1;
    SDL_Surface *surface = SDL_CreateRGBSurfaceWithFormat(0, 640, 420, 32, SDL_PIXELFORMAT_RGBA32);
    SDL_Renderer *renderer = surface ? SDL_CreateSoftwareRenderer(surface) : NULL;
    Pso *ui = renderer ? pso_create(renderer, getenv("PSO_FONT"), 18) : NULL;
    if (!ui) return 1;

    bool captions = true;
    int ui_scale = 100, language = 0;
    const char *const languages[] = { "English", "French", "Japanese" };
    PsoSetting settings[] = {
        { PSO_SETTING_TOGGLE, "Captions", "Host-owned boolean", {.toggle = &captions} },
        { PSO_SETTING_NUMBER, "UI scale", "Host-owned stepped value", {.number = {&ui_scale, 50, 200, 10}} },
        { PSO_SETTING_CHOICE, "Language", "Host-owned selection", {.choice = {languages, 3, &language}} },
        { PSO_SETTING_ACTION, "Restore defaults", "Host dispatches this action", {.toggle = NULL} }
    };
    PsoSettingsView view;
    pso_settings_view_init(&view);

    pso_begin(ui, 0.0);
    pso_panel(ui, (SDL_Rect){20, 20, 600, 380}, "APPLICATION SETTINGS");
    pso_settings_view(ui, (SDL_Rect){44, 96, 552, 260}, &view, settings, 4);
    pso_text(ui, 44, 366, view.activated == 3 ? "Defaults requested" : "Use arrows, OK, pointer or wheel");
    pso_end(ui);

    pso_destroy(ui);
    SDL_DestroyRenderer(renderer);
    SDL_FreeSurface(surface);
    SDL_Quit();
    return 0;
}
