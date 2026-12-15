#ifndef EVENTS_H
#define EVENTS_H

#include <SDL2/SDL.h>
#include <stdbool.h>

void start_calculation(void);
void menu_action(int action);
void handle_click(SDL_Event* e);
void handle_event(SDL_Event* e, bool* quit);

#endif
