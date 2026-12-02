#include "internal.h"
#include <vterm.h>

#include <errno.h>
#include <fcntl.h>
#include <math.h>
#include <pty.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

enum { PSO_TERMINAL_QUEUE = 8192, PSO_TERMINAL_SCROLLBACK = 512 };

struct PsoTerminal {
    VTerm *vterm;
    VTermScreen *screen;
    int rows, columns, master;
    pid_t child;
    char output[PSO_TERMINAL_QUEUE];
    size_t output_length;
    char status[96];
    VTermScreenCell *history[PSO_TERMINAL_SCROLLBACK];
    int history_columns[PSO_TERMINAL_SCROLLBACK];
    int history_first, history_count, history_offset;
};

static void terminal_utf8(char out[5], uint32_t codepoint);
static void terminal_history_clear(PsoTerminal *terminal)
{
    for (int i = 0; i < terminal->history_count; ++i)
        free(terminal->history[(terminal->history_first + i) % PSO_TERMINAL_SCROLLBACK]);
    terminal->history_first = terminal->history_count = terminal->history_offset = 0;
}
static int terminal_history_push(int columns, const VTermScreenCell *cells, void *userdata)
{
    PsoTerminal *terminal = userdata;
    if (!terminal || columns < 1 || !cells) return 0;
    if ((size_t)columns > SIZE_MAX / sizeof *cells) return 0;
    VTermScreenCell *line = malloc((size_t)columns * sizeof *line);
    if (!line) return 0;
    memcpy(line, cells, (size_t)columns * sizeof *line);
    int index;
    if (terminal->history_count == PSO_TERMINAL_SCROLLBACK) {
        index = terminal->history_first;
        free(terminal->history[index]);
        terminal->history_first = (terminal->history_first + 1) % PSO_TERMINAL_SCROLLBACK;
    } else {
        index = (terminal->history_first + terminal->history_count++) % PSO_TERMINAL_SCROLLBACK;
    }
    terminal->history[index] = line;
    terminal->history_columns[index] = columns;
    if (terminal->history_offset > 0 && terminal->history_offset < terminal->history_count)
        ++terminal->history_offset;
    return 1;
}
static int terminal_history_clear_callback(void *userdata)
{
    if (userdata) terminal_history_clear(userdata);
    return 1;
}
static const VTermScreenCallbacks terminal_screen_callbacks = {
    .sb_pushline = terminal_history_push,
    .sb_clear = terminal_history_clear_callback
};

static void terminal_status(PsoTerminal *terminal, const char *message)
{
    SDL_strlcpy(terminal->status, message, sizeof terminal->status);
}

static void terminal_reap(PsoTerminal *terminal)
{
    if (!terminal || terminal->child <= 0) return;
    int result = 0;
    pid_t waited = waitpid(terminal->child, &result, WNOHANG);
    if (waited != terminal->child) return;
    terminal->child = -1;
    if (WIFEXITED(result))
        snprintf(terminal->status, sizeof terminal->status, "Shell exited (%d)", WEXITSTATUS(result));
    else if (WIFSIGNALED(result))
        snprintf(terminal->status, sizeof terminal->status, "Shell stopped (signal %d)", WTERMSIG(result));
    else
        terminal_status(terminal, "Shell stopped");
}

static void terminal_close_master(PsoTerminal *terminal)
{
    if (terminal->master >= 0) close(terminal->master);
    terminal->master = -1;
    terminal->output_length = 0;
}

/* forkpty makes the child a session/process-group leader. Signalling the
 * group also closes foreground jobs started by an interactive shell. */
static void terminal_signal(pid_t child, int signal_number)
{
    if (child <= 0) return;
    if (kill(-child, signal_number) < 0)
        kill(child, signal_number);
}

bool pso_terminal_available(void) { return true; }

PsoTerminal *pso_terminal_create(int rows, int columns)
{
    if (rows < 1 || columns < 1) return NULL;
    PsoTerminal *terminal = calloc(1, sizeof *terminal);
    if (!terminal) return NULL;
    terminal->vterm = vterm_new(rows, columns);
    if (!terminal->vterm) { free(terminal); return NULL; }
    terminal->screen = vterm_obtain_screen(terminal->vterm);
    terminal->rows = rows;
    terminal->columns = columns;
    terminal->master = -1;
    terminal->child = -1;
    vterm_screen_set_callbacks(terminal->screen, &terminal_screen_callbacks, terminal);
    vterm_screen_enable_altscreen(terminal->screen, 1);
    vterm_screen_reset(terminal->screen, 1);
    terminal_status(terminal, "Ready — Start opens a shell");
    return terminal;
}

void pso_terminal_stop(PsoTerminal *terminal)
{
    if (!terminal) return;
    terminal_reap(terminal);
    if (terminal->child > 0) {
        terminal_signal(terminal->child, SIGHUP);
        if (waitpid(terminal->child, NULL, WNOHANG) == 0) {
            terminal_signal(terminal->child, SIGKILL);
            while (waitpid(terminal->child, NULL, 0) < 0 && errno == EINTR) {}
        }
        terminal->child = -1;
        terminal_status(terminal, "Shell stopped");
    }
    terminal_close_master(terminal);
}

void pso_terminal_destroy(PsoTerminal *terminal)
{
    if (!terminal) return;
    pso_terminal_stop(terminal);
    terminal_history_clear(terminal);
    vterm_free(terminal->vterm);
    free(terminal);
}

bool pso_terminal_start(PsoTerminal *terminal, const char *shell)
{
    if (!terminal) return false;
    terminal_reap(terminal);
    if (terminal->child > 0) return true;
    terminal_close_master(terminal);
    if (!shell || !*shell) shell = getenv("SHELL");
    if (!shell || !*shell) shell = "/bin/sh";
    struct winsize size = {0};
    size.ws_row = (unsigned short)terminal->rows;
    size.ws_col = (unsigned short)terminal->columns;
    int master = -1;
    pid_t child = forkpty(&master, NULL, NULL, &size);
    if (child < 0) { terminal_status(terminal, "Unable to create PTY"); return false; }
    if (child == 0) {
        execl(shell, shell, "-i", (char *)NULL);
        _exit(127);
    }
    int flags = fcntl(master, F_GETFL, 0);
    if (flags < 0 || fcntl(master, F_SETFL, flags | O_NONBLOCK) < 0) {
        close(master);
        terminal_signal(child, SIGHUP);
        while (waitpid(child, NULL, 0) < 0 && errno == EINTR) {}
        terminal_status(terminal, "Unable to configure PTY");
        return false;
    }
    terminal->master = master;
    terminal->child = child;
    terminal_status(terminal, "Shell running");
    return true;
}

bool pso_terminal_running(const PsoTerminal *terminal)
{
    return terminal && terminal->child > 0;
}

const char *pso_terminal_status(const PsoTerminal *terminal)
{
    return terminal ? terminal->status : "Terminal unavailable";
}

bool pso_terminal_write(PsoTerminal *terminal, const void *bytes, size_t length)
{
    if (!terminal || !bytes || !length || !pso_terminal_running(terminal) ||
        length > sizeof terminal->output - terminal->output_length) return false;
    memcpy(terminal->output + terminal->output_length, bytes, length);
    terminal->output_length += length;
    return true;
}

bool pso_terminal_special(PsoTerminal *terminal, PsoTerminalSpecialKey key)
{
    static const char *const sequences[] = {
        "\003", "\004", "\t", "\033", "\177", "\r",
        "\033[A", "\033[B", "\033[D", "\033[C"
    };
    static const size_t lengths[] = {1, 1, 1, 1, 1, 1, 3, 3, 3, 3};
    if (key < PSO_TERMINAL_CTRL_C || key > PSO_TERMINAL_RIGHT) return false;
    return pso_terminal_write(terminal, sequences[key], lengths[key]);
}

static bool terminal_key(PsoTerminal *terminal, SDL_Keycode key, SDL_Keymod modifiers)
{
    const char *sequence = NULL;
    size_t length = 0;
    if ((modifiers & KMOD_CTRL) && key >= SDLK_a && key <= SDLK_z) {
        if (key == SDLK_c) return pso_terminal_special(terminal, PSO_TERMINAL_CTRL_C);
        if (key == SDLK_d) return pso_terminal_special(terminal, PSO_TERMINAL_CTRL_D);
        char control = (char)(key - SDLK_a + 1);
        return pso_terminal_write(terminal, &control, 1);
    } else switch (key) {
    case SDLK_RETURN: case SDLK_KP_ENTER: return pso_terminal_special(terminal, PSO_TERMINAL_ENTER);
    case SDLK_BACKSPACE: return pso_terminal_special(terminal, PSO_TERMINAL_BACKSPACE);
    case SDLK_TAB: return pso_terminal_special(terminal, PSO_TERMINAL_TAB);
    case SDLK_ESCAPE: return pso_terminal_special(terminal, PSO_TERMINAL_ESCAPE);
    case SDLK_UP: return pso_terminal_special(terminal, PSO_TERMINAL_UP);
    case SDLK_DOWN: return pso_terminal_special(terminal, PSO_TERMINAL_DOWN);
    case SDLK_RIGHT: return pso_terminal_special(terminal, PSO_TERMINAL_RIGHT);
    case SDLK_LEFT: return pso_terminal_special(terminal, PSO_TERMINAL_LEFT);
    case SDLK_HOME: sequence = "\033[H"; length = 3; break;
    case SDLK_END: sequence = "\033[F"; length = 3; break;
    case SDLK_DELETE: sequence = "\033[3~"; length = 4; break;
    case SDLK_PAGEUP: sequence = "\033[5~"; length = 4; break;
    case SDLK_PAGEDOWN: sequence = "\033[6~"; length = 4; break;
    default: return true; /* SDL_TEXTINPUT carries printable text. */
    }
    return pso_terminal_write(terminal, sequence, length);
}

bool pso_terminal_event(PsoTerminal *terminal, const SDL_Event *event)
{
    if (!terminal || !event || !pso_terminal_running(terminal)) return false;
    if (event->type == SDL_TEXTINPUT)
        return pso_terminal_write(terminal, event->text.text, strlen(event->text.text));
    if (event->type == SDL_KEYDOWN)
        return terminal_key(terminal, event->key.keysym.sym, (SDL_Keymod)event->key.keysym.mod);
    return false;
}

void pso_terminal_resize(PsoTerminal *terminal, int rows, int columns)
{
    if (!terminal || rows < 1 || columns < 1) return;
    terminal->rows = rows;
    terminal->columns = columns;
    vterm_set_size(terminal->vterm, rows, columns);
    if (terminal->master >= 0) {
        struct winsize size = {0};
        size.ws_row = (unsigned short)rows;
        size.ws_col = (unsigned short)columns;
        ioctl(terminal->master, TIOCSWINSZ, &size);
    }
}

void pso_terminal_poll(PsoTerminal *terminal)
{
    if (!terminal) return;
    terminal_reap(terminal);
    if (terminal->master < 0) return;
    while (terminal->output_length) {
        ssize_t written = write(terminal->master, terminal->output, terminal->output_length);
        if (written > 0) {
            memmove(terminal->output, terminal->output + written, terminal->output_length - (size_t)written);
            terminal->output_length -= (size_t)written;
        } else if (written < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) break;
        else { terminal_status(terminal, "PTY write failed"); terminal_close_master(terminal); return; }
    }
    char buffer[4096];
    for (;;) {
        ssize_t received = read(terminal->master, buffer, sizeof buffer);
        if (received > 0) vterm_input_write(terminal->vterm, buffer, (size_t)received);
        else if (received < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) break;
        else if (received == 0 || (received < 0 && errno == EIO)) { terminal_close_master(terminal); break; }
        else { terminal_status(terminal, "PTY read failed"); terminal_close_master(terminal); break; }
    }
    terminal_reap(terminal);
}

int pso_terminal_scrollback_lines(const PsoTerminal *terminal)
{
    return terminal ? terminal->history_count : 0;
}

int pso_terminal_scrollback_offset(const PsoTerminal *terminal)
{
    return terminal ? terminal->history_offset : 0;
}

void pso_terminal_scrollback_scroll(PsoTerminal *terminal, int delta)
{
    if (!terminal) return;
    long long offset = (long long)terminal->history_offset + delta;
    terminal->history_offset = offset < 0 ? 0 :
        offset > terminal->history_count ? terminal->history_count : (int)offset;
}

size_t pso_terminal_text(const PsoTerminal *terminal, char *out, size_t capacity)
{
    if (!out || !capacity) return 0;
    out[0] = '\0';
    if (!terminal || !terminal->screen) return 0;
    size_t written = vterm_screen_get_text(terminal->screen, out, capacity - 1,
                                            (VTermRect){0, terminal->rows, 0, terminal->columns});
    out[written < capacity ? written : capacity - 1] = '\0';
    return written < capacity ? written : capacity - 1;
}

static SDL_Color terminal_color(VTermScreen *screen, VTermColor color, bool foreground)
{
    if ((foreground && VTERM_COLOR_IS_DEFAULT_FG(&color)) ||
        (!foreground && VTERM_COLOR_IS_DEFAULT_BG(&color)))
        return foreground ? (SDL_Color){216, 238, 230, 255} : (SDL_Color){3, 15, 19, 255};
    vterm_screen_convert_color_to_rgb(screen, &color);
    return (SDL_Color){color.rgb.red, color.rgb.green, color.rgb.blue, 255};
}

static void terminal_utf8(char out[5], uint32_t codepoint)
{
    if (codepoint < 0x80) { out[0] = (char)codepoint; out[1] = '\0'; }
    else if (codepoint < 0x800) { out[0] = (char)(0xc0 | (codepoint >> 6)); out[1] = (char)(0x80 | (codepoint & 0x3f)); out[2] = '\0'; }
    else if (codepoint < 0x10000) { out[0] = (char)(0xe0 | (codepoint >> 12)); out[1] = (char)(0x80 | ((codepoint >> 6) & 0x3f)); out[2] = (char)(0x80 | (codepoint & 0x3f)); out[3] = '\0'; }
    else { out[0] = (char)(0xf0 | (codepoint >> 18)); out[1] = (char)(0x80 | ((codepoint >> 12) & 0x3f)); out[2] = (char)(0x80 | ((codepoint >> 6) & 0x3f)); out[3] = (char)(0x80 | (codepoint & 0x3f)); out[4] = '\0'; }
}

/* Render live and retained cells identically. Retaining full VTerm cells keeps
 * spaces, ANSI colors and cell positions intact when viewing scrollback. */
static void terminal_draw_cell(Pso *ui, VTermScreen *screen, SDL_Rect slot,
                               const VTermScreenCell *cell, int remaining_columns)
{
    if (cell->width == 0 || cell->chars[0] == UINT32_MAX) return;
    SDL_Color fg = terminal_color(screen, cell->fg, true);
    SDL_Color bg = terminal_color(screen, cell->bg, false);
    if (cell->attrs.reverse) { SDL_Color swap = fg; fg = bg; bg = swap; }
    if (cell->attrs.conceal) fg = bg;
    if (cell->width > 1 && remaining_columns > 1) slot.w *= 2;
    /* The viewport is already cleared to the default background. */
    if (bg.r != 3 || bg.g != 15 || bg.b != 19 || bg.a != 255) pso_fill(ui, slot, bg);
    if (!cell->chars[0] || cell->chars[0] == ' ') return;
    char glyph[sizeof cell->chars + 1];
    size_t used = 0;
    for (size_t i = 0; i < sizeof cell->chars / sizeof cell->chars[0]; ++i) {
        uint32_t cp = cell->chars[i];
        if (!cp) break;
        if (cp > 0x10ffff || (cp >= 0xd800 && cp <= 0xdfff)) cp = 0xfffd;
        char encoded[5]; terminal_utf8(encoded, cp);
        size_t n = strlen(encoded);
        if (used + n >= sizeof glyph) break;
        memcpy(glyph + used, encoded, n); used += n;
    }
    glyph[used] = '\0';
    if (cell->attrs.bold) {
        fg.r = (Uint8)((fg.r + 255) / 2);
        fg.g = (Uint8)((fg.g + 255) / 2);
        fg.b = (Uint8)((fg.b + 255) / 2);
    }
    pso_key_label(ui, slot, glyph, fg);
}

void pso_terminal_draw(Pso *ui, SDL_Rect bounds, PsoTerminal *terminal)
{
    if (!ui || !terminal || bounds.w < terminal->columns || bounds.h < terminal->rows) return;
    SDL_bool had_clip = SDL_RenderIsClipEnabled(ui->r);
    SDL_Rect old_clip, clip = bounds;
    SDL_RenderGetClipRect(ui->r, &old_clip);
    clip.x += ui->dx;
    clip = pso_ui_rect(ui, clip);
    if (had_clip && !SDL_IntersectRect(&old_clip, &clip, &clip)) return;
    if (SDL_RenderSetClipRect(ui->r, &clip) != 0) return;
    if (ui->enabled && ui->wheel && pso_input_contains(ui, bounds, ui->wheel_x, ui->wheel_y)) {
        pso_terminal_scrollback_scroll(terminal, ui->wheel * 3);
        ui->wheel = 0;
    }
    int cell_w = bounds.w / terminal->columns;
    int cell_h = bounds.h / terminal->rows;
    pso_fill(ui, bounds, (SDL_Color){3, 15, 19, 255});
    int first = terminal->history_count - terminal->history_offset;
    for (int row = 0; row < terminal->rows; ++row) {
        int source = first + row;
        const VTermScreenCell *history = NULL;
        int history_width = 0, screen_row = source - terminal->history_count;
        if (source < terminal->history_count) {
            int index = (terminal->history_first + source) % PSO_TERMINAL_SCROLLBACK;
            history = terminal->history[index];
            history_width = terminal->history_columns[index];
        } else if (screen_row < 0 || screen_row >= terminal->rows) continue;
        for (int col = 0; col < terminal->columns; ++col) {
            VTermScreenCell cell;
            if (source < terminal->history_count) {
                if (!history || col >= history_width) continue;
                cell = history[col];
            } else if (!vterm_screen_get_cell(terminal->screen, (VTermPos){screen_row,col}, &cell)) continue;
            terminal_draw_cell(ui, terminal->screen,
                (SDL_Rect){bounds.x+col*cell_w,bounds.y+row*cell_h,cell_w,cell_h},
                &cell, terminal->columns-col);
            if (cell.width > 1) ++col;
        }
    }
    VTermPos cursor;
    vterm_state_get_cursorpos(vterm_obtain_state(terminal->vterm), &cursor);
    if (terminal->history_offset == 0 && cursor.row >= 0 && cursor.row < terminal->rows &&
        cursor.col >= 0 && cursor.col < terminal->columns && fmod(ui->time,1.0) < .65)
        pso_fill(ui, (SDL_Rect){bounds.x+cursor.col*cell_w,bounds.y+cursor.row*cell_h+cell_h-2,cell_w,2},
                 (SDL_Color){216,238,230,220});
    SDL_RenderSetClipRect(ui->r, had_clip ? &old_clip : NULL);
}
