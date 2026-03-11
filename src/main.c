#include "window.h"
#include <SDL3/SDL.h>
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_keycode.h>
#include <SDL3/SDL_main.h>
#include <stdbool.h>
#include <stdio.h>

#include "render.h"

#define CIMGUI_DEFINE_ENUMS_AND_STRUCTS
#include "cimgui.h"
#include "cimgui_impl.h"

#include "common.h"
#include "shader.glsl.h"

#define WINDOW_WIDTH 1280
#define WINDOW_HEIGHT 720
#define WINDOW_TITLE "Soufle"
#define TARGET_FPS 240
#define TARGET_FRAME_TIME (1000 / TARGET_FPS)

void app_wait_for_next_frame(void *appstate) {
  AppState *state = (AppState *)appstate;
  Uint64 frame_time = SDL_GetTicks() - state->current_tick;
  if (frame_time < TARGET_FRAME_TIME)
    SDL_Delay(TARGET_FRAME_TIME - frame_time);
}

SDL_AppResult SDL_AppInit(void **appstate, int argc, char *argv[]) {
  (void)argc;
  (void)argv;

  AppState *state = SDL_calloc(1, sizeof(AppState));
  *appstate = state;

  printf("Starting %s...\n", WINDOW_TITLE);

  if (!window_init(state, WINDOW_TITLE, WINDOW_WIDTH, WINDOW_HEIGHT)) {
    fprintf(stderr, "Failed to initialize window\n");
    return -1;
  }

  igCreateContext(NULL);
  ImGuiIO *ioptr = igGetIO_Nil();
  ioptr->ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
  ioptr->ConfigFlags |= ImGuiViewportFlags_OwnedByApp;

  if (!renderer_init(state)) {
    fprintf(stderr, "Failed to initialize renderer\n");
    window_shutdown(state->window);
    return -1;
  }

  // Create custom shader pipeline
  sg_shader shd = sg_make_shader(sgp_program_shader_desc(sg_query_backend()));
  if (sg_query_shader_state(shd) != SG_RESOURCESTATE_VALID) {
    fprintf(stderr, "Failed to make custom shader\n");
    return -1;
  }
  sgp_pipeline_desc pip_desc = {0};
  pip_desc.shader = shd;
  pip_desc.has_vs_color = true;
  pip_desc.blend_mode = SGP_BLENDMODE_BLEND;
  state->red_pipeline = sgp_make_pipeline(&pip_desc);

  printf("Application initialized successfully\n");

  state->current_tick = SDL_GetTicks();
  state->last_tick = state->current_tick;
  return 0;
}

SDL_AppResult SDL_AppIterate(void *appstate) {
  AppState *state = (AppState *)appstate;
  state->last_tick = state->current_tick;
  state->current_tick = SDL_GetTicks();
  state->delta_time = (state->current_tick - state->last_tick) / 1000.0f;

  imgui_begin_frame();

  int width = state->width;
  int height = state->height;
  renderer_begin_frame(state);

  sg_pass pass = {.swapchain = get_swapchain(state)};
  sg_begin_pass(&pass);
  sgp_begin(width, height);
  sgp_project(0, (float)width, 0, (float)height);

  // Clear to black
  sgp_set_color(0.0f, 0.0f, 0.0f, 1.0f);
  sgp_clear();

  // Draw a red square in the center using custom shader
  float sq_size = 100.0f;
  float sq_x = (width - sq_size) / 2.0f;
  float sq_y = (height - sq_size) / 2.0f;
  sgp_set_color(1.0f, 1.0f, 1.0f, 1.0f);
  sgp_draw_filled_rect(sq_x, sq_y, sq_size, sq_size);
  sgp_reset_pipeline();

  // ImGui demo window
  igShowDemoWindow(NULL);

  sgp_flush();
  sgp_end();

  igRender();
  ImGui_ImplOpenGL3_RenderDrawData(igGetDrawData());

  sg_end_pass();
  sg_commit();
  renderer_end_frame(state);

  app_wait_for_next_frame(appstate);
  return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppEvent(void *appstate, SDL_Event *event) {
  AppState *state = (AppState *)appstate;
  ImGui_ImplSDL3_ProcessEvent(event);

  if (event->type == SDL_EVENT_QUIT) {
    return SDL_APP_SUCCESS;
  }
  if (event->type == SDL_EVENT_WINDOW_RESIZED) {
    state->width = event->window.data1;
    state->height = event->window.data2;
  }

  if (event->type == SDL_EVENT_KEY_DOWN) {
    switch (event->key.key) {
    case SDLK_ESCAPE:
      return SDL_APP_SUCCESS;
    default:
      return SDL_APP_CONTINUE;
    }
  }
  return SDL_APP_CONTINUE;
}

void SDL_AppQuit(void *appstate, SDL_AppResult result) {
  (void)result;
  AppState *state = (AppState *)appstate;
  printf("Shutting down application...\n");
  renderer_shutdown(state);
  window_shutdown(state->window);
  printf("Application shut down successfully\n");
}
