#include "../fixture.h"

#include <SDL.h>

#include <stdio.h>

static int state_restored(SDL_Renderer *renderer, SDL_Rect expected_viewport,
                          SDL_Rect expected_clip, SDL_Rect expected_pixels,
                          float expected_sx, float expected_sy, int logical_size)
{
    SDL_Rect viewport;
    SDL_Rect clip;
    Uint8 red;
    Uint8 green;
    Uint8 blue;
    Uint8 alpha;
    SDL_BlendMode blend;
    int logical_width, logical_height;
    float scale_x, scale_y;
    SDL_RenderGetViewport(renderer, &viewport);
    SDL_RenderGetClipRect(renderer, &clip);
    SDL_GetRenderDrawColor(renderer, &red, &green, &blue, &alpha);
    SDL_GetRenderDrawBlendMode(renderer, &blend);
    SDL_RenderGetLogicalSize(renderer, &logical_width, &logical_height);
    SDL_RenderGetScale(renderer, &scale_x, &scale_y);
    const SDL_Rect logical_viewport = viewport;
    SDL_RenderSetScale(renderer, 1.0f, 1.0f);
    SDL_RenderGetViewport(renderer, &viewport);
    SDL_RenderSetScale(renderer, scale_x, scale_y);
    return SDL_RectEquals(&viewport, &expected_pixels) &&
           SDL_RectEquals(&logical_viewport, &expected_viewport) && SDL_RectEquals(&clip, &expected_clip) &&
           SDL_RenderIsClipEnabled(renderer) &&
           logical_width == (logical_size ? 480 : 0) && logical_height == (logical_size ? 320 : 0) &&
           scale_x == expected_sx && scale_y == expected_sy &&
           red == 12 && green == 34 && blue == 56 &&
           alpha == 255 && blend == SDL_BLENDMODE_ADD;
}

int main(int argc, char **argv)
{
    FixtureOptions options;
    SDL_Window *window;
    SDL_Renderer *renderer;
    SDL_Event event;
    Uint32 start;
    int width = 0;
    int height = 0;
    int resized = 0;
    int quit = 0;
    int present_count = 0;
    int x = 0;
    int direction = 1;
    FixtureMonitor monitor;
    if (fixture_parse_options(argc, argv, &options) != 0) {
        fprintf(stderr, "usage: %s [--trace PATH] [--events SCRIPT] [--duration-ms N] [--screenshot PATH] [--text-y Y] [--text-early] [--text-stop] [--text-repeat] [--logical-size|--letterbox]\n", argv[0]);
        return 2;
    }
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS) != 0) {
        fprintf(stderr, "renderer: SDL_Init failed: %s\n", SDL_GetError());
        return 77;
    }
    window = SDL_CreateWindow(fixture_window_title("Omni OSK SDL Renderer sample"), SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                              960, 540, SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE);
    if (window == NULL) {
        fprintf(stderr, "renderer: window unavailable: %s\n", SDL_GetError());
        SDL_Quit();
        return 77;
    }
    if (options.text_early && options.text_y >= 0) {
        const SDL_Rect field = {20, options.text_y, 200, 30};
        SDL_SetTextInputRect(&field);
        SDL_StartTextInput();
    }
    renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (renderer == NULL) {
        renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);
    }
    if (renderer == NULL) {
        fprintf(stderr, "renderer: renderer unavailable: %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 77;
    }
    if (options.logical_size && SDL_RenderSetLogicalSize(renderer, 480, 320) != 0) {
        return 1;
    }
    fixture_monitor_init(&monitor, window, "renderer", options.events);
    fixture_push_script(options.events);
    start = SDL_GetTicks();
    while (options.duration_ms == 0 || SDL_GetTicks() - start < options.duration_ms) {
        SDL_Rect viewport;
        SDL_Rect clip;
        while (SDL_PollEvent(&event) != 0) {
            fixture_log_event(options.trace, &event);
            fixture_monitor_event(&monitor, &event);
            if (event.type == SDL_QUIT) {
                quit = 1;
            }
        }
        if (quit) {
            break;
        }
        if (!resized && options.duration_ms > 0 && SDL_GetTicks() - start > options.duration_ms / 2) {
            SDL_SetWindowSize(window, 800, 450);
            resized = 1;
        }
        SDL_GetRendererOutputSize(renderer, &width, &height);
        x += direction * 3;
        if (x <= 0 || x >= width - 100) {
            direction = -direction;
        }
        if (options.logical_size == 1) {
            SDL_RenderSetScale(renderer, 1.25f, 0.75f);
            viewport = (SDL_Rect){4, 8, 320, 280};
            clip = (SDL_Rect){8, 12, 300, 240};
        } else if (options.logical_size == 2) {
            SDL_RenderGetViewport(renderer, &viewport);
            clip = (SDL_Rect){8, 12, 300, 240};
        } else {
            viewport = (SDL_Rect){3, 5, width - 6, height - 8};
            clip = (SDL_Rect){7, 9, width - 14, height - 16};
        }
        if (options.logical_size != 2) {
            SDL_RenderSetViewport(renderer, &viewport);
        }
        SDL_RenderSetClipRect(renderer, &clip);
        SDL_SetRenderDrawColor(renderer, 12, 34, 56, 255);
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_ADD);
        SDL_RenderClear(renderer);
        SDL_SetRenderDrawColor(renderer, 60, 145, 220, 255);
        SDL_Rect rectangle = {x, height / 2 - 50, 100, 100};
        SDL_RenderFillRect(renderer, &rectangle);
        if (options.logical_size != 2) {
            SDL_RenderSetViewport(renderer, &viewport);
        }
        SDL_RenderSetClipRect(renderer, &clip);
        SDL_SetRenderDrawColor(renderer, 12, 34, 56, 255);
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_ADD);
        SDL_RenderGetViewport(renderer, &viewport);
        SDL_RenderGetClipRect(renderer, &clip);
        SDL_Rect pixel_viewport;
        float scale_x, scale_y;
        SDL_RenderGetScale(renderer, &scale_x, &scale_y);
        SDL_RenderSetScale(renderer, 1.0f, 1.0f);
        SDL_RenderGetViewport(renderer, &pixel_viewport);
        SDL_RenderSetScale(renderer, scale_x, scale_y);
        SDL_RenderPresent(renderer);
        fixture_log_sentinel(options.trace, SDL_GetRenderTarget(renderer) != NULL ? 1U : 0U,
                             (unsigned int)(viewport.w > 0 && viewport.h > 0));
        fixture_log_frame(options.trace, ++present_count, width, height);
        const int restored = state_restored(renderer, viewport, clip, pixel_viewport,
                                             scale_x, scale_y, options.logical_size);
        fixture_log_state(options.trace, "renderer", restored);
        if (!restored && options.logical_size) {
            fprintf(stderr, "renderer state not restored\n");
            return 1;
        }
        if (present_count == 1 && options.text_y >= 0 && !options.text_early) {
            const SDL_Rect field = {20, options.text_y, 200, 30};
            SDL_SetTextInputRect(&field);
            SDL_StartTextInput();
        }
        if (present_count == 2 && options.text_stop) {
            SDL_StopTextInput();
        }
        if (present_count == 2 && options.text_repeat) {
            fixture_push_script("toggle");
        }
        if (present_count == 3 && options.text_repeat) {
            SDL_StartTextInput();
        }
        SDL_Delay(8);
    }
    if (options.screenshot != NULL) {
        SDL_RenderSetLogicalSize(renderer, 0, 0);
        SDL_RenderSetScale(renderer, 1.0f, 1.0f);
        SDL_RenderSetViewport(renderer, NULL);
        SDL_RenderSetClipRect(renderer, NULL);
    }
    if (options.screenshot != NULL && (width == 0 || height == 0 || fixture_write_renderer_screenshot(options.screenshot, renderer, width, height) != 0)) {
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }
    fixture_monitor_summary(&monitor);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
