#include "pso_terminal.h"
#include <assert.h>
#include <string.h>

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
    for (int i = 0; i < 20; ++i) {
        pso_terminal_poll(terminal);
        SDL_Delay(10);
    }
    char screen[1024];
    assert(pso_terminal_text(terminal, screen, sizeof screen) > 0);
    assert(strstr(screen, "pso-terminal-ready"));
    const char *scroll_command = "for n in $(seq 1 24); do echo pso-scrollback-$n; done\r";
    assert(pso_terminal_write(terminal, scroll_command, strlen(scroll_command)));
    for (int i = 0; i < 30; ++i) { pso_terminal_poll(terminal);SDL_Delay(10); }
    assert(pso_terminal_scrollback_lines(terminal) > 0);
    pso_terminal_scrollback_scroll(terminal, 4);
    assert(pso_terminal_scrollback_offset(terminal) > 0);
    pso_terminal_scrollback_scroll(terminal, -1000);
    assert(pso_terminal_scrollback_offset(terminal) == 0);
    assert(pso_terminal_write(terminal, "sleep 10\r", 9));
    pso_terminal_poll(terminal);SDL_Delay(10);
    assert(pso_terminal_special(terminal, PSO_TERMINAL_CTRL_C));
    assert(pso_terminal_write(terminal, "printf pso-terminal-interrupted\r", strlen("printf pso-terminal-interrupted\r")));
    assert(pso_terminal_special(terminal, PSO_TERMINAL_UP));
    assert(!pso_terminal_special(terminal, (PsoTerminalSpecialKey)99));
    for (int i = 0; i < 20; ++i) { pso_terminal_poll(terminal);SDL_Delay(10); }
    assert(pso_terminal_text(terminal, screen, sizeof screen) > 0);
    assert(strstr(screen, "pso-terminal-interrupted"));
    pso_terminal_resize(terminal, 16, 60);
    pso_terminal_stop(terminal);
    assert(!pso_terminal_running(terminal));
    pso_terminal_destroy(terminal);
    return 0;
}
