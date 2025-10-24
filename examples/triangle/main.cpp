#include <cstdio>
#include <SDL3/SDL.h>
#include <webgpu/webgpu.h>

#include "wgpu_sdl3.h"

//static void onDeviceLost(WGPUDevice,
//                         WGPUDeviceLostReason reason,
//                         const char*          msg,
//                         void*) {
//  std::fprintf(stderr, "[DeviceLost] reason=%d msg=%s\n", reason, msg ? msg : "");
//}
//static void onUncapturedError(WGPUDevice, WGPUErrorType type, const char* msg, void*) {
//  std::fprintf(stderr, "[WGPUError] type=%d msg=%s\n", type, msg ? msg : "");
//}

int main(int, char**) {
  //SDL Init
  SDL_Init(SDL_INIT_VIDEO);
  SDL_Window* window = SDL_CreateWindow("WebGPU Modern Clear",
                                        800,
                                        600,
                                        SDL_WINDOW_RESIZABLE);

  //Instance
  WGPUInstance instance = wgpuCreateInstance(nullptr);

  //Surface (canvas="#canvas"는 Emscripten 기본 캔버스)
  WGPUSurface surface = SDL_GetWGPUSurface(instance, window);

  ////Adapter
  //WGPUAdapter adapter = nullptr;
  //{
  //  struct Ctx {
  //    WGPUAdapter adapter;
  //    bool        done;
  //  } ctx{};
  //  auto callback =
  //    [](WGPURequestAdapterStatus status, WGPUAdapter adapter, const char*, void* ud) {
  //      auto* c = (Ctx*)ud;
  //      if (status == WGPURequestAdapterStatus_Success)
  //        c->adapter = adapter;
  //      c->done = true;
  //    };
  //  WGPURequestAdapterOptions opts{};
  //  opts.compatibleSurface = surface;
  //  wgpuInstanceRequestAdapter(instance, &opts, callback, &ctx);
  //  while (!ctx.done) SDL_Delay(1);
  //  adapter = ctx.adapter;
  //}

  ////Device + Queue
  //WGPUDevice device = nullptr;
  //WGPUQueue  queue  = nullptr;
  //{
  //  struct Ctx {
  //    WGPUDevice device;
  //    bool       done;
  //  } ctx{};
  //  auto callback =
  //    [](WGPURequestDeviceStatus status, WGPUDevice device, const char*, void* ud) {
  //      auto* c = (Ctx*)ud;
  //      if (status == WGPURequestDeviceStatus_Success)
  //        c->device = device;
  //      c->done = true;
  //    };
  //  WGPUDeviceDescriptor devDesc{};
  //  wgpuAdapterRequestDevice(adapter, &devDesc, callback, &ctx);
  //  while (!ctx.done) SDL_Delay(1);
  //  device = ctx.device;
  //  queue  = wgpuDeviceGetQueue(device);
  //  wgpuDeviceSetDeviceLostCallback(device, onDeviceLost, nullptr);
  //  wgpuDeviceSetUncapturedErrorCallback(device, onUncapturedError, nullptr);
  //}

  //Surface Configuration
  uint32_t width = 800, height = 600;
  SDL_GetWindowSize(window, (int*)&width, (int*)&height);

  //WGPUTextureFormat format           = wgpuSurfaceGetPreferredFormat(surface, adapter);
  //auto              configureSurface = [&](uint32_t w, uint32_t h) {
  //  WGPUSurfaceConfiguration cfg{};
  //  cfg.device      = device;
  //  cfg.format      = format;
  //  cfg.usage       = WGPUTextureUsage_RenderAttachment;
  //  cfg.width       = w;
  //  cfg.height      = h;
  //  cfg.presentMode = WGPUPresentMode_Fifo;
  //  wgpuSurfaceConfigure(surface, &cfg);
  //};
  //configureSurface(width, height);

  bool running = true;
  while (running) {
    //SDL Event
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
      if (e.type == SDL_EVENT_QUIT)
        running = false;
      if (e.type == SDL_EVENT_WINDOW_RESIZED) {
        int w, h;
        SDL_GetWindowSize(window, &w, &h);
        //configureSurface(w, h);
      }
    }

    //WebGPU Acquire → Clear → Present (최신 방식)
    WGPUSurfaceTexture st{};
    wgpuSurfaceGetCurrentTexture(surface, &st);
    //if (st.status != WGPUSurfaceGetCurrentTextureStatus_Success) {
    //  continue;
    //}

    //WGPUTextureView view = wgpuTextureCreateView(st.texture, nullptr);

    //WGPUCommandEncoder enc = wgpuDeviceCreateCommandEncoder(device, nullptr);

    //WGPURenderPassColorAttachment color{};
    //color.view       = view;
    //color.loadOp     = WGPULoadOp_Clear;
    //color.storeOp    = WGPUStoreOp_Store;
    //color.clearValue = {0.05f, 0.05f, 0.08f, 1.0f};  //약한 블랙

    //WGPURenderPassDescriptor rpDesc{};
    //rpDesc.colorAttachmentCount = 1;
    //rpDesc.colorAttachments     = &color;

    //WGPURenderPassEncoder pass = wgpuCommandEncoderBeginRenderPass(enc, &rpDesc);
    //wgpuRenderPassEncoderEnd(pass);

    //WGPUCommandBuffer cmd = wgpuCommandEncoderFinish(enc, nullptr);
    //wgpuQueueSubmit(queue, 1, &cmd);

    //wgpuSurfacePresent(surface);

    //wgpuRenderPassEncoderRelease(pass);
    //wgpuCommandEncoderRelease(enc);
    //wgpuCommandBufferRelease(cmd);
    //wgpuTextureViewRelease(view);
    //wgpuTextureRelease(st.texture);
  }

  return 0;
}
