/* 0935: bounded text and explicit pointer focus */
#include "psomenu.h"
#include "pso_input.h"
#include <assert.h>

/* A popup is drawn by pso_end(), after this helper has returned. */
static void stack_choice(Pso *ui,int *selected){
    const char *items[]={"Stack first","Stack second","Stack third"};
    assert(!pso_choice(ui,(SDL_Rect){8,8,200,32},"Stack choice",items,3,selected));
}

int main(void){
    assert(SDL_Init(SDL_INIT_VIDEO)==0);
    SDL_Surface *surface=SDL_CreateRGBSurfaceWithFormat(0,320,240,32,SDL_PIXELFORMAT_RGBA32);
    SDL_Renderer *renderer=surface?SDL_CreateSoftwareRenderer(surface):NULL;
    Pso *ui=renderer?pso_create(renderer,"/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",14):NULL;
    assert(ui);
    /* Exact logical-coordinate assertions must not depend on random CRT jitter. */
    pso_crt(ui,(PsoCrt){.35f,.015f,0.f});
    bool checked=false;int selected=-1;
    pso_begin(ui,0);pso_action(ui,PSO_OK);assert(pso_checkbox(ui,(SDL_Rect){8,8,180,32},"Check",&checked));assert(checked);
    pso_focus_set(ui,1);pso_action(ui,PSO_OK);assert(pso_radio(ui,(SDL_Rect){8,44,180,32},"Choice",2,&selected));assert(selected==2);
    pso_text_aligned(ui,(SDL_Rect){8,80,120,24},"center",PSO_TEXT_CENTER);
    pso_text_ellipsis(ui,(SDL_Rect){8,108,50,24},"A long UTF-8 label: é",PSO_TEXT_RIGHT);
    pso_text_wrapped(ui,(SDL_Rect){8,136,100,80},"wrapped words stay valid UTF-8",16,3);
    pso_progress_indeterminate(ui,(SDL_Rect){140,108,120,16},.5,(SDL_Color){100,220,100,255});
    pso_status(ui,(SDL_Rect){140,136,160,24},"Connected",(SDL_Color){100,220,100,255});pso_end(ui);
    char input_storage[32]="hi";PsoTextBuffer input;PsoTextEntry entry;assert(pso_text_buffer_init(&input,input_storage,sizeof input_storage,0));pso_text_entry_init(&entry,false);
    pso_begin(ui,1);pso_focus_set(ui,0);pso_action(ui,PSO_OK);assert(pso_text_entry(ui,(SDL_Rect){8,184,280,32},"Name",&entry,&input));
    SDL_Event event={0};event.type=SDL_TEXTINPUT;strcpy(event.text.text,"!");assert(pso_text_entry_event(&entry,&input,&event,NULL,NULL));assert(!strcmp(input_storage,"hi!"));pso_end(ui);
    pso_begin(ui,1.5);pso_focus_set(ui,1);assert(!pso_text_entry(ui,(SDL_Rect){8,184,280,32},"Name",&entry,&input));assert(!entry.active);pso_end(ui);
    PsoVirtualKeyboard keyboard;pso_virtual_keyboard_init(&keyboard,PSO_KEYBOARD_QWERTY);pso_begin(ui,2);pso_focus_set(ui,0);pso_action(ui,PSO_OK);assert(pso_virtual_keyboard(ui,(SDL_Rect){8,8,300,180},&keyboard,&input,NULL,NULL)==0);assert(!strcmp(input_storage,"hi!1"));pso_end(ui);
    const char *choices[]={"First","Second"};int selected_choice=0;pso_begin(ui,3);pso_focus_set(ui,0);pso_action(ui,PSO_OK);assert(!pso_choice(ui,(SDL_Rect){8,8,200,32},"Choice",choices,2,&selected_choice));assert(!pso_button(ui,(SDL_Rect){236,88,100,48},"Under popup"));pso_end(ui);
    int stack_selected=0;pso_begin(ui,3.5);pso_focus_set(ui,0);pso_action(ui,PSO_OK);stack_choice(ui,&stack_selected);volatile char overwrite_stack[4096]={0};(void)overwrite_stack;pso_end(ui);
    pso_pointer(ui,240,90,true);pso_begin(ui,4);assert(pso_choice(ui,(SDL_Rect){8,8,200,32},"Choice",choices,2,&selected_choice));assert(selected_choice==1);assert(!pso_button(ui,(SDL_Rect){236,88,100,48},"Under popup"));pso_end(ui);
    pso_begin(ui,5);pso_widget_enabled(ui,false);assert(!pso_button(ui,(SDL_Rect){8,8,160,32},"Disabled"));pso_widget_enabled(ui,true);assert(!pso_button(ui,(SDL_Rect){8,44,160,32},"Enabled"));pso_end(ui);assert(pso_focus_index(ui)==1);
    pso_action(ui,PSO_OK);pso_begin(ui,6);pso_widget_enabled(ui,false);assert(!pso_button(ui,(SDL_Rect){8,8,160,32},"Disabled"));pso_widget_enabled(ui,true);assert(pso_button(ui,(SDL_Rect){8,44,160,32},"Enabled"));pso_end(ui);
    int dragged=0;pso_pointer_button(ui,248,24,true);pso_begin(ui,7);pso_slider(ui,(SDL_Rect){8,8,400,32},"Drag",&dragged,0,100);pso_end(ui);assert(dragged==50);
    pso_pointer_button(ui,288,24,true);pso_begin(ui,8);pso_slider(ui,(SDL_Rect){8,8,400,32},"Drag",&dragged,0,100);pso_end(ui);assert(dragged==100);pso_pointer_button(ui,288,24,false);
    /* A thumb can be grabbed off-center without jumping, then dragged outside the track. */
    dragged=50;
    pso_pointer_button(ui,253,24,true);pso_begin(ui,8.1);pso_slider(ui,(SDL_Rect){8,8,400,32},"Drag",&dragged,0,100);pso_end(ui);assert(dragged==50);
    pso_pointer_button(ui,273,24,true);pso_begin(ui,8.2);pso_slider(ui,(SDL_Rect){8,8,400,32},"Drag",&dragged,0,100);pso_end(ui);assert(dragged==75);
    pso_pointer_button(ui,350,80,true);pso_begin(ui,8.3);pso_slider(ui,(SDL_Rect){8,8,400,32},"Drag",&dragged,0,100);pso_end(ui);assert(dragged==100);
    pso_pointer_button(ui,100,80,true);pso_begin(ui,8.4);pso_slider(ui,(SDL_Rect){8,8,400,32},"Drag",&dragged,0,100);pso_end(ui);assert(dragged==0);
    pso_pointer_button(ui,100,80,false);
    /* The launcher uses PsoInput: verify press, hold, move and release. */
    PsoInput drag_input;pso_input_init(&drag_input,NULL);
    SDL_Event drag_event={0};dragged=50;
    drag_event.type=SDL_MOUSEBUTTONDOWN;drag_event.button.button=SDL_BUTTON_LEFT;
    assert(pso_input_event(&drag_input,&drag_event,248,24));
    pso_input_apply(&drag_input,ui,100);pso_begin(ui,8.5);
    pso_slider(ui,(SDL_Rect){8,8,400,32},"Drag",&dragged,0,100);pso_end(ui);assert(dragged==50);
    drag_event.type=SDL_MOUSEMOTION;drag_event.motion.state=SDL_BUTTON_LMASK;
    assert(pso_input_event(&drag_input,&drag_event,268,24));
    pso_input_apply(&drag_input,ui,110);pso_begin(ui,8.6);
    pso_slider(ui,(SDL_Rect){8,8,400,32},"Drag",&dragged,0,100);pso_end(ui);assert(dragged==75);
    drag_event.type=SDL_MOUSEBUTTONUP;drag_event.button.button=SDL_BUTTON_LEFT;
    assert(pso_input_event(&drag_input,&drag_event,268,24));
    pso_input_apply(&drag_input,ui,120);pso_begin(ui,8.7);
    pso_slider(ui,(SDL_Rect){8,8,400,32},"Drag",&dragged,0,100);pso_end(ui);
    drag_event.type=SDL_MOUSEMOTION;drag_event.motion.state=0;
    assert(pso_input_event(&drag_input,&drag_event,288,24));
    pso_input_apply(&drag_input,ui,130);pso_begin(ui,8.8);
    pso_slider(ui,(SDL_Rect){8,8,400,32},"Drag",&dragged,0,100);pso_end(ui);assert(dragged==75);
    PsoScrollView scroll;pso_scroll_view_init(&scroll);SDL_Rect content,outer={0,0,100,100},restored;pso_wheel(ui,20,20,-3);SDL_RenderSetClipRect(renderer,&outer);pso_begin(ui,9);assert(pso_scroll_view_begin(ui,&scroll,(SDL_Rect){8,8,200,80},240,&content));assert(scroll.scroll.offset==144&&content.y==8-144);pso_button(ui,(SDL_Rect){content.x,content.y+144,160,32},"Clipped row");pso_scroll_view_end(ui,&scroll);assert(SDL_RenderIsClipEnabled(renderer));SDL_RenderGetClipRect(renderer,&restored);assert(SDL_memcmp(&outer,&restored,sizeof outer)==0);pso_end(ui);
    pso_pointer(ui,20,0,true);pso_begin(ui,10);assert(pso_scroll_view_begin(ui,&scroll,(SDL_Rect){8,8,200,80},240,&content));assert(!pso_button(ui,(SDL_Rect){content.x,content.y+120,160,32},"Outside clip"));pso_scroll_view_end(ui,&scroll);pso_end(ui);
    /* The host clip must include the scrollbar before dragging it. */
    SDL_RenderSetClipRect(renderer,NULL);
    pso_pointer_button(ui,198,72,true);pso_begin(ui,11);assert(pso_scroll_view_begin(ui,&scroll,(SDL_Rect){8,8,200,80},240,&content));pso_scroll_view_end(ui,&scroll);pso_end(ui);assert(scroll.scroll.offset>144);pso_pointer_button(ui,198,72,false);SDL_RenderSetClipRect(renderer,NULL);
    PsoRangeSlider range;pso_range_slider_init(&range);int range_low=20,range_high=80;pso_pointer_button(ui,284,24,true);pso_begin(ui,12);assert(pso_range_slider(ui,(SDL_Rect){8,8,400,32},"Range",&range,&range_low,&range_high,0,100));pso_end(ui);assert(range.active_handle==1&&range_high==95);pso_pointer_button(ui,284,24,false);
    pso_focus_set(ui,0);pso_action(ui,PSO_OK);pso_action(ui,PSO_LEFT);pso_begin(ui,13);assert(pso_range_slider(ui,(SDL_Rect){8,8,400,32},"Range",&range,&range_low,&range_high,0,100));pso_end(ui);assert(range.active_handle==0&&range_low==19);
    PsoWidgetId first=pso_widget_id_from_string("first"),second=pso_widget_id_from_string("second");assert(first&&second&&first!=second);pso_focus_set(ui,0);pso_begin(ui,14);pso_next_widget_id(ui,first);pso_button(ui,(SDL_Rect){8,8,120,32},"First");pso_next_widget_id(ui,second);pso_button(ui,(SDL_Rect){200,8,120,32},"Second");pso_button(ui,(SDL_Rect){200,72,120,32},"Below");pso_end(ui);
    pso_action(ui,PSO_RIGHT);pso_begin(ui,15);assert(pso_focus_index(ui)==1);pso_next_widget_id(ui,first);pso_button(ui,(SDL_Rect){8,8,120,32},"First");pso_next_widget_id(ui,second);pso_button(ui,(SDL_Rect){200,8,120,32},"Second");pso_button(ui,(SDL_Rect){200,72,120,32},"Below");pso_end(ui);
    pso_action(ui,PSO_DOWN);pso_begin(ui,16);assert(pso_focus_index(ui)==2);pso_next_widget_id(ui,first);pso_button(ui,(SDL_Rect){8,8,120,32},"First");pso_next_widget_id(ui,second);pso_button(ui,(SDL_Rect){200,8,120,32},"Second");pso_button(ui,(SDL_Rect){200,72,120,32},"Below");pso_end(ui);
    PsoFocusScope scope;pso_focus_scope_init(&scope);pso_focus_set(ui,1);pso_begin(ui,17);pso_focus_scope_begin(ui,&scope);pso_next_widget_id(ui,first);pso_button(ui,(SDL_Rect){8,8,120,32},"First");pso_next_widget_id(ui,second);pso_button(ui,(SDL_Rect){200,8,120,32},"Second");pso_focus_scope_end(ui,&scope);pso_end(ui);assert(scope.focused_id==second);
    pso_begin(ui,18);pso_focus_scope_begin(ui,&scope);pso_next_widget_id(ui,second);pso_button(ui,(SDL_Rect){200,8,120,32},"Second");pso_focus_scope_end(ui,&scope);assert(pso_focus_index(ui)==0);pso_end(ui);
    int spin=4;pso_pointer(ui,296,14,true);pso_begin(ui,19);assert(pso_spinner(ui,(SDL_Rect){8,8,340,40},"Spin",&spin,0,9,1));pso_end(ui);assert(spin==5);bool expanded=false;pso_action(ui,PSO_OK);pso_begin(ui,20);assert(pso_collapsible(ui,(SDL_Rect){8,8,200,32},"More",&expanded));pso_end(ui);assert(expanded);
    /* Keyboard row order, including the compact numeric mode. */
    assert(pso_text_buffer_set(&input,"",NULL,NULL));
    pso_virtual_keyboard_init(&keyboard,PSO_KEYBOARD_QWERTY);pso_focus_reset(ui);
    pso_begin(ui,21);pso_action(ui,PSO_OK);pso_virtual_keyboard(ui,(SDL_Rect){8,8,300,180},&keyboard,&input,NULL,NULL);pso_end(ui);assert(!strcmp(input_storage,"1"));
    pso_action(ui,PSO_DOWN);pso_action(ui,PSO_OK);pso_begin(ui,22);pso_virtual_keyboard(ui,(SDL_Rect){8,8,300,180},&keyboard,&input,NULL,NULL);pso_end(ui);assert(!strcmp(input_storage,"1q"));
    pso_action(ui,PSO_RIGHT);pso_action(ui,PSO_OK);pso_begin(ui,23);pso_virtual_keyboard(ui,(SDL_Rect){8,8,300,180},&keyboard,&input,NULL,NULL);pso_end(ui);assert(!strcmp(input_storage,"1qw"));
    assert(pso_text_buffer_set(&input,"",NULL,NULL));
    pso_virtual_keyboard_init(&keyboard,PSO_KEYBOARD_AZERTY);pso_focus_reset(ui);
    pso_begin(ui,24);pso_action(ui,PSO_DOWN);pso_action(ui,PSO_OK);pso_virtual_keyboard(ui,(SDL_Rect){8,8,300,180},&keyboard,&input,NULL,NULL);pso_end(ui);assert(!strcmp(input_storage,"a"));
    assert(pso_text_buffer_set(&input,"",NULL,NULL));
    pso_virtual_keyboard_init(&keyboard,PSO_KEYBOARD_NUMERIC);pso_focus_reset(ui);
    pso_begin(ui,25);pso_action(ui,PSO_OK);pso_virtual_keyboard(ui,(SDL_Rect){8,8,300,180},&keyboard,&input,NULL,NULL);pso_end(ui);assert(!strcmp(input_storage,"1"));
    pso_action(ui,PSO_DOWN);pso_action(ui,PSO_OK);pso_begin(ui,26);pso_virtual_keyboard(ui,(SDL_Rect){8,8,300,180},&keyboard,&input,NULL,NULL);pso_end(ui);assert(!strcmp(input_storage,"14"));
    char transactional_storage[16]="old";PsoTextBuffer transactional;PsoVirtualKeyboardSession session;assert(pso_text_buffer_init(&transactional,transactional_storage,sizeof transactional_storage,0));pso_virtual_keyboard_session_init(&session);pso_focus_set(ui,1);pso_begin(ui,26.5);pso_button(ui,(SDL_Rect){8,8,120,32},"First");pso_button(ui,(SDL_Rect){8,48,120,32},"Second");assert(pso_virtual_keyboard_session_begin(ui,&session,&transactional,PSO_KEYBOARD_QWERTY,NULL,NULL));assert(pso_focus_index(ui)==0);pso_end(ui);pso_begin(ui,27);pso_action(ui,PSO_OK);assert(!pso_virtual_keyboard_session(ui,(SDL_Rect){8,8,300,180},&session));pso_end(ui);assert(!strcmp(transactional_storage,"old"));pso_action(ui,PSO_BACK);pso_begin(ui,28);assert(pso_virtual_keyboard_session(ui,(SDL_Rect){8,8,300,180},&session)==-1);pso_end(ui);assert(!strcmp(transactional_storage,"old"));pso_begin(ui,28.5);pso_button(ui,(SDL_Rect){8,8,120,32},"First");pso_button(ui,(SDL_Rect){8,48,120,32},"Second");pso_end(ui);assert(pso_focus_index(ui)==1);
    assert(pso_virtual_keyboard_session_begin(ui,&session,&transactional,PSO_KEYBOARD_NUMERIC,NULL,NULL));session.keyboard.selected=0;pso_begin(ui,29);pso_action(ui,PSO_OK);assert(!pso_virtual_keyboard_session(ui,(SDL_Rect){8,8,300,180},&session));pso_end(ui);assert(!strcmp(transactional_storage,"old"));session.keyboard.selected=10;pso_begin(ui,30);pso_action(ui,PSO_OK);assert(pso_virtual_keyboard_session(ui,(SDL_Rect){8,8,300,180},&session)==1);pso_end(ui);assert(!strcmp(transactional_storage,"old1"));
    PsoTextEntry password_entry;pso_text_entry_init(&password_entry,true);assert(pso_virtual_keyboard_session_begin_entry(ui,&session,&password_entry,&transactional,PSO_KEYBOARD_QWERTY,NULL,NULL));assert(session.password&&session.keyboard.layout==PSO_KEYBOARD_QWERTY);pso_virtual_keyboard_session_dispose(&session);
    assert(pso_text_entry_keyboard_layout(&entry,pso_text_validate_number)==PSO_KEYBOARD_NUMERIC);assert(pso_text_entry_keyboard_layout(&entry,NULL)==PSO_KEYBOARD_QWERTY);
    pso_focus_set(ui,0);pso_action_from(ui,PSO_OK,PSO_SOURCE_CONTROLLER);pso_begin(ui,31);assert(!pso_text_entry(ui,(SDL_Rect){8,8,280,32},"Controller field",&entry,&input));assert(pso_text_entry_take_virtual_request(&entry));assert(!pso_text_entry_take_virtual_request(&entry));pso_end(ui);
    PsoFrameMaterial fm;
    pso_get_frame_material(ui,&fm);assert(fm.style==PSO_FRAME_DOUBLE_CYAN&&fm.thickness==6&&fm.shadow_percent==0);
    pso_frame_material(ui,(PsoFrameMaterial){PSO_FRAME_DARK,99,-2,150,-1});
    pso_get_frame_material(ui,&fm);assert(fm.style==PSO_FRAME_DARK&&fm.thickness==24&&fm.shadow_depth==0&&fm.shadow_percent==100&&fm.highlight_percent==0);
    pso_begin(ui,21);
    pso_panel_styled(ui,(SDL_Rect){8,8,120,100},NULL,(PsoFrameMaterial){PSO_FRAME_SILVER,8,16,80,100});
    pso_panel_styled(ui,(SDL_Rect){140,8,120,100},NULL,(PsoFrameMaterial){PSO_FRAME_NONE,2,0,0,0});
    pso_end(ui);
    pso_get_frame_material(ui,&fm);assert(fm.style==PSO_FRAME_DARK);
    pso_frame_material_reset(ui);pso_get_frame_material(ui,&fm);assert(fm.style==PSO_FRAME_DOUBLE_CYAN&&fm.thickness==6&&fm.highlight_percent==100);
    /* Mouse motion must not steal keyboard/controller focus. */
    pso_focus_reset(ui);pso_begin(ui,30);
    pso_button(ui,(SDL_Rect){8,8,120,32},"First");pso_button(ui,(SDL_Rect){160,8,120,32},"Second");pso_end(ui);
    pso_pointer(ui,180,20,false);pso_begin(ui,31);
    assert(!pso_button(ui,(SDL_Rect){8,8,120,32},"First"));assert(!pso_button(ui,(SDL_Rect){160,8,120,32},"Second"));pso_end(ui);assert(pso_focus_index(ui)==0);
    pso_pointer(ui,180,20,true);pso_begin(ui,32);
    assert(!pso_button(ui,(SDL_Rect){8,8,120,32},"First"));assert(pso_button(ui,(SDL_Rect){160,8,120,32},"Second"));pso_end(ui);assert(pso_focus_index(ui)==1);
    SDL_RenderSetClipRect(renderer,&outer);pso_begin(ui,33);
    pso_text_wrapped(ui,(SDL_Rect){12,12,70,80},"A very long word: abcdefghijklmnopqrstuvwxyz",12,4);
    SDL_RenderGetClipRect(renderer,&restored);assert(SDL_RenderIsClipEnabled(renderer));assert(SDL_memcmp(&outer,&restored,sizeof outer)==0);pso_end(ui);
    SDL_RenderSetClipRect(renderer,NULL);
    /* Stable focus must not jump back when a previously removed control returns. */
    PsoWidgetId kept=pso_widget_id_from_string("kept"), gone=pso_widget_id_from_string("gone");
    pso_focus_set(ui,1);pso_begin(ui,34);
    pso_next_widget_id(ui,kept);pso_button(ui,(SDL_Rect){8,8,160,40},"Kept");
    pso_next_widget_id(ui,gone);pso_button(ui,(SDL_Rect){8,52,160,40},"Gone");pso_end(ui);
    pso_begin(ui,35);pso_next_widget_id(ui,kept);pso_button(ui,(SDL_Rect){8,8,160,40},"Kept");pso_end(ui);assert(pso_focus_index(ui)==0);
    pso_begin(ui,36);pso_next_widget_id(ui,kept);pso_button(ui,(SDL_Rect){8,8,160,40},"Kept");
    pso_next_widget_id(ui,gone);pso_button(ui,(SDL_Rect){8,52,160,40},"Gone");pso_end(ui);assert(pso_focus_index(ui)==0);
    /* A capture cannot silently transfer to a different stable widget ID. */
    int capture_a=0,capture_b=0;
    pso_focus_set(ui,0);pso_pointer_button(ui,248,24,true);pso_begin(ui,37);
    pso_next_widget_id(ui,kept);pso_slider(ui,(SDL_Rect){8,8,400,32},"First",&capture_a,0,100);pso_end(ui);assert(capture_a>0);
    pso_pointer_button(ui,288,24,true);pso_begin(ui,38);
    pso_next_widget_id(ui,gone);pso_slider(ui,(SDL_Rect){8,8,400,32},"Replacement",&capture_b,0,100);pso_end(ui);assert(capture_b==0);
    pso_pointer_button(ui,288,24,false);
    /* Host-supplied SDL clipping also prevents clicks outside visible content. */
    SDL_Rect host_clip={0,0,60,60};SDL_RenderSetClipRect(renderer,&host_clip);
    pso_focus_set(ui,0);pso_pointer(ui,110,24,true);pso_begin(ui,39);
    assert(!pso_button(ui,(SDL_Rect){8,8,200,40},"Clipped"));pso_end(ui);
    SDL_RenderSetClipRect(renderer,NULL);
    pso_destroy(ui);SDL_DestroyRenderer(renderer);SDL_FreeSurface(surface);SDL_Quit();return 0;
}
