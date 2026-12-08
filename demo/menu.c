/* 0935: bounded text and explicit pointer focus */
#include "menu.h"
#include "../presets/sweetspot_ui.h"
#include <stdio.h>
#include <string.h>

/* The only owner of page IDs and layout is the demo, not libpsomenu. */
typedef enum {
    MAIN, DISPLAY, APPEARANCE, MATERIAL, COLORS, FRAME,
    CRT, CRT_ADVANCED, CRT_BEAM, CRT_GEOMETRY, CRT_COLOR, ANALOG,
    GALLERY, LAYOUTS, TEXT_INPUT, EXTENDED, BASIC, LISTS, INDICATORS, DIALOG, QUIT,
    FX_ROOT, FX_LIGHT, FX_BLOOM, FX_HISTORY, FX_SIGNAL, FX_NOISE, FX_GLOW, FX_SYNC, FX_JITTER, FX_COLOR, FX_GLASS, FX_MASK, FX_INSTABILITY, FX_ROLL, FX_POWER, FX_PRESETS, EXTRA_INPUT, EXTRA_DATA, EXTRA_COLOR, EXTRA_GRAPHS, EXTRA_DIALOGS, EXTRA_FILES, EXTRA_ROOT, INPUT_BINDINGS, CYBER_SETTINGS, CYBER_TIMING, EXTRA_IMAGES, EXTRA_FILTERS, EXTRA_TERMINAL, PAGE_COUNT
} Page;

typedef struct { const char *title, *crumb, *help; int rows; } PageInfo;
static const char *const filter_items[]={"1920 x 1080 Full HD","1280 x 720 HD","854 x 480 SD","2560 x 1440 QHD","3840 x 2160 UHD","Color bars","White field","Black field","RGB full range","Network diagnostics","Audio output","Video output","Input devices","System information"};
#define FILTER_ITEMS ((int)(sizeof filter_items/sizeof filter_items[0]))

static const PageInfo pages[PAGE_COUNT] = {
    [EXTRA_FILTERS] = {"SEARCHABLE LISTS", "Filters", "Enter edits; Up/Down changes focus; Left/Right selects results.", 2},
    [EXTRA_TERMINAL] = {"INTERACTIVE TERMINAL", "Terminal", "Start opens the terminal popup. F4 closes it; Escape is sent to the shell.", 2},
    [CYBER_SETTINGS] = {"CYBER BACKGROUND", "Cyber background", "Choose a glyph source; local PSO art is never bundled.", 14},
    [CYBER_TIMING] = {"GLYPH TIMING", "Timing", "Fade out and fade in share the remaining cycle equally.", 6},
    [INPUT_BINDINGS] = {"REMOTE BINDINGS", "Bindings", "Select action and capture a keyboard or controller button.", 5},
    [MAIN]         = {"MAIN MENU", "Main", "Arrows / D-pad   Enter / A   Esc: back", 7},
    [DISPLAY]      = {"DISPLAY", "Display", "Grid is an independent overlay. F1 hides the UI.", 9},
    [APPEARANCE]   = {"APPEARANCE", "Appearance", "PSO material is independent of the CRT.", 7},
    [MATERIAL]     = {"PANEL MATERIAL", "Material", "Line gap always grows with line thickness.", 5},
    [COLORS]       = {"UI THEME", "Theme", "Edit every live UI color; CRT and shaders stay untouched.", 8},
    [FRAME]        = {"FRAME GEOMETRY", "Frame", "Frame material preview; Reset restores the validated appearance.", 10},
    [CRT]          = {"CRT EFFECTS", "CRT", "Original is unchanged. F3 toggles Tunable.", 7},
    [CRT_ADVANCED] = {"CRT ADVANCED", "Advanced", "These controls apply only in Tunable mode.", 6},
    [CRT_BEAM]     = {"BEAM & BLUR", "Beam", "Cross 100%: Dogway warped beam; 0%: flat.", 6},
    [CRT_GEOMETRY] = {"CRT GEOMETRY", "Geometry", "Tunable mode only. Zero warp is flat.", 5},
    [CRT_COLOR]    = {"CRT COLOR", "Color", "D93 0% removes the fixed phosphor matrix.", 4},
    [ANALOG]       = {"ANALOG EFFECTS", "Analog", "Jitter is rare. Flicker is Tunable only.", 3},
    [GALLERY]      = {"WIDGET GALLERY", "Gallery", "Test reusable widgets independently.", 8},
    [LAYOUTS]      = {"LAYOUT & SCROLL", "Layout", "Wheel over content; drag the scrollbar thumb.", 0},
    [TEXT_INPUT]   = {"TEXT INPUT", "Text input", "Enter edits; use the on-screen keyboard with a remote.", 4},
    [EXTENDED]     = {"EXTENDED CONTROLS", "Extended", "Selection, display and host-owned image widgets.", 0},
    [BASIC]        = {"BASIC CONTROLS", "Basic", "Left/right adjust. Enter activates.", 5},
    [LISTS]        = {"LISTS & TABS", "Lists", "Left/right selects; up/down changes focus.", 7},
    [INDICATORS]   = {"INDICATORS", "Indicators", "Change a value to preview the gauges.", 3},
    [DIALOG]       = {"DIALOG", "Dialog", "A modal owns the focus until dismissed.", 0},
    [QUIT]         = {"QUIT", "Quit", "Cancel returns to the previous menu.", 0},
    [FX_ROOT] = {"RETRO FX", "Retro FX", "Optional passes; zero intensity preserves Sweet Spot.", 7},
    [FX_LIGHT] = {"LIGHT & PHOSPHOR", "Light", "Light diffusion and phosphor history.", 3},
    [FX_BLOOM] = {"BLOOM & HALATION", "Bloom", "Threshold isolates highlights. Zero disables the pass.", 5},
    [FX_HISTORY] = {"PHOSPHOR HISTORY", "History", "Temporal decay in a separate reduced-size texture.", 5},
    [FX_SIGNAL] = {"ANALOG SIGNAL", "Signal", "Signal noise, scan bands and jitter.", 5},
    [FX_NOISE] = {"STATIC NOISE", "Noise", "Animated monochrome grain.", 4},
    [FX_GLOW] = {"GLOWING LINE", "Glow line", "Slow luminous sweep.", 4},
    [FX_SYNC] = {"HORIZONTAL SYNC", "Sync", "Occasional horizontal band displacement.", 4},
    [FX_JITTER] = {"SIGNAL JITTER", "Jitter", "Additional signal displacement, not panel jitter.", 7},
    [FX_COLOR] = {"COLOR & OPTICS", "Optics", "RGB offsets and chroma bleeding.", 5},
    [FX_GLASS] = {"GLASS & RASTER", "Glass", "Optional screen optics and extra mask.", 5},
    [FX_MASK] = {"PHOSPHOR MASK", "Mask", "0 mono / 1 RGB / 2 slot / 3 lines.", 4},
    [FX_INSTABILITY] = {"SIGNAL INSTABILITY", "Instability", "Keep distortions low for a readable UI.", 7},
    [FX_ROLL] = {"VERTICAL ROLL", "Roll", "Vertical signal displacement.", 3},
    [FX_POWER] = {"POWER ANIMATION", "Power", "Preview a short off / on cycle.", 2},
    [FX_PRESETS] = {"PROFILES", "Profiles", "Save or load all display, appearance and CRT settings.", 6},
    [EXTRA_ROOT] = {"ADVANCED GALLERY", "Advanced", "Library components with caller-owned data and state.", 10},
    [EXTRA_IMAGES] = {"IMAGES & ICONS", "Images", "PNG transparency, aspect ratio and image buttons.", 3},
    [EXTRA_INPUT] = {"TEXT EDITORS", "Editors", "Enter activates; Escape exits. Notes support newlines.", 0},
    [EXTRA_DATA] = {"DATA WIDGETS", "Data", "Left/right selects; Enter activates. Wheel scrolls.", 2},
    [EXTRA_COLOR] = {"COLOR PICKER", "Color", "Edit preview color without changing the saved CRT preset.", 2},
    [EXTRA_GRAPHS] = {"GRAPH & GAUGE", "Graphs", "Change level; live graphs and meter follow it.", 3},
    [EXTRA_DIALOGS] = {"MESSAGES & TOASTS", "Messages", "Dialogs capture input until closed.", 10},
    [EXTRA_FILES] = {"FILE BROWSER", "Files", "Select a directory to open it. No files are modified.", 0},
};

static const char *const theme_names[]={"PSO Cyan","Azure","Emerald","Amber","Violet","Monochrome","Silver","Gold","Crimson","Cobalt","Copper","Ice","Forest","Matrix","Mint"};
static const char *const theme_files[]={"themes/pso-cyan.theme","themes/azure.theme","themes/emerald.theme","themes/amber.theme","themes/violet.theme","themes/monochrome.theme","themes/silver.theme","themes/gold.theme","themes/crimson.theme","themes/cobalt.theme","themes/copper.theme","themes/ice.theme","themes/forest.theme","themes/matrix.theme","themes/mint.theme"};
static const PsoTheme theme_presets[]={
 {{5,38,47,218},{113,239,243,235},{39,111,125,255},{231,250,247,255},{255,157,83,255},{5,18,26,220}},
 {{8,22,55,225},{100,180,255,240},{39,72,150,255},{236,246,255,255},{255,190,76,255},{4,10,30,225}},
 {{5,42,34,225},{91,239,174,240},{34,118,91,255},{232,255,245,255},{255,187,72,255},{4,23,18,225}},
 {{48,28,7,225},{255,194,88,240},{145,86,30,255},{255,246,220,255},{120,228,255,255},{28,15,4,225}},
 {{35,15,51,225},{215,130,255,240},{103,56,145,255},{250,239,255,255},{255,177,76,255},{20,8,31,225}},
 {{20,22,24,235},{214,224,230,245},{100,110,118,255},{250,250,250,255},{255,190,85,255},{8,10,12,235}},
 {{31,35,40,232},{210,220,230,245},{112,125,138,255},{248,250,252,255},{255,190,78,255},{14,17,21,232}},
 {{47,35,8,232},{255,219,113,245},{163,121,36,255},{255,250,227,255},{112,232,255,255},{24,17,3,232}},
 {{53,11,19,232},{255,116,132,245},{157,43,61,255},{255,240,242,255},{255,202,80,255},{27,4,9,232}},
 {{12,20,62,232},{112,151,255,245},{49,75,168,255},{239,244,255,255},{255,185,76,255},{5,9,34,232}},
 {{52,25,13,232},{232,151,96,245},{142,67,39,255},{255,241,231,255},{101,220,242,255},{28,12,6,232}},
 {{8,35,49,232},{137,235,255,245},{50,139,167,255},{238,253,255,255},{255,177,80,255},{3,19,28,232}}
 ,{{9,39,24,232},{111,224,144,245},{38,119,68,255},{235,255,240,255},{255,196,82,255},{3,20,11,232}}
 ,{{2,31,12,232},{77,255,126,245},{21,151,57,255},{225,255,231,255},{239,255,92,255},{1,15,5,232}}
 ,{{8,47,43,232},{122,255,224,245},{42,148,126,255},{236,255,251,255},{255,184,75,255},{3,23,21,232}}
};
typedef struct { SDL_Color background,grid,glyph; } CyberPalette;
#include "../presets/sweetspot_palette.h"
static void apply_theme_preset(DemoMenu *s){if(!s)return;if(s->theme_preset<0||s->theme_preset>=(int)SDL_arraysize(theme_presets))s->theme_preset=0;s->ui_theme=theme_presets[s->theme_preset];char path[4096];if(demo_asset_path(path,sizeof path,theme_files[s->theme_preset]))pso_theme_load_file(path,&s->ui_theme);PsoCyberPalette palette=pso_ss_cyber_palettes[s->theme_preset];s->cyber_background=palette.background;s->cyber_grid=palette.grid;s->cyber_glyph=palette.glyph;s->red=s->ui_theme.fill.r;s->green=s->ui_theme.fill.g;s->blue=s->ui_theme.fill.b;s->opacity=s->ui_theme.fill.a*100/255;s->theme_applied=s->theme_preset;}
static SDL_Color *theme_color(DemoMenu *s){SDL_Color *colors[]={&s->ui_theme.fill,&s->ui_theme.edge,&s->ui_theme.inner,&s->ui_theme.text,&s->ui_theme.selected,&s->ui_theme.track};if(s->theme_color<0||s->theme_color>=6)s->theme_color=0;return colors[s->theme_color];}

void demo_menu_init(DemoMenu *s, bool has_gl)
{
    memset(s, 0, sizeof *s);
    s->render_height=1080;
    s->frame_width=6;s->frame_highlight=100;
    pso_nav_init(&s->nav, MAIN);
    pso_focus_scope_init(&s->gallery_focus);
    pso_scroll_view_init(&s->layout_scroll);s->layout_scroll.follow_focus=true;
    SDL_strlcpy(s->text_storage,"PSO Hunter",sizeof s->text_storage);
    pso_text_buffer_init(&s->text_buffer,s->text_storage,sizeof s->text_storage,64);
    pso_text_entry_init(&s->text_entry,false);
    pso_virtual_keyboard_init(&s->text_keyboard,PSO_KEYBOARD_QWERTY);
    s->text_keyboard.open=false;
    pso_virtual_keyboard_session_init(&s->text_session);
    pso_range_slider_init(&s->gallery_range);
    pso_scroll_view_init(&s->log_scroll);
    pso_filtered_list_init(&s->filtered);pso_search_combo_init(&s->combo);s->filter_selected=-1;s->combo_selected=-1;
    pso_text_buffer_init(&s->search_buffer,s->search_storage,sizeof s->search_storage,0);
    SDL_strlcpy(s->numeric_storage,"42",sizeof s->numeric_storage);
    pso_text_buffer_init(&s->numeric_buffer,s->numeric_storage,sizeof s->numeric_storage,0);
    SDL_strlcpy(s->notes_storage,"PSO Menu\nMultiline notes\nType or select text with the mouse.",sizeof s->notes_storage);
    pso_text_buffer_init(&s->notes_buffer,s->notes_storage,sizeof s->notes_storage,0);
    pso_text_entry_init(&s->search_entry,false);pso_text_entry_init(&s->numeric_entry,false);pso_text_area_init(&s->notes_area);
    pso_virtual_keyboard_session_init(&s->extra_session);
    pso_virtual_keyboard_session_init(&s->dialog_session);
    pso_virtual_keyboard_session_init(&s->terminal_session);
    pso_text_buffer_init(&s->terminal_buffer,s->terminal_input,sizeof s->terminal_input,0);
    s->preview_color=(SDL_Color){108,224,91,255};s->accordion=-1;
    PsoTreeNode demo_nodes[]={{"Configuration",0,true,true},{"Display",1,false,false},{"CRT",1,true,false},{"Original",2,false,false},{"Tunable",2,false,false},{"Widgets",0,true,true},{"Gallery",1,false,false}};
    memcpy(s->tree_nodes,demo_nodes,sizeof demo_nodes);
    s->cyber=pso_cyber_defaults();
    s->cyber_glyph_set=-99;s->cyber_glyph_applied=-99;
    s->cyber_glyph_weight=75;s->cyber_glyph_weight_applied=-1;
    s->cyber_unicode_gain=210;s->cyber_unicode_gain_applied=-1;
    demo_sweetspot(s,has_gl);apply_theme_preset(s); s->visible = true; s->run = true;s->show_fps=true;s->frame_limit=1;s->ui_scale=100;s->frame_pacing_status="60 FPS software limiter";
    s->gallery_level = 60;
    s->gallery_extended_open=true;
    s->gallery_range_low=25;s->gallery_range_high=75;s->pso_cursor=true;s->cursor_point=(SDL_Point){-1,-1};
    pso_window_init(&s->gallery_window,(SDL_Rect){800,288,440,568},(SDL_Point){300,260});

    s->profile_status = has_gl ? "Original ready" : "SDL test mode";
    s->dialog_status = "Not tested";
    s->preset_status = "No preset action";
    s->text_status = "Enter the field to edit";
}

void demo_menu_shutdown(DemoMenu *s)
{
    if (!s) return;
    pso_virtual_keyboard_session_dispose(&s->text_session);
    pso_virtual_keyboard_session_dispose(&s->extra_session);
    pso_virtual_keyboard_session_dispose(&s->dialog_session);
    pso_virtual_keyboard_session_dispose(&s->terminal_session);
    pso_terminal_destroy(s->terminal);
    s->terminal = NULL;
}

bool demo_menu_text_event(DemoMenu *s, const SDL_Event *event)
{
    if (!s || !event) return false;
    int page=pso_nav_page(&s->nav);
    if(page==EXTRA_TERMINAL){
        if(!s->terminal_open)return false;
        if(event->type==SDL_KEYDOWN){
            SDL_Keycode key=event->key.keysym.sym;
            if(key==SDLK_F4){if(!event->key.repeat)s->terminal_close_requested=true;return true;}
            if(key==SDLK_F1||key==SDLK_F2||key==SDLK_F3)return false;
            if(event->key.keysym.mod&KMOD_SHIFT){
                if(key==SDLK_PAGEUP||key==SDLK_PAGEDOWN){pso_terminal_scrollback_scroll(s->terminal,key==SDLK_PAGEUP?4:-4);return true;}
            }
        }
        return !s->terminal_session.active&&pso_terminal_event(s->terminal,event);
    }
    if(page==EXTRA_FILTERS)return pso_filtered_list_event(s->combo.open?&s->combo.filter:&s->filtered,event);
    if(page==EXTRA_DIALOGS&&s->dialog_kind>=5&&s->dialog_kind<=6)return !s->dialog_session.active&&pso_text_entry_event(&s->dialog_entry,&s->dialog_buffer,event,NULL,NULL);
    if(page==TEXT_INPUT)return pso_text_entry_event(&s->text_entry,&s->text_buffer,event,NULL,NULL);
    if(page==EXTRA_INPUT){
        if(s->extra_session.active)return false;
        if(s->search_entry.active)return pso_text_entry_event(&s->search_entry,&s->search_buffer,event,NULL,NULL);
        if(s->numeric_entry.active)return pso_text_entry_event(&s->numeric_entry,&s->numeric_buffer,event,pso_text_validate_number,NULL);
        return pso_text_area_event(&s->notes_area,&s->notes_buffer,event);
    }
    return false;
}

bool demo_menu_text_active(const DemoMenu *s)
{
    if(!s||!s->visible)return false;
    int page=pso_nav_page(&s->nav);
    if(page==EXTRA_TERMINAL)return s->terminal_open&&!s->terminal_session.active&&pso_terminal_running(s->terminal);
    if(page==EXTRA_FILTERS)return (s->combo.open?s->combo.filter.entry.active:s->filtered.entry.active);
    if(page==EXTRA_DIALOGS&&s->dialog_kind>=5&&s->dialog_kind<=6)return !s->dialog_session.active&&s->dialog_entry.active;
    return (page==TEXT_INPUT&&s->text_entry.active)||(page==EXTRA_INPUT&&(s->search_entry.active||s->numeric_entry.active||s->notes_area.entry.active));
}

void demo_menu_set_gallery_image(DemoMenu *s, SDL_Texture *texture)
{
    if (s) s->gallery_image=texture;
}

void demo_menu_capabilities(DemoMenu *s, PsoGles *gl)
{
    if (!s) return;
    s->gpu_diagnostics_valid=pso_gles_diagnostics(gl,&s->gpu_diagnostics);
}

PsoGlesTuning demo_menu_tuning(const DemoMenu *s)
{
    return (PsoGlesTuning){
        .warp_x = s->warp_x / 10000.f, .warp_y = s->warp_y / 10000.f,
        .vignette = s->vignette / 100.f, .corner = s->corner / 10000.f,
        .gamma = s->gamma / 100.f, .sharpness = s->sharpness / 100.f,
        .phosphor = s->phosphor / 100.f, .compensation = s->compensation / 100.f,
        .flicker = s->flicker / 100.f, .virtual_lines = (float)s->lines,
        .cross_strength = s->cross / 100.f, .cross_frequency = s->frequency / 100.f,
        .cross_softness = s->softness / 100.f
    };
}

bool demo_menu_profile(DemoMenu *s, PsoGles *gl, bool tuned)
{
    if (!tuned) {
        s->tuned = false;
        s->profile_status = gl ? "Original ready" : "SDL test mode";
        return true;
    }
    char path[4096];
    if (!gl || !demo_asset_path(path,sizeof path,s->desktop_alpha_available?"shaders/zfast_crt_geo_tuned_alpha.glsl":"shaders/zfast_crt_geo_tuned.glsl") || !pso_gles_load_tuned(gl,path)) {
        s->tuned = false;
        s->profile_status = "Tuning failed; original kept";
        fprintf(stderr, "[CRT] Tunable profile unavailable; keeping original\n");
        return false;
    }
    s->tuned = true;
    s->profile_status = "Tunable ready";
    return true;
}

static SDL_Rect row(PsoLayout *layout)
{
    SDL_Rect rect = {0};
    bool ok = pso_layout_next(layout, &rect);
    SDL_assert(ok);
    return rect;
}

enum { DEMO_CYBER_GLYPH_ORIGINAL=-2, DEMO_CYBER_GLYPH_GENERATED=-1 };
static void cyber_glyph_choice(Pso *p,PsoLayout *layout,DemoMenu *s)
{
    static const char *const choices_with_original[]={"Original PSO (local)","Generated symbols","Latin","Cyrillic","Greek","Japanese","Chinese","Korean","Thai","Arabic","Hebrew","Devanagari","Armenian","Georgian","Ethiopic","Runic"};
    static const char *const choices_without_original[]={"Generated symbols","Latin","Cyrillic","Greek","Japanese","Chinese","Korean","Thai","Arabic","Hebrew","Devanagari","Armenian","Georgian","Ethiopic","Runic"};
    const char *const *choices=s->cyber_original_available?choices_with_original:choices_without_original;
    int count=s->cyber_original_available?(int)SDL_arraysize(choices_with_original):(int)SDL_arraysize(choices_without_original);
    int selected=s->cyber_original_available?
        (s->cyber_glyph_set==DEMO_CYBER_GLYPH_ORIGINAL?0:s->cyber_glyph_set==DEMO_CYBER_GLYPH_GENERATED?1:s->cyber_glyph_set+2):
        (s->cyber_glyph_set==DEMO_CYBER_GLYPH_GENERATED?0:s->cyber_glyph_set+1);
    if(selected<0||selected>=count)selected=s->cyber_original_available?1:0;
    pso_choice(p,row(layout),"Glyph alphabet",choices,count,&selected);
    int next=s->cyber_original_available?(selected==0?DEMO_CYBER_GLYPH_ORIGINAL:selected==1?DEMO_CYBER_GLYPH_GENERATED:selected-2):
        (selected==0?DEMO_CYBER_GLYPH_GENERATED:selected-1);
    if(next!=s->cyber_glyph_set){s->cyber_glyph_set=next;s->cyber_glyph_status="Loading glyph set...";s->fps_dirty=true;}
}

static void inspector(Pso *p, const char *title)
{
    pso_panel_variant(p, (SDL_Rect){1280,288,592,370}, title, true);
}

static void draw_help(Pso *p, const DemoMenu *s, Page page)
{
    char path[160] = "";
    for (int i = 0; i <= s->nav.depth; ++i) {
        int id = s->nav.page[i];
        if (id < 0 || id >= PAGE_COUNT) continue;
        size_t used = strlen(path);
        if (used < sizeof path - 1)
            snprintf(path + used, sizeof path - used, "%s%s", i ? " / " : "", pages[id].crumb);
    }
    /* Cyber Background has fourteen live controls.  Keep their normal, readable
       row height and compact only its otherwise two-line footer, so the last
       controls never sit underneath the navigation/help panel. */
    if(page==CYBER_SETTINGS){
        pso_panel(p,(SDL_Rect){48,964,1140,92},NULL);
        pso_text_ellipsis(p,(SDL_Rect){72,972,1092,36},path,PSO_TEXT_LEFT);
        pso_text_ellipsis(p,(SDL_Rect){72,1010,1092,36},pages[page].help,PSO_TEXT_LEFT);
        return;
    }
    pso_panel(p, (SDL_Rect){PSO_SS_MARGIN,868,1140,152}, NULL);
    pso_text_ellipsis(p,(SDL_Rect){72,880,1092,44},path,PSO_TEXT_LEFT);
    pso_text_wrapped(p,(SDL_Rect){72,926,1092,86},pages[page].help,42,2);
}

/* 0967: a dedicated, opaque foreground shell, using the existing PSO material.
 * 40 x 16 cells at 30 x 42 logical pixels; the old view was 48 x 18 at 14 x 11.
 * The modal is intentionally independent of the public SDK's terminal API. */
static bool demo_terminal_popup(DemoMenu *s, Pso *p)
{
    if (!s->terminal) return true;
    pso_terminal_poll(s->terminal);
    PsoTheme old_theme, opaque;
    pso_get_theme(p, &old_theme);
    opaque = old_theme;
    opaque.fill.a = 255;
    pso_theme(p, opaque);
    pso_panel_variant(p, (SDL_Rect){120,130,1680,880}, "INTERACTIVE TERMINAL", true);
    pso_theme(p, old_theme);
    bool close = s->terminal_close_requested;
    s->terminal_close_requested = false;
    if (s->terminal_session.active) {
        pso_text_ellipsis(p, (SDL_Rect){158,220,1600,48},
                         "Type a command, then OK to send; Cancel keeps the shell open.", PSO_TEXT_LEFT);
        pso_text_ellipsis(p, (SDL_Rect){158,274,1600,48},
                         s->terminal_session.draft.data, PSO_TEXT_LEFT);
        pso_focus_set(p,0);
        int result = pso_virtual_keyboard_session(p, (SDL_Rect){158,340,1600,620}, &s->terminal_session);
        if (result > 0) {
            pso_terminal_write(s->terminal, s->terminal_buffer.data, s->terminal_buffer.length);
            pso_terminal_write(s->terminal, "\r", 1);
            pso_text_buffer_set(&s->terminal_buffer, "", NULL, NULL);
        }
        /* The keyboard owns Back while it is active. */
        return close;
    }
    bool running = pso_terminal_running(s->terminal);
    const SDL_Rect output = {152,230,1200,672};
    pso_text_ellipsis(p, (SDL_Rect){760,148,900,42}, pso_terminal_status(s->terminal), PSO_TEXT_RIGHT);
    pso_terminal_draw(p, output, s->terminal);
    /* The console has the dominant area; controls are confined to a separate column. */
    pso_next_widget_id(p, pso_widget_id_from_string("terminal.start-stop"));
    if (pso_button(p, (SDL_Rect){1380,230,380,52}, running ? "Stop shell" : "Start shell")) {
        if (running) pso_terminal_stop(s->terminal);
        else pso_terminal_start(s->terminal, NULL);
    }
    pso_widget_enabled(p, running);
    pso_next_widget_id(p, pso_widget_id_from_string("terminal.keyboard"));
    bool keyboard = pso_button(p, (SDL_Rect){1380,286,380,52}, "Keyboard");
    pso_widget_enabled(p, true);
    pso_next_widget_id(p, pso_widget_id_from_string("terminal.older"));
    if (pso_button(p, (SDL_Rect){1380,342,380,52}, "Scrollback up")) pso_terminal_scrollback_scroll(s->terminal, 4);
    pso_next_widget_id(p, pso_widget_id_from_string("terminal.newer"));
    if (pso_button(p, (SDL_Rect){1380,398,380,52}, "Scrollback down")) pso_terminal_scrollback_scroll(s->terminal, -4);
    pso_next_widget_id(p, pso_widget_id_from_string("terminal.live"));
    if (pso_button(p, (SDL_Rect){1380,454,380,52}, "Live output")) pso_terminal_scrollback_scroll(s->terminal, -pso_terminal_scrollback_offset(s->terminal));
    pso_text_ellipsis(p, (SDL_Rect){1380,514,380,44}, "REMOTE KEYS", PSO_TEXT_LEFT);
    static const struct { const char *label; PsoTerminalSpecialKey key; } keys[] = {
        {"Ctrl+C",PSO_TERMINAL_CTRL_C}, {"Ctrl+D",PSO_TERMINAL_CTRL_D},
        {"Tab",PSO_TERMINAL_TAB}, {"Enter",PSO_TERMINAL_ENTER},
        {"Esc",PSO_TERMINAL_ESCAPE}, {"Bksp",PSO_TERMINAL_BACKSPACE},
        {"Left",PSO_TERMINAL_LEFT}, {"Right",PSO_TERMINAL_RIGHT},
        {"Up",PSO_TERMINAL_UP}, {"Down",PSO_TERMINAL_DOWN}
    };
    pso_widget_enabled(p, running);
    for (int i=0; i<(int)SDL_arraysize(keys); ++i) {
        pso_next_widget_id(p, pso_widget_id_from_string(keys[i].label));
        if (pso_button(p, (SDL_Rect){1380+(i%2)*192,562+(i/2)*50,188,48}, keys[i].label))
            pso_terminal_special(s->terminal, keys[i].key);
    }
    pso_widget_enabled(p, true);
    pso_next_widget_id(p, pso_widget_id_from_string("terminal.close"));
    if (pso_button(p, (SDL_Rect){1380,824,380,58}, "Close terminal") || pso_back(p)) close = true;
    char status[96];
    snprintf(status, sizeof status, "Scrollback: %d / %d lines | F4: close | Wheel: history",
             pso_terminal_scrollback_offset(s->terminal), pso_terminal_scrollback_lines(s->terminal));
    pso_text_ellipsis(p, (SDL_Rect){152,925,1608,48}, status, PSO_TEXT_LEFT);
    if (keyboard && !close) {
        /* Begin only after all parent controls were registered, so the draft
         * can restore the keyboard button's stable focus on return. */
        pso_virtual_keyboard_session_begin(p, &s->terminal_session, &s->terminal_buffer,
                                          PSO_KEYBOARD_QWERTY, NULL, NULL);
    }
    return close;
}

void demo_menu_draw(DemoMenu *s, Pso *p, PsoGles *gl, double seconds)
{
    if (!s->visible) return;
    pso_set_ui_scale(p, s->ui_scale / 100.f);
    if(s->theme_applied!=s->theme_preset)apply_theme_preset(s);
    s->ui_theme.fill=(SDL_Color){(Uint8)s->red,(Uint8)s->green,(Uint8)s->blue,(Uint8)(s->opacity*255/100)};
    pso_theme(p,s->ui_theme);
    pso_panel_material(p, (PsoPanelMaterial){s->thickness,s->gap,s->contrast,s->gradient,s->radius});
    pso_frame_material(p,(PsoFrameMaterial){(PsoFrameStyle)s->frame_style,s->frame_width,s->frame_shadow_depth,s->frame_shadow,s->frame_highlight});
    pso_crt(p, (PsoCrt){0,0,s->jitter/100.f});
    pso_begin(p, seconds);
    bool modal_frame=pso_nav_page(&s->nav)==EXTRA_DIALOGS&&s->dialog_kind!=0;
    if(modal_frame)pso_modal_begin(p,&s->modal);
    bool combo_frame=pso_nav_page(&s->nav)==EXTRA_FILTERS&&s->combo.open;
    if(combo_frame)pso_modal_begin(p,&s->combo.modal);
    bool terminal_frame=pso_nav_page(&s->nav)==EXTRA_TERMINAL&&s->terminal_open;
    if(terminal_frame)pso_modal_begin(p,&s->terminal_modal);

    Page page = (Page)pso_nav_page(&s->nav);
    if (page < 0 || page >= PAGE_COUNT) page = MAIN;
    /* Only the floating-window showcase owns resize/move cursor states. */
    if (page != EXTENDED) s->gallery_window.cursor = PSO_CURSOR_ARROW;
    int next = -1;
    bool back = false;
    if (page != DIALOG && page != QUIT) {
        pso_panel(p, (SDL_Rect){48,48,740,208}, "DISPLAY SYSTEM / ONLINE");
        pso_text(p,84,124,"SIGNAL");
        pso_bar(p,(SDL_Rect){256,130,480,24},.94f,(SDL_Color){86,225,112,255});
        pso_text(p,84,180,"LEVEL");
        pso_bar(p,(SDL_Rect){256,186,480,24},s->brightness/100.f,(SDL_Color){227,221,81,255});

        int n = page==TEXT_INPUT&&s->text_session.active?1:pages[page].rows;
        int row_height=page==CYBER_SETTINGS?40:(page==FRAME||page==EXTRA_DIALOGS||page==EXTRA_ROOT)?44:56;
        int panel_height=116+n*row_height;
        /* Leave a visual gap before Cyber's compact footer.  The normal
           header spacing is retained while the 14th row stays inside. */
        if(page==CYBER_SETTINGS)panel_height=664;
        if(page==LAYOUTS||page==EXTENDED||page==EXTRA_INPUT||page==EXTRA_FILES)panel_height=568;
        pso_panel_variant(p, (SDL_Rect){48,288,740,panel_height}, pages[page].title, true);
        PsoLayout layout;
        pso_layout_init(&layout, (SDL_Rect){76,380,680,n*row_height}, row_height, 0);
#define OPEN(label, target) do { pso_next_widget_id(p,pso_widget_id_from_string(label)); if (pso_button(p,row(&layout),label)) next=(target); } while (0)
#define STEP(label, field, lo, hi, inc) do { pso_next_widget_id(p,pso_widget_id_from_string(label)); pso_stepper(p,row(&layout),label,&s->field,lo,hi,inc); } while (0)
#define RETURN() do { pso_next_widget_id(p,pso_widget_id_from_string("Return")); if (pso_button(p,row(&layout),"Return")) back=true; } while (0)
        switch (page) {
        case MAIN:
            OPEN("Cyber background", CYBER_SETTINGS);
            OPEN("Display", DISPLAY);
            OPEN("Appearance", APPEARANCE);
            OPEN("CRT effects", CRT);
            OPEN("Profiles", FX_PRESETS);
            OPEN("Widget gallery", GALLERY);
            OPEN("Quit", QUIT);
            break;
        case DISPLAY: {
            static const char *const patterns[]={"Color bars","Dark field","Solid black","PSO cyber grid"};
            static const char *const limits[]={"30 FPS","60 FPS","120 FPS","Unlimited","VSync"};
            pso_choice(p,row(&layout),"Pattern",patterns,4,&s->pattern);
            pso_toggle(p,row(&layout),"Grid overlay",&s->grid);
            bool pso_cursor=s->pso_cursor;
            pso_toggle(p,row(&layout),"Show PSO pointer",&s->pso_cursor);
            if(pso_cursor!=s->pso_cursor)s->fps_dirty=true;
            bool show_fps=s->show_fps;
            pso_toggle(p,row(&layout),"Show FPS counter",&s->show_fps);
            if(show_fps!=s->show_fps)s->fps_dirty=true;
            int frame_limit=s->frame_limit;
            pso_choice(p,row(&layout),"Frame rate limit",limits,5,&s->frame_limit);
            if(frame_limit!=s->frame_limit)s->frame_limit_dirty=true;
            int ui_scale=s->ui_scale;
            pso_slider(p,row(&layout),"UI Scale %",&s->ui_scale,50,200);
            /* Keyboard, remote and wheel use a predictable ten-percent step. */
            s->ui_scale=((s->ui_scale+5)/10)*10;
            if(s->ui_scale<50)s->ui_scale=50;
            if(s->ui_scale>200)s->ui_scale=200;
            if(ui_scale!=s->ui_scale)s->ui_scale_dirty=true;
            pso_slider(p,row(&layout),"Signal level",&s->brightness,0,100);
            OPEN("Remote bindings",INPUT_BINDINGS);
            RETURN();
            inspector(p,"FRAME PACING");
            pso_text_ellipsis(p,(SDL_Rect){1310,392,532,48},s->frame_pacing_status?s->frame_pacing_status:"Not configured",PSO_TEXT_LEFT);
            break;
        }
        case CYBER_SETTINGS: {
            /* Entering this page previews the decorative background. */
            s->pattern=3;
            cyber_glyph_choice(p,&layout,s);
            int glyph_weight=s->cyber_glyph_weight;
            pso_stepper(p,row(&layout),"Font stroke weight %",&s->cyber_glyph_weight,0,100,5);
            if(glyph_weight!=s->cyber_glyph_weight)s->fps_dirty=true;
            int unicode_gain=s->cyber_unicode_gain;
            pso_stepper(p,row(&layout),"Unicode gain %",&s->cyber_unicode_gain,100,300,10);
            if(unicode_gain!=s->cyber_unicode_gain)s->fps_dirty=true;
            STEP("Density %",cyber.grid_ratio,0,100,5);s->cyber.cell=80-s->cyber.grid_ratio*56/100;
            /* The profile keeps real units. Only quantize on user edits. */
            int curvature=((s->cyber.curvature<0?-s->cyber.curvature:s->cyber.curvature)*100+140)/280;
            int vertical=(s->cyber.vertical_curvature*100+140)/280;
            if(curvature>100)curvature=100;
            if(vertical>100)vertical=100;
            pso_next_widget_id(p,pso_widget_id_from_string("Horizontal curvature %"));
            if(pso_stepper(p,row(&layout),"Horizontal curvature %",&curvature,0,100,1))s->cyber.curvature=-(curvature*280+50)/100;
            pso_next_widget_id(p,pso_widget_id_from_string("Vertical curvature %"));
            if(pso_stepper(p,row(&layout),"Vertical curvature %",&vertical,0,100,1))s->cyber.vertical_curvature=(vertical*280+50)/100;
            STEP("Vertical FOV deg",cyber.vertical_fov,15,100,1);
            STEP("Glyph size %",cyber.glyph_scale,0,100,5);
            STEP("Grid intensity %",cyber.grid_intensity,0,100,5);
            STEP("Glyph intensity %",cyber.glyph_intensity,0,100,5);
            STEP("Center visibility %",cyber.center_visibility,1,100,1);
            OPEN("Glyph timing",CYBER_TIMING);
            if(pso_button(p,row(&layout),"Restore PSO defaults"))s->cyber=pso_cyber_defaults();
            RETURN();
            inspector(p,"GLYPH SOURCE");
            pso_text_ellipsis(p,(SDL_Rect){1310,392,532,48},s->cyber_glyph_status?s->cyber_glyph_status:"Ready",PSO_TEXT_LEFT);
            break;
        }
        case CYBER_TIMING: {
            bool glyphs=s->cyber.glyphs!=0;
            pso_toggle(p,row(&layout),"Animated glyphs",&glyphs);s->cyber.glyphs=glyphs;
            STEP("Refresh interval ms",cyber.refresh_ms,60,2000,20);
            STEP("Visible duration %",cyber.hold_percent,40,94,1);
            STEP("Blank duration %",cyber.blank_percent,0,4,1);
            bool messages=s->cyber.messages!=0;
            pso_toggle(p,row(&layout),"Hidden messages",&messages);s->cyber.messages=messages;
            RETURN();
            inspector(p,"GLYPH CYCLE");
            char phase[32];snprintf(phase,sizeof phase,"%.1f %%",(100-s->cyber.hold_percent-s->cyber.blank_percent)/2.0);
            pso_key_value(p,(SDL_Rect){1310,392,532,48},"Fade out",phase);
            pso_key_value(p,(SDL_Rect){1310,454,532,48},"Fade in",phase);
            break;
        }
        case INPUT_BINDINGS: {
            static const char *const actions[]={"Up","Down","Left","Right","Accept","Back"};
            pso_choice(p,row(&layout),"Action",actions,6,&s->binding_action);
            if(pso_button(p,row(&layout),s->binding_capture?"Press a key (F4 cancels)":"Capture key")&&s->input_adapter)s->binding_capture=true;
            if(pso_button(p,row(&layout),s->binding_capture_controller?"Press a controller button":"Capture controller")&&s->input_adapter)s->binding_capture_controller=true;
            if(pso_button(p,row(&layout),"Reset bindings")&&s->input_adapter){pso_input_init(s->input_adapter,NULL);s->binding_capture=s->binding_capture_controller=false;s->binding_status="Defaults restored";}
            RETURN();inspector(p,"CURRENT BINDING");
            if(s->input_adapter)pso_key_value(p,(SDL_Rect){1310,392,532,48},actions[s->binding_action],SDL_GetKeyName(pso_input_binding(&s->input_adapter->bindings,(PsoAction)s->binding_action)));
            if(s->input_adapter)pso_key_value(p,(SDL_Rect){1310,454,532,48},"Controller",SDL_GameControllerGetStringForButton(pso_input_controller_binding(&s->input_adapter->bindings,(PsoAction)s->binding_action)));
            pso_text_ellipsis(p,(SDL_Rect){1310,516,532,48},s->binding_status?s->binding_status:"Use pso_input_bindings_save for persistence",PSO_TEXT_LEFT);
            break;
        }
        case APPEARANCE:
            OPEN("Panel material", MATERIAL);
            OPEN("UI Theme", COLORS);
            OPEN("Frame geometry", FRAME);
            pso_widget_enabled(p,s->desktop_alpha_available);
            {bool before=s->desktop_alpha;pso_toggle(p,row(&layout),"Desktop transparency",&s->desktop_alpha);if(before!=s->desktop_alpha)s->fps_dirty=true;}
            pso_widget_enabled(p,true);
            {bool before=s->custom_window;pso_toggle(p,row(&layout),"Custom PSO decoration",&s->custom_window);if(before!=s->custom_window)s->fps_dirty=true;}
            if (pso_button(p,row(&layout),"Reset appearance")) demo_reset_appearance(s);
            RETURN();
            break;
        case MATERIAL: {
            STEP("Line height px",thickness,1,16,1);
            STEP("Gap ratio %",gap,50,400,25);
            STEP("Line contrast %",contrast,0,100,5);
            if (pso_button(p,row(&layout),"Reset lines")) {
                s->thickness=3; s->gap=100; s->contrast=34;
            }
            RETURN();
            char value[32];
            PsoPanelMaterial m={s->thickness,s->gap,s->contrast,s->gradient,s->radius};
            inspector(p,"LINE PREVIEW");
            snprintf(value,sizeof value,"%d px",pso_material_gap(m));
            pso_key_value(p,(SDL_Rect){1310,388,532,48},"Gap",value);
            snprintf(value,sizeof value,"%d px",pso_material_pitch(m));
            pso_key_value(p,(SDL_Rect){1310,450,532,48},"Pitch",value);
            pso_panel(p,(SDL_Rect){1310,518,532,110},NULL);
            break;
        }
        case COLORS: {
            static const char *const color_names[]={"Panel fill","Border","Inner lines","Text","Highlight","Track"};
            int preset=s->theme_preset;
            pso_choice(p,row(&layout),"Theme preset",theme_names,SDL_arraysize(theme_names),&s->theme_preset);
            if(preset!=s->theme_preset){apply_theme_preset(s);s->fps_dirty=true;}
            pso_choice(p,row(&layout),"Edit color",color_names,6,&s->theme_color);
            SDL_Color *color=theme_color(s);int red=color->r,green=color->g,blue=color->b,alpha=color->a;
            pso_stepper(p,row(&layout),"Red",&red,0,255,1);
            pso_stepper(p,row(&layout),"Green",&green,0,255,1);
            pso_stepper(p,row(&layout),"Blue",&blue,0,255,1);
            pso_stepper(p,row(&layout),"Alpha",&alpha,0,255,1);
            *color=(SDL_Color){(Uint8)red,(Uint8)green,(Uint8)blue,(Uint8)alpha};
            if(s->theme_color==0){s->red=color->r;s->green=color->g;s->blue=color->b;s->opacity=color->a*100/255;}
            if(pso_button(p,row(&layout),"Restore PSO Cyan")){s->theme_preset=0;apply_theme_preset(s);s->fps_dirty=true;}
            RETURN();
            break;
        }
        case FRAME: {
            static const char *const styles[]={"Double cyan","Silver","Dark recessed","None"};
            STEP("Corner radius px",radius,0,60,2);
            STEP("Gradient %",gradient,0,100,5);
            pso_choice(p,row(&layout),"Frame style",styles,4,&s->frame_style);
            STEP("Frame thickness px",frame_width,2,24,1);
            STEP("Shadow depth px",frame_shadow_depth,0,64,2);
            STEP("Inner shadow %",frame_shadow,0,100,5);
            STEP("Edge highlight %",frame_highlight,0,100,5);
            if(pso_button(p,row(&layout),"Original recessed preset")) {
                s->frame_style=PSO_FRAME_DARK;s->frame_width=12;s->frame_shadow_depth=26;
                s->frame_shadow=85;s->frame_highlight=80;s->radius=18;
            }
            if(pso_button(p,row(&layout),"Reset frame")) demo_reset_frame(s);
            RETURN();
            inspector(p,"FRAME PREVIEW");
            pso_panel_styled(p,(SDL_Rect){1310,390,532,220},NULL,
                (PsoFrameMaterial){(PsoFrameStyle)s->frame_style,s->frame_width,s->frame_shadow_depth,s->frame_shadow,s->frame_highlight});
            break;
        }
        case CRT: {
            if (pso_toggle(p,row(&layout),"Dogway GLSL",&s->crt) && !gl) s->crt=false;
            bool tuned=s->tuned;
            if (pso_toggle(p,row(&layout),"Tunable profile",&tuned))
                demo_menu_profile(s,gl,tuned);
            STEP("Scanline x10",scan,0,150,5);
            STEP("Mask intensity %",mask,0,100,5);
            if (pso_button(p,row(&layout),"Open tunable settings")) {
                if (s->tuned || demo_menu_profile(s,gl,true)) next=CRT_ADVANCED;
            }
            OPEN("Analog effects", ANALOG);
            RETURN();
            inspector(p,"PROFILE STATUS");
            pso_text(p,1310,392,s->tuned?"Tunable Dogway":"Original Dogway");
            pso_text(p,1310,454,s->profile_status);
            pso_text(p,1310,516,"F2: CRT   F3: profile");
            break;
        }
        case CRT_ADVANCED:
            OPEN("Beam & blur",CRT_BEAM);
            OPEN("Geometry",CRT_GEOMETRY);
            OPEN("Color",CRT_COLOR);
            OPEN("Cool Retro FX",FX_ROOT);
            if (pso_button(p,row(&layout),"Reset tuning")) demo_reset_tuning(s);
            RETURN();
            break;
        case CRT_BEAM:
            STEP("Cross intensity %",cross,0,100,5);
            STEP("Cross frequency %",frequency,25,200,5);
            STEP("Cross softness %",softness,0,100,5);
            STEP("Virtual lines",lines,120,540,30);
            STEP("Sharpness %",sharpness,0,100,5);
            RETURN();
            break;
        case CRT_GEOMETRY:
            STEP("Warp X x10000",warp_x,0,800,20);
            STEP("Warp Y x10000",warp_y,0,1000,20);
            STEP("Vignette %",vignette,0,100,5);
            STEP("Corner x10000",corner,0,200,1);
            RETURN();
            break;
        case CRT_COLOR:
            STEP("Gamma %",gamma,50,200,5);
            STEP("D93 phosphor %",phosphor,0,100,5);
            STEP("Beam compensation %",compensation,0,100,5);
            RETURN();
            break;
        case ANALOG:
            STEP("Rare jitter %",jitter,0,100,5);
            STEP("Tuned flicker %",flicker,0,3,1);
            RETURN();
            break;
        case GALLERY:
            pso_focus_scope_begin(p,&s->gallery_focus);
            OPEN("Layout & scroll",LAYOUTS);
            OPEN("Text entry & keyboard",TEXT_INPUT);
            OPEN("Extended controls",EXTENDED);
            OPEN("Basic controls",BASIC);
            OPEN("Lists & tabs",LISTS);
            OPEN("Indicators",INDICATORS);
            OPEN("Advanced widgets",EXTRA_ROOT);
            RETURN();
            inspector(p,"DIALOG RESULT");
            pso_text(p,1310,392,s->dialog_status);
            pso_focus_scope_end(p,&s->gallery_focus);
            break;
        case LAYOUTS: {
            SDL_Rect content;
            SDL_Rect viewport = {76,380,680,416};
            if (pso_scroll_view_begin(p,&s->layout_scroll,viewport,900,&content)) {
                pso_panel_variant(p,(SDL_Rect){content.x,content.y,650,884},"CLIPPED CONTENT",true);
                pso_text(p,content.x+28,content.y+66,"This panel deliberately extends beyond its viewport.");
                pso_text(p,content.x+28,content.y+96,"Pointer input outside the clip is ignored.");
                if (pso_button(p,(SDL_Rect){content.x+28,content.y+132,594,48},"Clipped button"))
                    ++s->gallery_clicks;
                pso_checkbox(p,(SDL_Rect){content.x+28,content.y+196,594,48},"Clipped checkbox",&s->gallery_toggle);
                pso_slider(p,(SDL_Rect){content.x+28,content.y+260,594,48},"Clipped slider",&s->gallery_level,0,100);
                pso_text_wrapped(p,(SDL_Rect){content.x+28,content.y+328,594,98},
                                 "Scroll with the wheel while it is over this region, or drag the thumb at the right. "
                                 "The renderer clip is restored when the view ends.",24,3);
                if (pso_button(p,(SDL_Rect){content.x+28,content.y+432,594,48},"Another clipped button"))
                    ++s->gallery_clicks;
                pso_status(p,(SDL_Rect){content.x+28,content.y+504,594,42},"Bottom controls are reachable by scrolling.",
                           (SDL_Color){120,230,150,255});
                PsoBoxLayout outer={(SDL_Rect){content.x+28,content.y+570,594,132},{8,8,8,8},12,0,PSO_LAYOUT_HBOX,PSO_ALIGN_STRETCH,PSO_ALIGN_STRETCH};
                PsoSizeConstraint cards[]={{{120,72},{210,112},{-1,120},1},{{120,72},{300,112},{-1,120},2}};
                for(int i=0;i<2;++i){SDL_Rect card;if(!pso_box_child_constrained(&outer,i,2,cards,&card))continue;pso_panel(p,card,i?"GROW 2":"GROW 1");PsoBoxLayout inner={card,{18,52,18,14},8,0,PSO_LAYOUT_VBOX,PSO_ALIGN_STRETCH,PSO_ALIGN_STRETCH};PsoSizeConstraint rows[]={{{0,28},{0,28},{-1,28},0},{{0,34},{0,42},{-1,48},1}};SDL_Rect nested;if(pso_box_child_constrained(&inner,0,2,rows,&nested))pso_text_ellipsis(p,nested,i?"Preferred / max":"Min / preferred",PSO_TEXT_CENTER);if(pso_box_child_constrained(&inner,1,2,rows,&nested)&&pso_button(p,nested,i?"Expanded cell":"Base cell"))++s->gallery_clicks;}
                if (pso_button(p,(SDL_Rect){content.x+28,content.y+740,594,48},"Return")) back=true;
                pso_scroll_view_end(p,&s->layout_scroll);
            }
            inspector(p,"SCROLL STATUS");
            char value[32]; snprintf(value,sizeof value,"%d px",s->layout_scroll.scroll.offset);
            pso_key_value(p,(SDL_Rect){1310,392,532,48},"Offset",value);
            pso_key_value(p,(SDL_Rect){1310,454,532,48},"Viewport","416 px");
            pso_key_value(p,(SDL_Rect){1310,516,532,48},"Content","900 px");
            break;
        }
        case TEXT_INPUT: {
            static const char *const layouts[]={"QWERTY","AZERTY","Numeric"};
            if(s->text_session.active){
                /* A dedicated keyboard surface: underlying controls are not drawn
                 * or registered, so no pointer or focus can leak into them. */
                pso_key_value(p,(SDL_Rect){76,380,680,56},s->text_entry.password?"Password":"Name",s->text_entry.password?"********":s->text_storage);
                int result=pso_virtual_keyboard_session(p,(SDL_Rect){76,468,1100,384},&s->text_session);
                if(result!=0){
                    s->text_status=result>0?"Keyboard confirmed":"Keyboard cancelled";
                }
            }else{
                pso_text_entry(p,row(&layout),s->text_entry.password?"Password":"Name",&s->text_entry,&s->text_buffer);
                if(pso_text_entry_take_virtual_request(&s->text_entry))pso_virtual_keyboard_session_begin_entry(p,&s->text_session,&s->text_entry,&s->text_buffer,(PsoKeyboardLayout)s->keyboard_layout,NULL,NULL);
                pso_choice(p,row(&layout),"Keyboard layout",layouts,3,&s->keyboard_layout);
                pso_checkbox(p,row(&layout),"Password masking",&s->text_entry.password);
                if(pso_button(p,row(&layout),"Open virtual keyboard")){
                    pso_virtual_keyboard_session_begin_entry(p,&s->text_session,&s->text_entry,&s->text_buffer,(PsoKeyboardLayout)s->keyboard_layout,NULL,NULL);
                    s->text_entry.active=false;
                    s->text_status="Virtual keyboard open";
                }
            }
            inspector(p,"TEXT STATUS");
            pso_key_value(p,(SDL_Rect){1310,392,532,48},"Value",s->text_entry.password?"********":s->text_storage);
            pso_key_value(p,(SDL_Rect){1310,454,532,48},"Layout",layouts[s->text_session.active?(int)s->text_session.keyboard.layout:s->keyboard_layout]);
            pso_key_value(p,(SDL_Rect){1310,516,532,48},"Input",s->text_session.active?"Virtual keyboard":s->text_entry.active?"Editing":"Enter to edit");
            pso_text_wrapped(p,(SDL_Rect){1310,578,532,72},s->text_status,40,1);
            break;
        }
        case EXTENDED: {
            static const char *const modes[]={"Mode Alpha","Mode Beta"};
            pso_checkbox(p,(SDL_Rect){76,380,620,48},"Checkbox",&s->gallery_toggle);
            pso_radio_group(p,(SDL_Rect){76,444,620,104},modes,2,&s->gallery_radio);
            if (pso_icon_button(p,(SDL_Rect){76,568,136,48},"[+]","Increment icon counter")) ++s->gallery_icon_clicks;
            if (pso_icon_button(p,(SDL_Rect){228,568,136,48},"[x]","Clear icon counter")) s->gallery_icon_clicks=0;
            pso_readonly(p,(SDL_Rect){76,640,620,40},"Readonly text is ellipsized when necessary: PSO Menu library");
            pso_text_aligned(p,(SDL_Rect){76,690,620,40},"Centered aligned text",PSO_TEXT_CENTER);
            pso_range_slider(p,(SDL_Rect){76,740,620,48},"Range",&s->gallery_range,&s->gallery_range_low,&s->gallery_range_high,0,100);
            if (pso_button(p,(SDL_Rect){76,796,620,48},"Return")) back=true;
            SDL_Rect window_content;
            pso_window_begin(p,&s->gallery_window,(SDL_Rect){800,288,440,568},"DRAG / RESIZE TEST",&window_content);
            pso_collapsible(p,(SDL_Rect){window_content.x,window_content.y,window_content.w,48},"Display primitives",&s->gallery_extended_open);
            pso_spinner(p,(SDL_Rect){window_content.x,window_content.y+58,window_content.w,48},"Spinner",&s->gallery_spinner,0,99,1);
            if(s->gallery_extended_open){pso_image(p,(SDL_Rect){window_content.x+18,window_content.y+130,140,88},s->gallery_image);
            pso_text_ellipsis(p,(SDL_Rect){window_content.x+18,window_content.y+228,window_content.w-36,44},"Ellipsis preserves UTF-8: Phantasy Star Online",PSO_TEXT_LEFT);
            pso_text_wrapped(p,(SDL_Rect){window_content.x+18,window_content.y+278,window_content.w-36,86},"Drag the title bar. Resize from edges or corners. The layout responds without clipping.",24,3);
            pso_progress_indeterminate(p,(SDL_Rect){window_content.x+18,window_content.y+376,window_content.w-36,24},seconds,(SDL_Color){227,221,81,255});
            pso_status(p,(SDL_Rect){window_content.x+18,window_content.y+410,window_content.w-36,44},"Connected status",(SDL_Color){120,230,150,255});}
            inspector(p,"EXTENDED STATUS");
            char value[32]; snprintf(value,sizeof value,"%d",s->gallery_icon_clicks);
            pso_key_value(p,(SDL_Rect){1310,392,532,48},"Icon clicks",value);
            pso_key_value(p,(SDL_Rect){1310,454,532,48},"Radio",modes[s->gallery_radio]);
            pso_key_value(p,(SDL_Rect){1310,516,532,48},"Image",s->gallery_image?"Host texture":"Unavailable");
            break;
        }
        case BASIC: {
            static const char *const choices[]={"Low","Medium","High"};
            if (pso_button(p,row(&layout),"Test button")) ++s->gallery_clicks;
            pso_toggle(p,row(&layout),"Test toggle",&s->gallery_toggle);
            pso_slider(p,row(&layout),"Level",&s->gallery_level,0,100);
            pso_choice(p,row(&layout),"Quality",choices,3,&s->gallery_choice);
            RETURN();
            inspector(p,"CONTROL STATUS");
            char value[32]; snprintf(value,sizeof value,"%d",s->gallery_clicks);
            pso_key_value(p,(SDL_Rect){1310,392,532,48},"Clicks",value);
            pso_key_value(p,(SDL_Rect){1310,454,532,48},"Quality",choices[s->gallery_choice]);
            pso_badge(p,(SDL_Rect){1310,520,532,56},s->gallery_toggle?"ON":"OFF",(SDL_Color){120,230,150,255});
            break;
        }
        case LISTS: {
            static const char *const tabs[]={"Video","Audio","System"};
            static const char *const entries[]={"Color bars","Grid","Black field","White field","Red field","Green field","Blue field","Checkerboard","Gradient","Geometry","Motion","Custom"};
            pso_tabs(p,(SDL_Rect){76,380,680,56},tabs,3,&s->gallery_tab);
            pso_list(p,(SDL_Rect){76,444,680,268},entries,12,4,&s->list);
            if (pso_button(p,(SDL_Rect){76,716,680,56},"Return")) back=true;
            inspector(p,"LIST INSPECTOR");
            pso_key_value(p,(SDL_Rect){1310,392,532,48},"Tab",tabs[s->gallery_tab]);
            pso_text(p,1310,454,entries[s->list.selected]);
            break;
        }
        case INDICATORS:
            pso_slider(p,row(&layout),"Level",&s->gallery_level,0,100);
            if(pso_button(p,row(&layout),"Reset level"))s->gallery_level=60;
            RETURN();
            inspector(p,"INDICATOR PREVIEW");
            pso_text(p,1310,392,"HP");
            pso_bar(p,(SDL_Rect){1410,400,430,26},s->gallery_level/100.f,(SDL_Color){108,224,91,255});
            pso_text(p,1310,454,"TP");
            pso_bar(p,(SDL_Rect){1410,462,430,26},1-s->gallery_level/100.f,(SDL_Color){227,221,81,255});
            pso_badge(p,(SDL_Rect){1310,520,532,56},s->gallery_level>20?"READY":"LOW",(SDL_Color){120,230,150,255});
            break;
        case EXTRA_ROOT:
            OPEN("Text editors",EXTRA_INPUT);
            OPEN("Data tables / trees / grids",EXTRA_DATA);
            OPEN("Color picker",EXTRA_COLOR);
            OPEN("Graphs and gauges",EXTRA_GRAPHS);
            OPEN("Dialogs and notifications",EXTRA_DIALOGS);
            OPEN("File and directory browser",EXTRA_FILES);
            OPEN("Images and icons",EXTRA_IMAGES);
            OPEN("Searchable lists",EXTRA_FILTERS);
            OPEN("Interactive terminal",EXTRA_TERMINAL);
            RETURN();
            break;
        case EXTRA_TERMINAL:
            if (!s->terminal) s->terminal = pso_terminal_create(16,40);
            if (s->terminal) {
                if(!terminal_frame)pso_terminal_poll(s->terminal);
                pso_next_widget_id(p,pso_widget_id_from_string("terminal.open"));
                if (pso_button(p,row(&layout),"Start shell")) {
                    s->terminal_open = true;
                    if (!pso_terminal_running(s->terminal)) pso_terminal_start(s->terminal,NULL);
                }
                RETURN();
                inspector(p,"TERMINAL STATUS");
                pso_text_ellipsis(p,(SDL_Rect){1310,392,532,48},pso_terminal_status(s->terminal),PSO_TEXT_LEFT);
                pso_text_wrapped(p,(SDL_Rect){1310,456,532,144},
                                 "Start opens the large terminal. F4 or Close terminal stops the shell.",48,3);
            } else {
                pso_widget_enabled(p,false);pso_button(p,row(&layout),"Terminal unavailable");pso_widget_enabled(p,true);
                RETURN();
                inspector(p,"TERMINAL STATUS");
                pso_text_wrapped(p,(SDL_Rect){1310,392,532,192},
                                 "Enable libvterm support with -Dterminal=enabled on Linux.",48,4);
            }
            break;
        case EXTRA_FILTERS: {
            SDL_Texture *textures[FILTER_ITEMS];for(int i=0;i<FILTER_ITEMS;i++)textures[i]=s->png_image?s->png_image:s->gallery_image;
            pso_next_widget_id(p,pso_widget_id_from_string("Search combo"));
            if(pso_search_combo_icon_button(p,row(&layout),"Resolution",filter_items,textures,FILTER_ITEMS,&s->combo,s->combo_selected))s->filtered.entry.active=false;
            RETURN();
            pso_panel(p,(SDL_Rect){800,288,460,568},"FILTERED LIST");
            pso_filtered_icon_list(p,(SDL_Rect){818,376,424,462},filter_items,textures,FILTER_ITEMS,&s->filtered,&s->filter_selected);
            inspector(p,"SELECTION");
            pso_text(p,1310,390,"Combo:");
            pso_text_ellipsis(p,(SDL_Rect){1310,438,532,48},s->combo_selected>=0?filter_items[s->combo_selected]:"None",PSO_TEXT_LEFT);
            pso_text(p,1310,500,"Filtered list:");
            pso_text_ellipsis(p,(SDL_Rect){1310,548,532,48},s->filter_selected>=0?filter_items[s->filter_selected]:"None",PSO_TEXT_LEFT);
            break;
        }
        case EXTRA_IMAGES: {
            SDL_Texture *image=s->png_image?s->png_image:s->gallery_image;
            if(pso_button_image(p,row(&layout),image,"Image button"))++s->image_clicks;
            if(pso_button_image(p,row(&layout),image,"Reset counter"))s->image_clicks=0;
            RETURN();
            pso_panel(p,(SDL_Rect){800,288,460,540},"IMAGE PREVIEW");
            pso_image_fit(p,(SDL_Rect){830,380,400,210},image);
            pso_icon(p,(SDL_Rect){850,620,64,64},image);
            pso_icon(p,(SDL_Rect){980,612,96,96},image);
            pso_icon(p,(SDL_Rect){1100,596,128,128},image);
            inspector(p,"IMAGE STATUS");
            pso_text_ellipsis(p,(SDL_Rect){1310,392,532,48},s->png_status?s->png_status:"Not loaded",PSO_TEXT_LEFT);
            char count[32];snprintf(count,sizeof count,"%d",s->image_clicks);
            pso_key_value(p,(SDL_Rect){1310,454,532,48},"Clicks",count);
            break;
        }
        case EXTRA_INPUT:
            if(s->extra_session.active){
                pso_virtual_keyboard_session(p,(SDL_Rect){76,380,680,408},&s->extra_session);
            }else{
                pso_search_entry(p,(SDL_Rect){76,380,680,56},&s->search_entry,&s->search_buffer);
                pso_numeric_entry(p,(SDL_Rect){76,448,680,56},"Number",&s->numeric_entry,&s->numeric_buffer);
                pso_text_area(p,(SDL_Rect){76,516,680,272},&s->notes_area,&s->notes_buffer);
                if(pso_text_entry_take_virtual_request(&s->search_entry))
                    pso_virtual_keyboard_session_begin_entry(p,&s->extra_session,&s->search_entry,&s->search_buffer,pso_text_entry_keyboard_layout(&s->search_entry,NULL),NULL,NULL);
                else if(pso_text_entry_take_virtual_request(&s->numeric_entry))
                    pso_virtual_keyboard_session_begin_entry(p,&s->extra_session,&s->numeric_entry,&s->numeric_buffer,pso_text_entry_keyboard_layout(&s->numeric_entry,pso_text_validate_number),pso_text_validate_number,NULL);
                else if(pso_text_entry_take_virtual_request(&s->notes_area.entry))
                    pso_virtual_keyboard_session_begin_entry(p,&s->extra_session,&s->notes_area.entry,&s->notes_buffer,pso_text_entry_keyboard_layout(&s->notes_area.entry,NULL),NULL,NULL);
                if(pso_button(p,(SDL_Rect){76,796,680,56},"Return"))back=true;
            }
            inspector(p,"EDITOR STATE");
            pso_key_value(p,(SDL_Rect){1310,392,532,48},"Search",s->search_storage);
            pso_key_value(p,(SDL_Rect){1310,454,532,48},"Number",s->numeric_storage);
            pso_text_wrapped(p,(SDL_Rect){1310,520,532,126},"Ctrl+A selects all. Drag to select. Home/End moves the caret.",42,3);
            break;
        case EXTRA_DATA: {
            static const char *const modes[]={"Table","Tree","Icons","Log","Accordion"};
            static const char *const headers[]={"ID","Name","State"};
            static const char *const cells[]={"01","Display","Ready","02","CRT","Ready","03","Network","Offline","04","Audio","Ready","05","Input","Ready","06","Storage","Ready","07","System","Online","08","Diagnostics","Idle","09","Video","Ready","10","Camera","Idle"};
            static const char *const icons[]={"Video","Audio","System","Input","Network","Storage","Tools","Help"};
            static const char *const logs[]={"[INFO] UI context ready","[INFO] Software renderer initialized","[INFO] Preset loaded","[INFO] Input adapter ready","[INFO] Display mode selected","[DEBUG] Layout measured","[DEBUG] Text cache ready","[INFO] Controller polling","[INFO] Widgets registered","[INFO] Main loop running","[DEBUG] Frame submitted","[INFO] No pending errors","[INFO] End of sample log"};
            SDL_Texture *data_images[10];for(int i=0;i<10;i++)data_images[i]=s->png_image?s->png_image:s->gallery_image;
            pso_choice_icons(p,row(&layout),"View",modes,data_images,5,&s->data_page);RETURN();
            SDL_Rect area={800,320,460,520};pso_panel(p,area,NULL);area=(SDL_Rect){814,340,432,482};
            if(s->data_page==0)pso_table_icons(p,area,headers,3,cells,data_images,10,&s->data_table);
            if(s->data_page==1)pso_tree_icons(p,area,s->tree_nodes,data_images,7,&s->data_tree);
            if(s->data_page==2){SDL_Texture *textures[8];for(int i=0;i<8;i++)textures[i]=data_images[i];pso_icon_grid(p,area,icons,textures,8,pso_responsive_columns(area.w,180,8,4),&s->data_grid);}
            if(s->data_page==3)pso_log_view(p,area,logs,13,&s->log_scroll);
            if(s->data_page==4){static const char *const sections[]={"Display","Audio","System"};pso_accordion(p,(SDL_Rect){area.x,area.y,area.w,174},sections,3,&s->accordion);if(s->accordion>=0)pso_text_wrapped(p,(SDL_Rect){area.x+16,area.y+190,area.w-32,180},sections[s->accordion],30,4);}
            inspector(p,"DATA PREVIEW");
            const PsoInputBindings *bindings=s->input_adapter?&s->input_adapter->bindings:NULL;
            PsoControlHint hints[]={pso_control_action(s->control_icons,bindings,PSO_LEFT,false,"Left"),pso_control_action(s->control_icons,bindings,PSO_RIGHT,false,"Right"),pso_control_action(s->control_icons,bindings,PSO_OK,false,"Activate"),pso_control_action(s->control_icons,bindings,PSO_BACK,false,"Return"),pso_control_named(s->control_icons,"mouse_left","Mouse","Point / click")};
            pso_controls_marquee(p,(SDL_Rect){1310,570,532,48},hints,5,seconds,PSO_SS_MARQUEE_SPEED);
            pso_text_wrapped(p,(SDL_Rect){1310,392,532,150},"Icons: all four arrows and Enter. Other lists: left/right. Mouse and wheel also work.",26,5);
            pso_text_marquee(p,(SDL_Rect){1310,570,532,48},"Marquee demo: this long UTF-8 description scrolls continuously when it exceeds the available width.",seconds,75.f);
            break;
        }
        case EXTRA_COLOR:
            pso_toggle(p,row(&layout),"HSV mode",&s->color_hsv);RETURN();
            pso_panel(p,(SDL_Rect){800,320,460,520},"COLOR CHANNELS");
            pso_color_picker(p,(SDL_Rect){814,400,432,320},&s->preview_color,s->color_hsv);
            inspector(p,"COLOR PREVIEW");pso_bar(p,(SDL_Rect){1310,400,532,100},1,s->preview_color);
            break;
        case EXTRA_GRAPHS: {
            static const char *const graph_modes[]={"Line graph","Bar graph","Histogram"};
            pso_slider(p,row(&layout),"Level",&s->gallery_level,0,100);pso_choice(p,row(&layout),"Graph",graph_modes,3,&s->graph_mode);RETURN();
            float samples[32];for(int i=0;i<32;i++)samples[i]=(float)s->gallery_level*(float)(i%9+2)/10.f;
            pso_panel_variant(p,(SDL_Rect){800,288,460,556},"LIVE METERS",true);
            if(s->graph_mode==2)pso_histogram(p,(SDL_Rect){824,380,412,164},samples,32,0,100,10,s->preview_color);
            else pso_graph(p,(SDL_Rect){824,380,412,164},samples,32,0,100,s->graph_mode!=0,s->preview_color);
            pso_gauge(p,(SDL_Rect){920,550,220,220},s->gallery_level/100.f,s->preview_color);pso_vu_meter(p,(SDL_Rect){824,788,412,32},s->gallery_level/100.f);
            break;
        }
        case EXTRA_DIALOGS: {
            if(pso_button(p,row(&layout),"Information"))s->dialog_kind=1;
            if(pso_button(p,row(&layout),"Warning"))s->dialog_kind=2;
            if(pso_button(p,row(&layout),"Error"))s->dialog_kind=3;
            if(pso_button(p,row(&layout),"Progress")){s->dialog_kind=4;s->progress_start=seconds;}
            if(pso_button(p,row(&layout),"Text input dialog")){
                s->dialog_kind=5;SDL_strlcpy(s->dialog_draft,s->dialog_value,sizeof s->dialog_draft);
                pso_text_buffer_init(&s->dialog_buffer,s->dialog_draft,sizeof s->dialog_draft,64);pso_text_entry_init(&s->dialog_entry,false);
            }
            if(pso_button(p,row(&layout),"Color picker dialog")){
                s->dialog_kind=6;s->dialog_color=s->preview_color;
                snprintf(s->dialog_draft,sizeof s->dialog_draft,"%02X%02X%02X%02X",s->dialog_color.r,s->dialog_color.g,s->dialog_color.b,s->dialog_color.a);
                pso_text_buffer_init(&s->dialog_buffer,s->dialog_draft,sizeof s->dialog_draft,8);pso_text_entry_init(&s->dialog_entry,false);
            }
            if(pso_button(p,row(&layout),"Context menu"))s->dialog_kind=7;
            if(pso_button(p,row(&layout),"Send toast"))pso_toast_push(&s->toasts,"Test notification",seconds,4);
            if(pso_button(p,row(&layout),"Confirmation dialog"))next=DIALOG;
            if(pso_button(p,row(&layout),"Return"))back=true;
            inspector(p,"DIALOG RESULT");pso_text_ellipsis(p,(SDL_Rect){1310,392,532,48},s->dialog_value,PSO_TEXT_LEFT);
            pso_toasts(p,(SDL_Rect){800,660,460,52},&s->toasts,seconds);
            break;
        }
        case EXTRA_FILES: {
            if(!s->file_browser_ready)s->file_browser_ready=pso_file_browser_open(&s->browser,".",s->directory_mode);
            if(pso_toggle(p,(SDL_Rect){76,380,680,56},"Directories only",&s->directory_mode)){s->file_browser_ready=pso_file_browser_open(&s->browser,s->browser.path[0]?s->browser.path:".",s->directory_mode);pso_focus_reset(p);}
            if(s->file_browser_ready){int result=pso_file_browser(p,(SDL_Rect){76,448,680,392},&s->browser);if(result<0)back=true;if(result>0)pso_toast_push(&s->toasts,"Selection confirmed",seconds,3);}
            else if(pso_button(p,(SDL_Rect){76,448,680,56},"Return"))back=true;
            inspector(p,"SELECTED PATH");pso_text_wrapped(p,(SDL_Rect){1310,392,532,150},s->browser.result[0]?s->browser.result:"No selection",26,5);if(s->browser.truncated)pso_text_ellipsis(p,(SDL_Rect){1310,580,532,48},"Directory listing limited to 256 entries",PSO_TEXT_LEFT);pso_toasts(p,(SDL_Rect){800,660,460,52},&s->toasts,seconds);
            break;
        }
        case FX_ROOT:
            OPEN("Light & phosphor",FX_LIGHT);
            OPEN("Analog signal",FX_SIGNAL);
            OPEN("Color & optics",FX_COLOR);
            OPEN("Glass & raster",FX_GLASS);
            OPEN("Signal instability",FX_INSTABILITY);
            if(pso_button(p,row(&layout),"Reset extra effects"))pso_retro_defaults(&s->fx);
            RETURN();
            break;
        case FX_LIGHT:
            OPEN("Bloom & halation",FX_BLOOM);
            OPEN("Persistence & ghost",FX_HISTORY);
            RETURN();
            break;
        case FX_BLOOM:
            STEP("Bloom %",fx.bloom,0,100,5);
            STEP("Bloom radius px",fx.bloom_radius,1,32,1);
            STEP("Bloom threshold %",fx.bloom_threshold,0,100,5);
            STEP("Halation %",fx.halation,0,100,5);
            RETURN();
            break;
        case FX_HISTORY:
            STEP("Persistence %",fx.persistence,0,100,5);
            STEP("Decay ms",fx.decay_ms,50,2000,50);
            STEP("Ghosting %",fx.ghost,0,100,5);
            STEP("Ghost offset px",fx.ghost_px,1,40,1);
            RETURN();
            break;
        case FX_SIGNAL:
            OPEN("Static noise",FX_NOISE);
            OPEN("Glowing line",FX_GLOW);
            OPEN("Horizontal sync",FX_SYNC);
            OPEN("Jitter & flicker",FX_JITTER);
            RETURN();
            break;
        case FX_NOISE:
            STEP("Noise %",fx.noise,0,100,1);
            STEP("Grain size px",fx.grain,1,8,1);
            STEP("Noise rate Hz",fx.noise_rate,1,60,1);
            RETURN();
            break;
        case FX_GLOW:
            STEP("Glowing line %",fx.glow,0,100,1);
            STEP("Line speed x10",fx.glow_speed,1,40,1);
            STEP("Line width %",fx.glow_width,1,30,1);
            RETURN();
            break;
        case FX_SYNC:
            STEP("H-sync %",fx.sync,0,100,1);
            STEP("H-sync rate x10",fx.sync_rate,1,50,1);
            STEP("H-sync shift px",fx.sync_px,1,30,1);
            RETURN();
            break;
        case FX_JITTER:
            STEP("Signal jitter %",fx.jitter,0,100,1);
            STEP("Jitter amplitude px",fx.jitter_px,1,12,1);
            STEP("Jitter duration ms",fx.jitter_ms,10,200,10);
            STEP("Jitter interval sec",fx.jitter_rate,2,30,1);
            STEP("Random flicker %",fx.flicker,0,10,1);
            STEP("Flicker rate Hz",fx.flicker_rate,1,30,1);
            RETURN();
            break;
        case FX_COLOR:
            STEP("RGB shift %",fx.rgb,0,100,5);
            STEP("RGB X px",fx.rgb_x,0,12,1);
            STEP("RGB Y px",fx.rgb_y,0,12,1);
            STEP("Chroma bleed %",fx.bleed,0,100,5);
            RETURN();
            break;
        case FX_GLASS:
            STEP("Ambient light %",fx.ambient,0,100,5);
            STEP("Glass reflection %",fx.reflection,0,100,5);
            STEP("Reflection size %",fx.reflection_size,5,100,5);
            OPEN("Extra phosphor mask",FX_MASK);
            RETURN();
            break;
        case FX_MASK:
            STEP("Extra mask %",fx.mask,0,100,5);
            STEP("Mask type 0-3",fx.mask_type,0,3,1);
            STEP("Mask pitch px",fx.mask_pitch,2,12,1);
            RETURN();
            break;
        case FX_INSTABILITY:
            STEP("Interlace %",fx.interlace,0,100,5);
            STEP("Beam breathing %",fx.breathing,0,100,5);
            STEP("Dropout %",fx.dropout,0,100,1);
            STEP("Dropout rate x10",fx.dropout_rate,1,50,1);
            OPEN("Vertical roll",FX_ROLL);
            OPEN("Power animation",FX_POWER);
            RETURN();
            break;
        case FX_ROLL:
            STEP("Vertical roll %",fx.roll,0,100,5);
            STEP("Roll speed x10",fx.roll_speed,1,40,1);
            RETURN();
            break;
        case FX_POWER:
            if(pso_button(p,row(&layout),"Preview power cycle")){s->fx.power_start=SDL_GetTicks();s->fx.power_cycle=true;}
            RETURN();
            break;
        case FX_PRESETS:
            { static const char *const profiles[]={"Player 1","Player 2","Guest"};
            pso_choice(p,row(&layout),"Profile",profiles,3,&s->preset_slot); }
            if(pso_button(p,row(&layout),"Save full configuration"))s->preset_status=demo_preset(s,true)?"Preset saved":"Save failed";
            if(pso_button(p,row(&layout),"Load full configuration")) {
                if(demo_preset(s,false)) {
                    bool ok=demo_menu_profile(s,gl,s->tuned);
                    s->preset_status=ok?"Configuration loaded":"Loaded; original fallback";
                } else s->preset_status="Load failed";
            }
            STEP("FX quality divisor",fx.quality,2,8,1);
            if(pso_button(p,row(&layout),"Restore Sweet Spot")){
                if(demo_sweetspot(s,gl!=NULL)) { demo_menu_profile(s,gl,s->tuned);s->preset_status="Sweet Spot restored"; }
                else s->preset_status="Sweet Spot unavailable";
            }
            RETURN();
            break;
        default: break;
        }
#undef OPEN
#undef STEP
#undef RETURN
        if (page==CRT_ADVANCED || page==CRT_BEAM || page==CRT_GEOMETRY || page==CRT_COLOR || page==ANALOG) {
            inspector(p,"PROFILE STATUS");
            pso_text(p,1310,392,s->tuned?"Tunable Dogway":"Original Dogway");
            pso_text(p,1310,454,s->crt&&s->tuned?"Tuning applied":"Tuning stored only");
            if(page==CRT_BEAM)
                pso_text(p,1310,516,s->cross==100?"Virtual lines inactive":"Virtual lines active");
            else if(page==ANALOG)
                pso_text(p,1310,516,"Jitter works in all modes");
            else pso_text(p,1310,516,"F2: CRT   F3: profile");
        }
        if(page==FX_PRESETS){
            inspector(p,"PROFILE STATUS");
            pso_text_ellipsis(p,(SDL_Rect){1310,392,532,48},s->preset_status,PSO_TEXT_LEFT);
            pso_text_ellipsis(p,(SDL_Rect){1310,454,532,48},"Frame and shadow settings included",PSO_TEXT_LEFT);
            pso_text_ellipsis(p,(SDL_Rect){1310,516,532,48},"Last used profile loads at startup",PSO_TEXT_LEFT);
        }
        if(page>=FX_ROOT && page<FX_PRESETS){
            inspector(p,"RETRO FX STATUS");
            pso_text(p,1310,392,s->crt&&s->tuned?"Tunable active":"Requires Tunable CRT");
            pso_text(p,1310,454,pso_retro_active(&s->fx)?"Extra FX enabled":"Sweet Spot bypass");
            pso_text(p,1310,516,"F2: CRT   F3: profile");
        }
        if (page != MAIN && !(page==EXTRA_DIALOGS&&s->dialog_kind) && !(page==EXTRA_FILTERS&&s->combo.open) && !terminal_frame && pso_back(p)) back=true;
    } else {
        int answer = pso_confirm(p,(SDL_Rect){520,300,880,380},
                                  page==QUIT?"EXIT SYSTEM":"TEST DIALOG",
                                  page==QUIT?"Close the prototype?":"Confirm this test action?");
        if (answer != 0) {
            if (page==QUIT && answer==1) s->run=false;
            else {
                if (page==DIALOG) s->dialog_status=answer==1?"Confirmed":"Cancelled";
                back=true;
            }
        }
    }

    draw_help(p,s,page);
    if (page != DIALOG && page != QUIT) {
        pso_panel(p,(SDL_Rect){1280,696,592,324},"SYSTEM INFORMATION");
        pso_separator(p,(SDL_Rect){1306,764,540,4});
        pso_key_value(p,(SDL_Rect){1312,778,528,48},"Renderer",gl?"GLES2":"SDL2");
        pso_key_value(p,(SDL_Rect){1312,840,528,48},"CRT",s->crt?(s->tuned?"Tunable":"Original"):"OFF");
        char resolution[32];
        snprintf(resolution,sizeof resolution,"1.0-RC1 / %dp",s->render_height);
        pso_key_value(p,(SDL_Rect){1312,902,528,48},"Prototype",resolution);
        char capability[80];
        if (s->gpu_diagnostics_valid) {
            snprintf(capability,sizeof capability,"max %d / %d units",s->gpu_diagnostics.maximum_texture_size,s->gpu_diagnostics.texture_units);
            pso_key_value(p,(SDL_Rect){1312,964,528,48},"GPU",capability);
        } else pso_key_value(p,(SDL_Rect){1312,964,528,48},"GPU","Not available");
    }
    if(modal_frame){
        pso_modal_foreground(p);int result=0;
        if(s->dialog_session.active){
            pso_virtual_keyboard_session(p,(SDL_Rect){520,300,880,340},&s->dialog_session);
        }else if(s->dialog_kind==4)result=pso_progress_dialog(p,(SDL_Rect){650,330,620,300},"Progress",(float)((seconds-s->progress_start)/5),true);
        else if(s->dialog_kind==5){
            result=pso_text_dialog(p,(SDL_Rect){520,300,880,340},"TEXT INPUT",&s->dialog_entry,&s->dialog_buffer);
            if(pso_text_entry_take_virtual_request(&s->dialog_entry))pso_virtual_keyboard_session_begin_entry(p,&s->dialog_session,&s->dialog_entry,&s->dialog_buffer,pso_text_entry_keyboard_layout(&s->dialog_entry,NULL),NULL,NULL);
            if(result==1)SDL_strlcpy(s->dialog_value,s->dialog_draft,sizeof s->dialog_value);
        }else if(s->dialog_kind==6){
            result=pso_color_dialog(p,(SDL_Rect){520,180,880,680},&s->dialog_color,&s->dialog_entry,&s->dialog_buffer,s->color_hsv);
            if(pso_text_entry_take_virtual_request(&s->dialog_entry))pso_virtual_keyboard_session_begin_entry(p,&s->dialog_session,&s->dialog_entry,&s->dialog_buffer,pso_text_entry_keyboard_layout(&s->dialog_entry,NULL),NULL,NULL);
            if(result==1)s->preview_color=s->dialog_color;
        }
        else if(s->dialog_kind==7){static const char *const items[]={"Copy","Refresh","Cancel"};int choice=pso_context_menu(p,(SDL_Rect){800,360,400,192},items,3);if(choice!=-1){result=1;if(choice==0)SDL_SetClipboardText(s->dialog_value);if(choice==1)pso_toast_push(&s->toasts,"Refreshed",seconds,3);}}
        else if(pso_message(p,(SDL_Rect){520,300,880,340},s->dialog_kind==1?"Information":s->dialog_kind==2?"Warning":"Error","Sample message; this does not change application settings."))result=1;
        pso_modal_end(p,&s->modal,result!=0);if(result){s->dialog_kind=0;s->dialog_entry.active=false;pso_virtual_keyboard_session_dispose(&s->dialog_session);}
    }
    if(combo_frame){
        pso_modal_foreground(p);
        int result=pso_search_combo_popup(p,(SDL_Rect){520,200,880,640},filter_items,FILTER_ITEMS,&s->combo,&s->combo_selected);
        pso_modal_end(p,&s->combo.modal,result!=0);
    }
    if(terminal_frame){
        pso_modal_foreground(p);
        bool close=demo_terminal_popup(s,p);
        pso_modal_end(p,&s->terminal_modal,close);
        if(close){s->terminal_open=false;pso_virtual_keyboard_session_dispose(&s->terminal_session);pso_terminal_stop(s->terminal);}
    }
    if(s->show_fps){
        char fps[64];
        snprintf(fps,sizeof fps,"FPS: %.1f | %.1f ms",s->fps_display,s->frame_ms_display);
        pso_text_ellipsis(p,(SDL_Rect){1240,56,632,52},fps,PSO_TEXT_RIGHT);
    }
    if(s->pso_cursor&&s->cursor_point.x>=0&&seconds-s->cursor_last_motion<5.0)
        pso_cursor_draw(p,s->cursor_point,s->gallery_window.cursor);
    pso_end(p);
    if(back||next>=0)s->filtered.entry.active=false;
    if(back||next>=0){s->text_entry.active=false;s->search_entry.active=false;s->numeric_entry.active=false;s->notes_area.entry.active=false;s->text_keyboard.open=false;pso_virtual_keyboard_session_dispose(&s->text_session);pso_virtual_keyboard_session_dispose(&s->extra_session);if(page==EXTRA_TERMINAL){s->terminal_open=false;s->terminal_close_requested=false;pso_virtual_keyboard_session_dispose(&s->terminal_session);pso_terminal_stop(s->terminal);}}
    if (back) pso_nav_pop(p,&s->nav);
    else if (next >= 0) pso_nav_push(p,&s->nav,next);
}

bool demo_menu_static_frame(const DemoMenu *s)
{
    if(!s||!s->visible||s->terminal_open||s->binding_capture||s->binding_capture_controller)return false;
    /* These views either animate independently, accept live text/terminal
     * input, or can contain a fading toast/modal. Every other menu page is
     * state-driven and may safely reuse the cached GPU texture until input or
     * a diagnostics/cursor refresh invalidates it. */
    switch((Page)pso_nav_page(&s->nav)){
    case EXTENDED:
    case TEXT_INPUT:
    case EXTRA_INPUT:
    case EXTRA_FILTERS:
    case EXTRA_DATA:
    case EXTRA_TERMINAL:
    case EXTRA_DIALOGS:
    case EXTRA_FILES:
        return false;
    default:
        return true;
    }
}

int demo_menu_smoke_count(void) { return PAGE_COUNT; }
void demo_menu_smoke_page(DemoMenu *s, Pso *p, int index)
{
    if(index>=0&&index<PAGE_COUNT){pso_nav_init(&s->nav,index);pso_focus_reset(p);if(index==EXTRA_TERMINAL)s->terminal_open=pso_terminal_available();}
}
