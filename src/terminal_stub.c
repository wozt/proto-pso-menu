#include "pso_terminal.h"

bool pso_terminal_available(void) { return false; }
PsoTerminal *pso_terminal_create(int rows, int columns) { (void)rows; (void)columns; return NULL; }
void pso_terminal_destroy(PsoTerminal *terminal) { (void)terminal; }
bool pso_terminal_start(PsoTerminal *terminal, const char *shell) { (void)terminal; (void)shell; return false; }
void pso_terminal_stop(PsoTerminal *terminal) { (void)terminal; }
bool pso_terminal_running(const PsoTerminal *terminal) { (void)terminal; return false; }
const char *pso_terminal_status(const PsoTerminal *terminal) { (void)terminal; return "Terminal support not built"; }
bool pso_terminal_write(PsoTerminal *terminal, const void *bytes, size_t length) { (void)terminal; (void)bytes; (void)length; return false; }
bool pso_terminal_special(PsoTerminal *terminal, PsoTerminalSpecialKey key) { (void)terminal; (void)key; return false; }
bool pso_terminal_event(PsoTerminal *terminal, const SDL_Event *event) { (void)terminal; (void)event; return false; }
void pso_terminal_resize(PsoTerminal *terminal, int rows, int columns) { (void)terminal; (void)rows; (void)columns; }
void pso_terminal_poll(PsoTerminal *terminal) { (void)terminal; }
int pso_terminal_scrollback_lines(const PsoTerminal *terminal) { (void)terminal; return 0; }
int pso_terminal_scrollback_offset(const PsoTerminal *terminal) { (void)terminal; return 0; }
void pso_terminal_scrollback_scroll(PsoTerminal *terminal, int delta) { (void)terminal; (void)delta; }
size_t pso_terminal_text(const PsoTerminal *terminal, char *out, size_t capacity) { (void)terminal; if (out && capacity) out[0] = '\0'; return 0; }
void pso_terminal_draw(Pso *ui, SDL_Rect bounds, PsoTerminal *terminal) { (void)ui; (void)bounds; (void)terminal; }
