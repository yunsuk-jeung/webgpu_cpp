#include <SDL3/SDL.h>
#include <webgpu/webgpu.h>
#include <iostream>

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

SDL_Window*  window;
WGPUInstance instance;
bool         running = true;

void main_loop() {
  SDL_Event e;
  while (SDL_PollEvent(&e)) {
    if (e.type == SDL_EVENT_QUIT)
      running = false;
  }

  //TODO: Render pass here
}

int main(int, char**) {
  //SDL Init
  if (!SDL_Init(SDL_INIT_VIDEO)) {
    std::cerr << "SDL_Init failed: " << SDL_GetError() << "\n";
    return 1;
  }

  //Window
  window = SDL_CreateWindow("WebGPU SDL3", 800, 600, SDL_WINDOW_RESIZABLE);
  if (!window) {
    std::cerr << "SDL_CreateWindow failed: " << SDL_GetError() << "\n";
    return 1;
  }

  //WebGPU Instance
  WGPUInstanceDescriptor desc = {};
  instance                    = wgpuCreateInstance(&desc);
  if (!instance) {
    std::cerr << "WebGPU init failed\n";
    return 1;
  }

#ifdef __EMSCRIPTEN__
  emscripten_set_main_loop(main_loop, 0, true);
#else
  while (running) {
    main_loop();
    SDL_Delay(16);  //~60fps
  }
#endif

  //Cleanup
  wgpuInstanceRelease(instance);
  SDL_DestroyWindow(window);
  SDL_Quit();
  return 0;
}
