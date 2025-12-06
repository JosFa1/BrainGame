# BrainGame Vulkan Bootstrap

This repo is a minimal Vulkan + GLFW starter so you can focus on building your game. The current program opens a window, checks that Vulkan is available, and prints the instance extensions. Rendering can be layered on top by creating a Vulkan instance, surface, swapchain, and render loop.

## Prerequisites (Ubuntu/Debian)

```bash
sudo apt update
# Core toolchain
sudo apt install -y build-essential cmake git
# Vulkan loader, headers, validation layers, tools
sudo apt install -y libvulkan-dev vulkan-tools vulkan-validationlayers-dev spirv-tools glslang-tools
# GLFW for windowing (and optional math helpers)
sudo apt install -y libglfw3-dev libglm-dev
```

Notes:
- Install the latest GPU driver from your vendor (NVIDIA/AMD/Intel) to get full Vulkan support.
- `vulkaninfo` should run without errors; if it fails, fix drivers before coding.
- LunarG Vulkan SDK (https://vulkan.lunarg.com/) is an alternative that bundles tools and validation layers.

## Build

```bash
./scripts/build.sh           # configures (if needed) and builds to ./build
./build/BrainGame            # run the sample window
```

Or use VS Code tasks: `Terminal > Run Task…` then choose `build` or `run`.

## Project layout

- `main.cpp` — starter GLFW + Vulkan bootstrap loop.
- `CMakeLists.txt` — CMake project (C++20, links Vulkan + GLFW).
- `scripts/` — helper scripts to configure/build.
- `.vscode/tasks.json` — VS Code tasks for configure/build/run.

## Next steps

1. Add Vulkan instance creation (enable validation layers in Debug).
2. Create a surface for GLFW, choose a physical device, and make a swapchain.
3. Add command buffers, render pass, and a basic triangle.
4. Set up synchronization (fences/semaphores) and frame pacing.
5. Add asset pipeline: shaders (GLSL -> SPIR-V), textures, and models.

Happy hacking!
