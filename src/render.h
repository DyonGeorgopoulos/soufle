#ifndef RENDER_H
#define RENDER_H

#include "common.h"
#include <SDL3/SDL.h>
#include <stdbool.h>

#include "sokol_gfx.h"
#include "sokol_gp.h"

#ifdef __cplusplus
extern "C" {
#endif

void imgui_begin_frame();
bool renderer_init(void *appstate);
void renderer_shutdown(void *appstate);
void renderer_begin_frame(void *appstate);
void renderer_end_frame(void *appstate);
void renderer_resize(void *appstate, int width, int height);
sg_swapchain get_swapchain(AppState *state);

#ifdef __cplusplus
}
#endif

#endif // RENDER_H
