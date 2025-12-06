cmake_minimum_required(VERSION 3.10)
project(BrainGame)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find Vulkan package (required for Vulkan API).
# CMake will search standard system paths for Vulkan headers and libraries.
find_package(Vulkan REQUIRED)

# Find GLFW3 package (required for window management).
# On Linux, you may need to install: libglfw3-dev
# On macOS with Homebrew: brew install glfw
# On Windows with vcpkg: vcpkg install glfw3
find_package(glfw3 REQUIRED)

# Create executable from source files.
add_executable(BrainGame main.cpp)

# Link Vulkan and GLFW libraries to the executable.
# This tells the linker where to find vkCreateInstance, glfwInit, etc.
target_link_libraries(BrainGame PRIVATE Vulkan::Vulkan glfw)

# Include directories for headers (usually found automatically, but explicit is good).
target_include_directories(BrainGame PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
