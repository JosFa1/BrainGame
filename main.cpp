// NOTE: This file uses C++ features that differ from Python/Java/C#.
// Comments explain low-level concepts like manual memory management, pointers,
// RAII (Resource Acquisition Is Initialization), and the Vulkan API.
// Please maintain this level of detail when adding new code.

#include <vulkan/vulkan.h>  // Vulkan graphics API
#include <GLFW/glfw3.h>      // Window management library
#include "vulkan_helper.h"

#include <cstdlib>           // Standard C library utilities (EXIT_SUCCESS, EXIT_FAILURE)
#include <iostream>          // Input/output stream library for printing
#include <stdexcept>         // Exception classes for error handling
#include <vector>            // Dynamic array container (similar to ArrayList in Java)
 
namespace {
// Anonymous namespace: symbols here are private to this translation unit (file).
// Unlike Java/C#, C++ has no built-in access modifiers for file-level code.

// RAII Class: Ensures glfwTerminate() runs even if an exception occurs.
// This pattern is unique to C++. In Java/C#, you'd use try-finally or try-with-resources.
// Here, the destructor (~GlfwGuard) is guaranteed to run when the object goes out of scope.
class GlfwGuard {
public:
	// Constructor: Called when the object is created.
	// Initializes GLFW (the window library).
	GlfwGuard() {
		if (!glfwInit()) {
			// Throw an exception if initialization fails.
			// Similar to throwing in Java/C#, but C++ doesn't require declaring throws.
			throw std::runtime_error("Failed to initialize GLFW");
		}
		// Tell GLFW we'll handle rendering with Vulkan, not OpenGL.
		glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
	}

	// Delete copy constructor: Prevents copying this object.
	// Since it manages a resource (GLFW state), we don't want multiple instances.
	// In Java/C#, you'd make the class final or prevent cloning; C++ uses "= delete".
	GlfwGuard(const GlfwGuard&) = delete;
	
	// Delete copy assignment operator: Prevents assigning one instance to another.
	GlfwGuard& operator=(const GlfwGuard&) = delete;

	// Destructor: Called when the object is destroyed (goes out of scope).
	// This is C++'s cleanup mechanism. Java/C# use garbage collection instead.
	// By putting glfwTerminate() here, we guarantee cleanup even if exceptions occur.
	~GlfwGuard() {
		glfwTerminate();
	}
};

// Function to query and print available Vulkan extensions.
// Extensions are optional features the graphics driver supports.
void log_available_instance_extensions() {
	// uint32_t: Unsigned 32-bit integer. More specific than int in Java.
	// Vulkan APIs use specific integer types for compatibility.
	uint32_t count = 0;
	
	// First call: Get the number of available extensions.
	// vkEnumerate* functions are a Vulkan pattern: call once with nullptr to get count,
	// then call again with a buffer to fill.
	if (vkEnumerateInstanceExtensionProperties(nullptr, &count, nullptr) != VK_SUCCESS) {
		std::cerr << "Failed to enumerate Vulkan instance extensions" << std::endl;
		return;
	}

	// std::vector: Dynamic array (like ArrayList<T> in Java).
	// VkExtensionProperties: A struct (similar to a class in Java) containing extension info.
	// The vector constructor creates 'count' default-initialized objects.
	std::vector<VkExtensionProperties> extensions(count);
	
	// Second call: Populate the vector with extension data.
	// extensions.data() returns a pointer to the underlying array (C-style).
	if (vkEnumerateInstanceExtensionProperties(nullptr, &count, extensions.data()) != VK_SUCCESS) {
		std::cerr << "Failed to enumerate Vulkan instance extensions (second pass)" << std::endl;
		return;
	}

	// Print the results.
	std::cout << "Vulkan instance extensions available (" << extensions.size() << "):\n";
	
	// Range-based for loop: Similar to for-each in Java/C#.
	// const auto& ext: 'const' means read-only, 'auto' deduces the type, '&' is a reference (no copy).
	for (const auto& ext : extensions) {
		// Access struct members with dot notation.
		// specVersion is encoded; higher values = newer Vulkan versions.
		std::cout << "  - " << ext.extensionName << " (spec version " << ext.specVersion << ")\n";
	}
	std::cout << std::flush;  // Flush output buffer to ensure immediate printing.
}

}  // End of anonymous namespace

// Program entry point. Similar to public static void main(String[] args) in Java.
int main() {
	try {
		// Create a GlfwGuard instance.
		// When 'guard' goes out of scope (end of try block), its destructor runs automatically.
		GlfwGuard guard{};  // {} is modern C++ initialization syntax.

		// Check if the system supports Vulkan.
		if (!glfwVulkanSupported()) {
			throw std::runtime_error("GLFW reports Vulkan is not supported on this system");
		}

		// Create a window.
		// glfwCreateWindow returns a pointer (GLFWwindow*).
		// A pointer is a memory address; it allows indirect access to the window object.
		// nullptr is C++'s null (like null in Java/C#).
		GLFWwindow* window = glfwCreateWindow(800, 600, "BrainGame - Vulkan bootstrap", nullptr, nullptr);
		if (!window) {
			throw std::runtime_error("Failed to create GLFW window");
		}

		// Log available Vulkan extensions for debugging.
		log_available_instance_extensions();

		// Initialize Vulkan.
		auto extensions = vk_helper::get_required_extensions();
		std::cout << "Required extensions: " << extensions.size() << std::endl;
		vk_helper::VulkanInstance vulkan_instance(extensions);
		std::cout << "Vulkan instance created" << std::endl;

		// Select GPU and create logical device.
		VkPhysicalDevice physical_device = vk_helper::pick_physical_device(vulkan_instance.get());
		uint32_t graphics_queue_family = vk_helper::find_graphics_queue_family(physical_device);
		std::cout << "Graphics queue family: " << graphics_queue_family << std::endl;

		vk_helper::LogicalDevice logical_device(physical_device, graphics_queue_family);
		std::cout << "Logical device created" << std::endl;

		// Create window surface (connects window to Vulkan).
		vk_helper::Surface surface(vulkan_instance.get(), window);
		std::cout << "Surface created" << std::endl;

		// Create swapchain (manages framebuffers for display).
		vk_helper::Swapchain swapchain(physical_device, logical_device.get(), surface.get(), 
		                                 graphics_queue_family, 800, 600);
		std::cout << "Swapchain created" << std::endl;

		// Create image views for each swapchain image.
		// Image views are "views" into the swapchain images that rendering operations can use.
		std::vector<vk_helper::ImageView> image_views;
		for (const auto& image : swapchain.get_images()) {
			image_views.emplace_back(logical_device.get(), image, swapchain.get_format());
		}
		std::cout << "Image views created (" << image_views.size() << ")" << std::endl;

		// Create render pass (defines how rendering works).
		vk_helper::RenderPass render_pass(logical_device.get(), swapchain.get_format());
		std::cout << "Render pass created" << std::endl;

		// Create framebuffers (render targets combining images and render pass).
		std::vector<vk_helper::Framebuffer> framebuffers;
		for (const auto& image_view : image_views) {
			framebuffers.emplace_back(logical_device.get(), render_pass.get(), image_view.get(),
			                          swapchain.get_extent().width, swapchain.get_extent().height);
		}
		std::cout << "Framebuffers created (" << framebuffers.size() << ")" << std::endl;

		// Create command pool and buffers (GPU command recording).
		vk_helper::CommandPool command_pool(logical_device.get(), graphics_queue_family);
		auto command_buffers = vk_helper::allocate_command_buffers(logical_device.get(), command_pool.get(), 
		                                                             static_cast<uint32_t>(framebuffers.size()));
		std::cout << "Command buffers allocated (" << command_buffers.size() << ")" << std::endl;

		// Create synchronization primitives (semaphores and fences).
		// Semaphores: GPU-to-GPU sync (wait for image to be available).
		// Fences: CPU-to-GPU sync (wait for frame to complete).
		std::vector<vk_helper::Semaphore> image_available_semaphores;
		std::vector<vk_helper::Semaphore> render_finished_semaphores;
		std::vector<vk_helper::Fence> in_flight_fences;

		for (size_t i = 0; i < framebuffers.size(); ++i) {
			image_available_semaphores.emplace_back(logical_device.get());
			render_finished_semaphores.emplace_back(logical_device.get());
			in_flight_fences.emplace_back(logical_device.get(), true);  // Start signaled
		}
		std::cout << "Synchronization primitives created" << std::endl;

		// Record command buffers (GPU commands to render a frame).
		for (size_t i = 0; i < command_buffers.size(); ++i) {
			VkCommandBufferBeginInfo begin_info{};
			begin_info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;

			vkBeginCommandBuffer(command_buffers[i], &begin_info);

			// Clear color: Light blue background.
			VkClearValue clear_color = {{0.0f, 0.5f, 1.0f, 1.0f}};

			VkRenderPassBeginInfo render_pass_info{};
			render_pass_info.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
			render_pass_info.renderPass = render_pass.get();
			render_pass_info.framebuffer = framebuffers[i].get();
			render_pass_info.renderArea.offset = {0, 0};
			render_pass_info.renderArea.extent = swapchain.get_extent();
			render_pass_info.clearValueCount = 1;
			render_pass_info.pClearValues = &clear_color;

			vkCmdBeginRenderPass(command_buffers[i], &render_pass_info, VK_SUBPASS_CONTENTS_INLINE);
			// For now, just clear the screen. Triangle rendering comes next.
			vkCmdEndRenderPass(command_buffers[i]);

			if (vkEndCommandBuffer(command_buffers[i]) != VK_SUCCESS) {
				throw std::runtime_error("Failed to record command buffer");
			}
		}
		std::cout << "Command buffers recorded" << std::endl;

		VkQueue graphics_queue = logical_device.get_graphics_queue();

		// Render loop.
		uint32_t current_frame = 0;
		VkSwapchainKHR swapchain_handle = swapchain.get();  // Store handle once
		while (!glfwWindowShouldClose(window)) {
			glfwPollEvents();

			// Store fence pointers to avoid taking address of temporaries.
			VkFence current_fence = in_flight_fences[current_frame].get();
			VkSemaphore image_available = image_available_semaphores[current_frame].get();
			VkSemaphore render_finished = render_finished_semaphores[current_frame].get();

			// Wait for the frame to be finished (CPU waits for GPU).
			vkWaitForFences(logical_device.get(), 1, &current_fence, VK_TRUE, UINT64_MAX);
			vkResetFences(logical_device.get(), 1, &current_fence);

			// Acquire the next image from the swapchain.
			uint32_t image_index;
			vkAcquireNextImageKHR(logical_device.get(), swapchain.get(), UINT64_MAX, 
			                       image_available, VK_NULL_HANDLE, &image_index);

			// Submit command buffer to graphics queue.
			VkSubmitInfo submit_info{};
			submit_info.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
			submit_info.waitSemaphoreCount = 1;
			submit_info.pWaitSemaphores = &image_available;
			VkPipelineStageFlags wait_stages[] = {VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT};
			submit_info.pWaitDstStageMask = wait_stages;
			submit_info.commandBufferCount = 1;
			submit_info.pCommandBuffers = &command_buffers[image_index];
			submit_info.signalSemaphoreCount = 1;
			submit_info.pSignalSemaphores = &render_finished;

			if (vkQueueSubmit(graphics_queue, 1, &submit_info, current_fence) != VK_SUCCESS) {
				throw std::runtime_error("Failed to submit draw command buffer");
			}

			// Present the rendered image.
			VkPresentInfoKHR present_info{};
			present_info.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
			present_info.waitSemaphoreCount = 1;
			present_info.pWaitSemaphores = &render_finished;
			present_info.swapchainCount = 1;
			present_info.pSwapchains = &swapchain_handle;
			present_info.pImageIndices = &image_index;

			vkQueuePresentKHR(graphics_queue, &present_info);

			// Move to next frame.
			current_frame = (current_frame + 1) % framebuffers.size();
		}

		// Wait for GPU to finish before cleanup.
		vkDeviceWaitIdle(logical_device.get());

		glfwDestroyWindow(window);
	} catch (const std::exception& ex) {
		std::cerr << "Fatal error: " << ex.what() << std::endl;
		return EXIT_FAILURE;
	}

	return EXIT_SUCCESS;
}