/* Settings use-case: reusable preference rows with focus-aware scrolling. */
#include "internal.h"
#include "pso_settings.h"
#include <string.h>

void pso_settings_view_init(PsoSettingsView *view)
{
    if (!view) return;
    memset(view, 0, sizeof *view);
    pso_scroll_view_init(&view->scroll);
    view->activated = -1;
    view->initialized = true;
}

bool pso_settings_view(Pso *p, SDL_Rect viewport, PsoSettingsView *view,
                       const PsoSetting *settings, int count)
{
    if (!p || !view || !settings || count < 1 || viewport.w < 120 || viewport.h < 32)
        return false;
    if (!view->initialized) pso_settings_view_init(view);
    view->activated = -1;
    int row_height = pso_ui_font_height(p) + 18;
    if (row_height < 44) row_height = 44;
    if (count > INT32_MAX / row_height) return false;
    SDL_Rect content;
    if (!pso_scroll_view_begin(p, &view->scroll, viewport, count * row_height, &content))
        return false;
    bool changed = false;
    for (int i = 0; i < count; ++i) {
        const PsoSetting *setting = &settings[i];
        SDL_Rect row = { content.x, content.y + i * row_height, content.w, row_height - 4 };
        switch (setting->kind) {
        case PSO_SETTING_TOGGLE:
            if (setting->value.toggle) changed |= pso_toggle(p, row, setting->label, setting->value.toggle);
            break;
        case PSO_SETTING_NUMBER:
            if (setting->value.number.value && setting->value.number.step > 0)
                changed |= pso_stepper(p, row, setting->label, setting->value.number.value,
                                       setting->value.number.minimum, setting->value.number.maximum,
                                       setting->value.number.step);
            break;
        case PSO_SETTING_CHOICE:
            if (setting->value.choice.items && setting->value.choice.selected && setting->value.choice.count > 0)
                changed |= pso_choice(p, row, setting->label, setting->value.choice.items,
                                      setting->value.choice.count, setting->value.choice.selected);
            break;
        case PSO_SETTING_ACTION:
            if (pso_button(p, row, setting->label)) { view->activated = i; changed = true; }
            break;
        }
    }
    pso_scroll_view_end(p, &view->scroll);
    return changed;
}
