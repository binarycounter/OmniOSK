#include "render_sdlrenderer.h"

#include "diagnostics.h"
#include "imgui_bridge.h"

extern "C" int omni_render_sdlrenderer(SDL_Renderer *renderer, OmniRuntime *runtime)
{
    SDL_Texture *target;
    int logical_width = 0;
    int logical_height = 0;
    if (renderer == nullptr) {
        return 0;
    }
    target = SDL_GetRenderTarget(renderer);
    if (target != nullptr) {
        omni_diag_once(16, OMNI_LOG_DEBUG, "texture render target active; skipping OSK for this present");
        return 0;
    }
    if (!omni_imgui_renderer_begin(renderer, runtime)) {
        if (runtime->model.active && !omni_imgui_other_target_active(1)) {
            omni_runtime_disable(runtime, "SDL Renderer presentation initialization");
        }
        return 0;
    }
    // The overlay is laid out in window coordinates. With a logical size set, SDL would
    // scale it a second time and move it into the letterbox.
    SDL_RenderGetLogicalSize(renderer, &logical_width, &logical_height);
    if (logical_width > 0 && logical_height > 0) {
        SDL_RenderSetLogicalSize(renderer, 0, 0);
    }
    omni_imgui_renderer_draw(runtime, renderer);
    omni_imgui_renderer_end();
    if (logical_width > 0 && logical_height > 0) {
        SDL_RenderSetLogicalSize(renderer, logical_width, logical_height);
    }
    return 1;
}

extern "C" void omni_render_sdlrenderer_shutdown(void)
{
    omni_imgui_renderer_shutdown();
}
