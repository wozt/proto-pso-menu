#include "pso_terminal.h"
#include <assert.h>

int main(void)
{
    assert(pso_terminal_available());
    PsoTerminal *terminal = pso_terminal_create(12, 40);
    assert(terminal);
    assert(!pso_terminal_running(terminal));
    assert(pso_terminal_start(terminal, "/bin/sh"));
    assert(pso_terminal_running(terminal));
    SDL_Event event = {0};
    event.type = SDL_TEXTINPUT;
    SDL_strlcpy(event.text.text, "printf pso-terminal-ready", sizeof event.text.text);
    assert(pso_terminal_event(terminal, &event));
    event.type = SDL_KEYDOWN;
    event.key.keysym.sym = SDLK_RETURN;
    assert(pso_terminal_event(terminal, &event));
    assert(pso_terminal_special(terminal, PSO_TERMINAL_CTRL_C));
    assert(pso_terminal_special(terminal, PSO_TERMINAL_UP));
    assert(!pso_terminal_special(terminal, (PsoTerminalSpecialKey)99));
    for (int i = 0; i < 20; ++i) {
        pso_terminal_poll(terminal);
        SDL_Delay(10);
    }
    pso_terminal_resize(terminal, 16, 60);
    pso_terminal_stop(terminal);
    assert(!pso_terminal_running(terminal));
    pso_terminal_destroy(terminal);
    return 0;
}
