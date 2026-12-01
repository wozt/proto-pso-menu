#ifndef PSO_TERMINAL_H
#define PSO_TERMINAL_H

#include <SDL.h>
#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct Pso Pso;
typedef struct PsoTerminal PsoTerminal;

/* Terminal support is optional. When the library was built without libvterm,
 * creation returns NULL and this reports false. */
bool pso_terminal_available(void);

/* Creation only allocates an ANSI screen. It never launches a subprocess.
 * Call pso_terminal_start explicitly, then poll once per host frame. */
PsoTerminal *pso_terminal_create(int rows, int columns);
void pso_terminal_destroy(PsoTerminal *terminal);
bool pso_terminal_start(PsoTerminal *terminal, const char *shell);
void pso_terminal_stop(PsoTerminal *terminal);
bool pso_terminal_running(const PsoTerminal *terminal);
const char *pso_terminal_status(const PsoTerminal *terminal);

/* Queue bytes for the shell. Input is drained by pso_terminal_poll. */
bool pso_terminal_write(PsoTerminal *terminal, const void *bytes, size_t length);
/* Handles physical SDL text and conventional terminal editing/navigation keys. */
bool pso_terminal_event(PsoTerminal *terminal, const SDL_Event *event);
void pso_terminal_resize(PsoTerminal *terminal, int rows, int columns);
void pso_terminal_poll(PsoTerminal *terminal);
void pso_terminal_draw(Pso *ui, SDL_Rect bounds, PsoTerminal *terminal);

#ifdef __cplusplus
}
#endif

#endif
