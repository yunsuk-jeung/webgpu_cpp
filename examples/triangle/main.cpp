#include <iostream>

#include <SDL3/SDL.h>
#if defined(__EMSCRIPTEN__)
#include <emscripten/emscripten.h>
#endif
#include <dawn/webgpu_cpp_print.h>
#include <webgpu/webgpu_cpp.h>

#include "wgpu_sdl3.h"

//wgpu objects
wgpu::Instance instance{nullptr};
wgpu::Adapter  adapter{nullptr};
wgpu::Device   device{nullptr};

wgpu::Surface       surface{nullptr};
wgpu::TextureFormat format;

wgpu::RenderPipeline pipeline;

const uint32_t kWidth  = 512;
const uint32_t kHeight = 512;

const char shaderCode[] = R"(
    @vertex fn vertexMain(@builtin(vertex_index) i : u32) ->
      @builtin(position) vec4f {
        const pos = array(vec2f(0, 1), vec2f(-1, -1), vec2f(1, -1));
        return vec4f(pos[i], 0, 1);
    }
    @fragment fn fragmentMain() -> @location(0) vec4f {
        return vec4f(1, 0, 0, 1);
    }
)";

void Render() {
  wgpu::SurfaceTexture surfaceTexture;
  surface.GetCurrentTexture(&surfaceTexture);

  wgpu::RenderPassColorAttachment attachment{.view = surfaceTexture.texture.CreateView(),
                                             .loadOp  = wgpu::LoadOp::Clear,
                                             .storeOp = wgpu::StoreOp::Store};

  wgpu::RenderPassDescriptor renderpass{.colorAttachmentCount = 1,
                                        .colorAttachments     = &attachment};

  wgpu::CommandEncoder    encoder = device.CreateCommandEncoder();
  wgpu::RenderPassEncoder pass    = encoder.BeginRenderPass(&renderpass);
  pass.SetPipeline(pipeline);
  pass.Draw(3);
  pass.End();
  wgpu::CommandBuffer commands = encoder.Finish();
  device.GetQueue().Submit(1, &commands);
}
int main(int, char**) {
  //Instance
  static const auto        kTimedWaitAny = wgpu::InstanceFeatureName::TimedWaitAny;
  wgpu::InstanceDescriptor instanceDecriptor{.requiredFeatureCount = 1,
                                             .requiredFeatures     = &kTimedWaitAny};
  instance = wgpu::CreateInstance(&instanceDecriptor);

  //Adapter
  adapter = nullptr;
  wgpu::Future
    f1 = instance.RequestAdapter(nullptr,
                                 wgpu::CallbackMode::WaitAnyOnly,
                                 [](wgpu::RequestAdapterStatus status,
                                    wgpu::Adapter              a,
                                    wgpu::StringView           message) {
                                   if (status != wgpu::RequestAdapterStatus::Success) {
                                     std::cout << "RequestAdapter: " << message << "\n";
                                     exit(0);
                                   }
                                   adapter = std::move(a);
                                 });

  instance.WaitAny(f1, UINT64_MAX);

  ////Device + Queue
  wgpu::DeviceDescriptor desc;
  desc.SetUncapturedErrorCallback(
    [](const wgpu::Device&, wgpu::ErrorType errorType, wgpu::StringView message) {
      std::cout << "Error: " << errorType << " - message: " << message << "\n";
    });

  wgpu::Future f2 = adapter.RequestDevice(&desc,
                                          wgpu::CallbackMode::WaitAnyOnly,
                                          [](wgpu::RequestDeviceStatus status,
                                             wgpu::Device              d,
                                             wgpu::StringView          message) {
                                            if (status
                                                != wgpu::RequestDeviceStatus::Success) {
                                              std::cout << "RequestDevice: " << message
                                                        << "\n";
                                              exit(0);
                                            }
                                            device = std::move(d);
                                          });
  instance.WaitAny(f2, UINT64_MAX);

  //SDL Init
  SDL_Init(SDL_INIT_VIDEO);
  SDL_Window* window = SDL_CreateWindow("WebGPU Modern Clear",
                                        kWidth,
                                        kHeight,
                                        SDL_WINDOW_RESIZABLE);

  //Surface Configuration
  uint32_t width = 800, height = 600;
  SDL_GetWindowSize(window, (int*)&width, (int*)&height);

  //Surface (canvas="#canvas" is Emscripten's basic canvas)
  surface = wgpub::sdl3::getWGPUSurface(instance, window);

  wgpu::SurfaceCapabilities capabilities;
  surface.GetCapabilities(adapter, &capabilities);
  format = capabilities.formats[0];

  wgpu::SurfaceConfiguration config{.device = device,
                                    .format = format,
                                    .width  = kWidth,
                                    .height = kHeight};
  surface.Configure(&config);

  //render pipeline
  wgpu::ShaderSourceWGSL wgsl{
    {.nextInChain = nullptr, .code = shaderCode}
  };

  wgpu::ShaderModuleDescriptor shaderModuleDescriptor{.nextInChain = &wgsl};
  wgpu::ShaderModule shaderModule = device.CreateShaderModule(&shaderModuleDescriptor);

  wgpu::ColorTargetState colorTargetState{.format = format};

  wgpu::FragmentState fragmentState{.module      = shaderModule,
                                    .targetCount = 1,
                                    .targets     = &colorTargetState};

  wgpu::RenderPipelineDescriptor descriptor{.vertex   = {.module = shaderModule},
                                            .fragment = &fragmentState};
  pipeline = device.CreateRenderPipeline(&descriptor);

#if defined(__EMSCRIPTEN__)
  emscripten_set_main_loop(Render, 0, false);
#else
  bool running = true;
  while (running) {
    //SDL Event
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
      if (e.type == SDL_EVENT_QUIT)
        running = false;
      //if (e.type == SDL_EVENT_WINDOW_RESIZED) {
      //  int w, h;
      //  SDL_GetWindowSize(window, &w, &h);
      //  //configureSurface(w, h);
      //}
      Render();
      surface.Present();
      instance.ProcessEvents();
    }
  }
#endif

  return 0;
}
