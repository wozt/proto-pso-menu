#include <psomenu.h>

int main(void)
{
    if (SDL_Init(SDL_INIT_VIDEO) != 0) return 1;
    SDL_Window *window = SDL_CreateWindow("PSO subproject", 0, 0, 320, 180, SDL_WINDOW_HIDDEN);
    SDL_Renderer *renderer = window ? SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE) : NULL;
    Pso *ui = renderer ? pso_create(renderer, NULL, 16) : NULL;
    if (ui) {
        pso_begin(ui, 0.0);
        pso_button(ui, (SDL_Rect){20, 20, 180, 36}, "Subproject host");
        pso_end(ui);
    }
    pso_destroy(ui);
    if (renderer) SDL_DestroyRenderer(renderer);
    if (window) SDL_DestroyWindow(window);
    SDL_Quit();
    return ui ? 0 : 1;
}
