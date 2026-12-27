#include "render_sdlrenderer.h"

#include "diagnostics.h"
#include "imgui_bridge.h"

#include <cmath>

static bool matches_pixels(const SDL_Rect &logical, const SDL_Rect &pixels, float sx, float sy)
{
    return std::floor((double)logical.x * sx) == pixels.x &&
           std::floor((double)logical.y * sy) == pixels.y &&
           std::floor((double)logical.w * sx) == pixels.w &&
           std::floor((double)logical.h * sy) == pixels.h;
}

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
    // Draw in window coordinates without inheriting the game's logical scale.
    SDL_Rect viewport, clip, pixel_viewport, pixel_clip;
    float scale_x, scale_y;
    const bool clip_enabled = SDL_RenderIsClipEnabled(renderer) == SDL_TRUE;
    SDL_RenderGetLogicalSize(renderer, &logical_width, &logical_height);
    SDL_RenderGetScale(renderer, &scale_x, &scale_y);
    SDL_RenderGetViewport(renderer, &viewport);
    SDL_RenderGetClipRect(renderer, &clip);
    // SDL rounds the scaled getters to integers. Save the actual pixel
    // rectangles too, especially for fractional letterbox scales.
    SDL_RenderSetScale(renderer, 1.0f, 1.0f);
    SDL_RenderGetViewport(renderer, &pixel_viewport);
    SDL_RenderGetClipRect(renderer, &pixel_clip);
    const bool logical = logical_width > 0 && logical_height > 0;
    if (logical) {
        SDL_RenderSetLogicalSize(renderer, 0, 0);
    }
    SDL_RenderSetScale(renderer, 1.0f, 1.0f);
    omni_imgui_renderer_draw(runtime, renderer);
    omni_imgui_renderer_end();
    if (logical) {
        SDL_RenderSetLogicalSize(renderer, logical_width, logical_height);
    }
    SDL_RenderSetScale(renderer, 1.0f, 1.0f);
    SDL_RenderSetViewport(renderer, &pixel_viewport);
    SDL_RenderSetClipRect(renderer, clip_enabled ? &pixel_clip : nullptr);
    SDL_RenderSetScale(renderer, scale_x, scale_y);
    // Preserve fractional coordinates when representable by the scaled API.
    if (matches_pixels(viewport, pixel_viewport, scale_x, scale_y)) {
        SDL_RenderSetViewport(renderer, &viewport);
    }
    if (clip_enabled && matches_pixels(clip, pixel_clip, scale_x, scale_y)) {
        SDL_RenderSetClipRect(renderer, &clip);
    }
    return 1;
}

extern "C" void omni_render_sdlrenderer_shutdown(void)
{
    omni_imgui_renderer_shutdown();
}
