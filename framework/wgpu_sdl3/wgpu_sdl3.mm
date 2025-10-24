
#include "wgpu_sdl3.h"

#if defined(SDL_PLATFORM_MACOS)
#include <Cocoa/Cocoa.h>
#include <Foundation/Foundation.h>
#include <QuartzCore/CAMetalLayer.h>
#elif defined(SDL_PLATFORM_IOS)
#include <UIKit/UIKit.h>
#include <Foundation/Foundation.h>
#include <QuartzCore/CAMetalLayer.h>
#include <Metal/Metal.h>
#endif

#include <webgpu/webgpu.h>

WGPUSurface SDL_GetWGPUSurface_Apple(WGPUInstance instance, SDL_Window* window) {
    SDL_PropertiesID props = SDL_GetWindowProperties(window);
#if defined(SDL_PLATFORM_MACOS) 

    id metal_layer = nil;
    NSWindow* ns_window = (__bridge NSWindow*)
        SDL_GetPointerProperty(props, SDL_PROP_WINDOW_COCOA_WINDOW_POINTER, NULL);

    if (!ns_window) return nil;

    [ns_window.contentView setWantsLayer:YES];
    metal_layer = [CAMetalLayer layer];
    [ns_window.contentView setLayer:metal_layer];

    WGPUSurfaceSourceMetalLayer fromMetalLayer = {};
    fromMetalLayer.chain.sType = WGPUSType_SurfaceSourceMetalLayer;
    fromMetalLayer.chain.next  = NULL;
    fromMetalLayer.layer       = metal_layer;

    WGPUSurfaceDescriptor surfaceDescriptor = {};
    surfaceDescriptor.nextInChain = &fromMetalLayer.chain;
    surfaceDescriptor.label       = (WGPUStringView){ nullptr, 0 };
    return wgpuInstanceCreateSurface(instance, &surfaceDescriptor);
#elif defined(SDL_PLATFORM_IOS)

    UIWindow* ui_window = (__bridge UIWindow*)
      SDL_GetPointerProperty(props, SDL_PROP_WINDOW_UIKIT_WINDOW_POINTER, NULL);
    if (!uiwindow)
      return NULL;

    UIView*       ui_view     = ui_window.rootViewController.view;
    CAMetalLayer* metal_layer = [CAMetalLayer new];
    metal_layer.opaque        = true;
    metal_layer.frame         = ui_view.frame;
    metal_layer.drawableSize  = ui_view.frame.size;

    [ui_view.layer addSublayer:metal_layer];

    WGPUSurfaceSourceMetalLayer fromMetalLayer;
    fromMetalLayer.chain.sType = WGPUSType_SurfaceSourceMetalLayer;
    fromMetalLayer.chain.next  = NULL;
    fromMetalLayer.layer       = metal_layer;

    WGPUSurfaceDescriptor surfaceDescriptor;
    surfaceDescriptor.nextInChain = &fromMetalLayer.chain;
    surfaceDescriptor.label       = (WGPUStringView){NULL, WGPU_STRLEN};

    return wgpuInstanceCreateSurface(instance, &surfaceDescriptor);
#endif
  }