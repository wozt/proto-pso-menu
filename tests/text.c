#include "pso_text.h"
#include <assert.h>
#include <string.h>
int main(void){
    char text[32]="éx";PsoTextBuffer b;assert(pso_text_buffer_init(&b,text,sizeof text,12));
    pso_text_move(&b,-1,false);assert(b.cursor==2);assert(pso_text_backspace(&b));assert(!strcmp(text,"x"));
    assert(pso_text_insert(&b,"é",NULL,NULL));assert(!strcmp(text,"éx"));
    pso_text_home(&b,false);assert(pso_text_delete(&b));assert(!strcmp(text,"x"));
    assert(pso_text_buffer_set(&b,"-12.5e2",pso_text_validate_number,NULL));
    assert(!pso_text_buffer_set(&b,"1.2.3",pso_text_validate_number,NULL));assert(!strcmp(text,"-12.5e2"));
    pso_text_select_all(&b);assert(pso_text_has_selection(&b));assert(pso_text_insert(&b,"42",pso_text_validate_number,NULL));assert(!strcmp(text,"42"));
    SDL_Event event={0};event.type=SDL_TEXTINPUT;strcpy(event.text.text,"é");assert(pso_text_input_event(&b,NULL,&event,NULL,NULL));assert(!strcmp(text,"42é"));
    event.type=SDL_KEYDOWN;event.key.keysym.sym=SDLK_BACKSPACE;assert(pso_text_input_event(&b,NULL,&event,NULL,NULL));assert(!strcmp(text,"42"));
    PsoTextComposition composition={0};event.type=SDL_TEXTEDITING;strcpy(event.edit.text,"x");event.edit.start=0;event.edit.length=1;assert(pso_text_input_event(&b,&composition,&event,NULL,NULL));assert(composition.active);
    return 0;
}
