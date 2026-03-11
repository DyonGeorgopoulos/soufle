#ifndef COMMON_H
#define COMMON_H

#include <SDL3/SDL.h>
#include "sokol_gfx.h"
#include "sokol_gp.h"

#define CIMGUI_DEFINE_ENUMS_AND_STRUCTS
#include "cimgui.h"
#include "cimgui_impl.h"

typedef struct AppState {
  SDL_Window *window;
  int width, height;
  const char *title;
  float last_tick;
  float current_tick;
  float delta_time;
  sg_pipeline red_pipeline;
} AppState;

#endif
