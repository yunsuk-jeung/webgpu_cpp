/**
 * This is an extension of SDL3 for WebGPU, abstracting away the details of
 * OS-specific operations.
 *
 * This file is part of the "Learn WebGPU for C++" book.
 *   https://eliemichel.github.io/LearnWebGPU
 *
 * Most of this code comes from the wgpu-native triangle example:
 *   https://github.com/gfx-rs/wgpu-native/blob/master/examples/triangle/main.c
 *
 * MIT License
 * Copyright (c) 2022-2024 Elie Michel and the wgpu-native authors
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */

#include "wgpu_sdl3.h"

#if defined(SDL_PLATFORM_WIN32)
#include <windows.h>
#endif
#if defined(__EMSCRIPTEN__)
#include <emscripten.h>
#endif

#include <webgpu/webgpu.h>
#include <SDL3/SDL.h>

WGPUSurface SDL_GetWGPUSurface(WGPUInstance instance, SDL_Window* window) {
#if defined(SDL_PLATFORM_MACOS) || defined(SDL_PLATFORM_IOS)
  return SDL_GetWGPUSurface_Apple(instance, window);

#elif defined(SDL_PLATFORM_LINUX)
  SDL_PropertiesID props = SDL_GetWindowProperties(window);
  if (SDL_strcmp(SDL_GetCurrentVideoDriver(), "x11") == 0) {
    void*    x11_display = SDL_GetPointerProperty(props,
                                               SDL_PROP_WINDOW_X11_DISPLAY_POINTER,
                                               NULL);
    uint64_t x11_window  = SDL_GetNumberProperty(props,
                                                SDL_PROP_WINDOW_X11_WINDOW_NUMBER,
                                                0);
    if (!x11_display || !x11_window)
      return NULL;

    WGPUSurfaceSourceXlibWindow fromXlibWindow;
    fromXlibWindow.chain.sType = WGPUSType_SurfaceSourceXlibWindow;
    fromXlibWindow.chain.next  = NULL;
    fromXlibWindow.display     = x11_display;
    fromXlibWindow.window      = x11_window;

    WGPUSurfaceDescriptor surfaceDescriptor;
    surfaceDescriptor.nextInChain = &fromXlibWindow.chain;
    surfaceDescriptor.label       = (WGPUStringView){NULL, WGPU_STRLEN};

    return wgpuInstanceCreateSurface(instance, &surfaceDescriptor);
  }
  else if (SDL_strcmp(SDL_GetCurrentVideoDriver(), "wayland") == 0) {
    void*
      wayland_display = SDL_GetPointerProperty(props,
                                               SDL_PROP_WINDOW_WAYLAND_DISPLAY_POINTER,
                                               NULL);
    void*
      wayland_surface = SDL_GetPointerProperty(props,
                                               SDL_PROP_WINDOW_WAYLAND_SURFACE_POINTER,
                                               NULL);
    if (!wayland_display || !wayland_surface)
      return NULL;

    WGPUSurfaceSourceWaylandSurface fromWaylandSurface;
    fromWaylandSurface.chain.sType = WGPUSType_SurfaceSourceWaylandSurface;
    fromWaylandSurface.chain.next  = NULL;
    fromWaylandSurface
      .display                 = SDL_GetPointerProperty(props,
                                        SDL_PROP_WINDOW_WAYLAND_DISPLAY_POINTER,
                                        NULL);
    fromWaylandSurface.surface = wayland_surface;

    WGPUSurfaceDescriptor surfaceDescriptor;
    surfaceDescriptor.nextInChain = &fromWaylandSurface.chain;
    surfaceDescriptor.label       = (WGPUStringView){NULL, WGPU_STRLEN};

    return wgpuInstanceCreateSurface(instance, &surfaceDescriptor);
  }
#elif defined(SDL_PLATFORM_WIN32)
  SDL_PropertiesID props = SDL_GetWindowProperties(window);
  {
    HWND hwnd = (HWND)SDL_GetPointerProperty(props,
                                             SDL_PROP_WINDOW_WIN32_HWND_POINTER,
                                             NULL);
    if (!hwnd)
      return NULL;
    HINSTANCE hinstance = GetModuleHandle(NULL);

    WGPUSurfaceSourceWindowsHWND fromWindowsHWND;
    fromWindowsHWND.chain.sType = WGPUSType_SurfaceSourceWindowsHWND;
    fromWindowsHWND.chain.next  = NULL;
    fromWindowsHWND.hinstance   = hinstance;
    fromWindowsHWND.hwnd        = hwnd;

    WGPUSurfaceDescriptor surfaceDescriptor;
    surfaceDescriptor.nextInChain = &fromWindowsHWND.chain;
    surfaceDescriptor.label       = (WGPUStringView){NULL, WGPU_STRLEN};

    return wgpuInstanceCreateSurface(instance, &surfaceDescriptor);
  }
#elif defined(__EMSCRIPTEN__)
  (void)window;
  {
    WGPUEmscriptenSurfaceSourceCanvasHTMLSelector fromCanvasHTMLSelector;

    static const char* canvas = "canvas";
    fromCanvasHTMLSelector.chain
      .sType = WGPUSType_EmscriptenSurfaceSourceCanvasHTMLSelector;
    fromCanvasHTMLSelector.chain.next = NULL;

    WGPUStringView view             = {.data = canvas, .length = strlen(canvas)};
    fromCanvasHTMLSelector.selector = view;

    WGPUSurfaceDescriptor surface_desc;
    surface_desc.nextInChain = &fromCanvasHTMLSelector.chain;

    WGPUStringView descriptorLabel = {.data = NULL, .length = strlen(NULL)};
    surface_desc.label             = descriptorLabel;
    return wgpuInstanceCreateSurface(instance, &surface_desc);
  }
#else
  //TODO: See SDL_syswm.h for other possible enum values!
#error "Unsupported WGPU_TARGET"
#endif
}
