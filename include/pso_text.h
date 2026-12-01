#ifndef PSO_TEXT_H
#define PSO_TEXT_H

#include <stdbool.h>
#include <stddef.h>
#include <SDL.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Caller owns storage. Capacity includes the trailing NUL. Cursor and anchor
 * are byte offsets that are always kept on UTF-8 character boundaries. */
typedef struct {
    char *data;
    size_t capacity, length, cursor, anchor, maximum;
} PsoTextBuffer;

typedef bool (*PsoTextValidator)(const char *text, void *userdata);
typedef struct { char text[SDL_TEXTEDITINGEVENT_TEXT_SIZE]; int start, length; bool active; } PsoTextComposition;

bool pso_text_buffer_init(PsoTextBuffer *buffer, char *storage, size_t capacity, size_t maximum);
bool pso_text_buffer_set(PsoTextBuffer *buffer, const char *text, PsoTextValidator validator, void *userdata);
bool pso_text_insert(PsoTextBuffer *buffer, const char *text, PsoTextValidator validator, void *userdata);
bool pso_text_backspace(PsoTextBuffer *buffer);
bool pso_text_delete(PsoTextBuffer *buffer);
void pso_text_move(PsoTextBuffer *buffer, int characters, bool extend_selection);
void pso_text_home(PsoTextBuffer *buffer, bool extend_selection);
void pso_text_end(PsoTextBuffer *buffer, bool extend_selection);
void pso_text_select_all(PsoTextBuffer *buffer);
bool pso_text_has_selection(const PsoTextBuffer *buffer);
bool pso_text_copy(const PsoTextBuffer *buffer);
bool pso_text_cut(PsoTextBuffer *buffer);
bool pso_text_paste(PsoTextBuffer *buffer, PsoTextValidator validator, void *userdata);
/* Handles SDL_TEXTINPUT, SDL_TEXTEDITING and conventional editing keys.
 * Composition is transient and never changes the committed UTF-8 buffer until
 * SDL_TEXTINPUT arrives. Pass NULL when the host does not render IME text. */
bool pso_text_input_event(PsoTextBuffer *buffer, PsoTextComposition *composition,
                          const SDL_Event *event, PsoTextValidator validator, void *userdata);
/* Convenient validator for signed decimal numeric entry. */
bool pso_text_validate_number(const char *text, void *userdata);

#ifdef __cplusplus
}
#endif
#endif
