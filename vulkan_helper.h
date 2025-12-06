#ifndef VULKAN_HELPER_H
#define VULKAN_HELPER_H

#include <vulkan/vulkan.h>
#include <GLFW/glfw3.h>
#include <vector>
#include <stdexcept>
#include <iostream>
#include <algorithm>

namespace vk_helper {

// RAII wrapper for VkInstance (Vulkan connection).
// Automatically calls vkDestroyInstance on destruction.
class VulkanInstance {
public:
	VulkanInstance(const std::vector<const char*>& extensions) {
		VkApplicationInfo app_info{};
		app_info.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
		app_info.pApplicationName = "BrainGame";
		app_info.applicationVersion = VK_MAKE_VERSION(1, 0, 0);
		app_info.pEngineName = "No Engine";
		app_info.engineVersion = VK_MAKE_VERSION(1, 0, 0);
		app_info.apiVersion = VK_API_VERSION_1_0;

		VkInstanceCreateInfo create_info{};
		create_info.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
		create_info.pApplicationInfo = &app_info;
		create_info.enabledExtensionCount = static_cast<uint32_t>(extensions.size());
		create_info.ppEnabledExtensionNames = extensions.data();

		if (vkCreateInstance(&create_info, nullptr, &instance) != VK_SUCCESS) {
			throw std::runtime_error("Failed to create Vulkan instance");
		}
	}

	~VulkanInstance() {
		if (instance != VK_NULL_HANDLE) {
			vkDestroyInstance(instance, nullptr);
		}
	}

	// Delete copy operations (similar to GlfwGuard).
	VulkanInstance(const VulkanInstance&) = delete;
	VulkanInstance& operator=(const VulkanInstance&) = delete;

	// Move operations allowed (efficient transfer of ownership).
	VulkanInstance(VulkanInstance&& other) noexcept : instance(other.instance) {
		other.instance = VK_NULL_HANDLE;
	}

	VulkanInstance& operator=(VulkanInstance&& other) noexcept {
		if (this != &other) {
			if (instance != VK_NULL_HANDLE) {
				vkDestroyInstance(instance, nullptr);
			}
			instance = other.instance;
			other.instance = VK_NULL_HANDLE;
		}
		return *this;
	}

	VkInstance get() const { return instance; }

private:
	VkInstance instance = VK_NULL_HANDLE;
};

// RAII wrapper for VkDevice (logical device connection to GPU).
class LogicalDevice {
public:
	LogicalDevice(VkPhysicalDevice physical_device, uint32_t graphics_queue_family) {
		float queue_priority = 1.0f;

		VkDeviceQueueCreateInfo queue_create_info{};
		queue_create_info.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
		queue_create_info.queueFamilyIndex = graphics_queue_family;
		queue_create_info.queueCount = 1;
		queue_create_info.pQueuePriorities = &queue_priority;

		VkPhysicalDeviceFeatures device_features{};

		// Device extensions: Features specific to the GPU (like swapchain support).
		// Unlike instance extensions, these are requested per-device.
		const std::vector<const char*> device_extensions = {
			VK_KHR_SWAPCHAIN_EXTENSION_NAME  // Required for rendering to windows.
		};

		VkDeviceCreateInfo create_info{};
		create_info.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
		create_info.queueCreateInfoCount = 1;
		create_info.pQueueCreateInfos = &queue_create_info;
		create_info.pEnabledFeatures = &device_features;
		create_info.enabledExtensionCount = static_cast<uint32_t>(device_extensions.size());
		create_info.ppEnabledExtensionNames = device_extensions.data();

		if (vkCreateDevice(physical_device, &create_info, nullptr, &device) != VK_SUCCESS) {
			throw std::runtime_error("Failed to create logical device");
		}

		// Retrieve the graphics queue (created with the device).
		vkGetDeviceQueue(device, graphics_queue_family, 0, &graphics_queue);
	}

	~LogicalDevice() {
		if (device != VK_NULL_HANDLE) {
			vkDestroyDevice(device, nullptr);
		}
	}

	LogicalDevice(const LogicalDevice&) = delete;
	LogicalDevice& operator=(const LogicalDevice&) = delete;

	VkDevice get() const { return device; }
	VkQueue get_graphics_queue() const { return graphics_queue; }

private:
	VkDevice device = VK_NULL_HANDLE;
	VkQueue graphics_queue = VK_NULL_HANDLE;
};

// RAII wrapper for VkSurfaceKHR (window surface for rendering).
// Connects the GLFW window to Vulkan rendering.
class Surface {
public:
	Surface(VkInstance instance, GLFWwindow* window) : instance(instance) {
		if (glfwCreateWindowSurface(instance, window, nullptr, &surface) != VK_SUCCESS) {
			throw std::runtime_error("Failed to create window surface");
		}
	}

	~Surface() {
		if (surface != VK_NULL_HANDLE && instance != VK_NULL_HANDLE) {
			vkDestroySurfaceKHR(instance, surface, nullptr);
		}
	}

	Surface(const Surface&) = delete;
	Surface& operator=(const Surface&) = delete;

	VkSurfaceKHR get() const { return surface; }

private:
	VkInstance instance = VK_NULL_HANDLE;
	VkSurfaceKHR surface = VK_NULL_HANDLE;
};

// Query swapchain support details (image formats, present modes, etc.).
struct SwapchainSupportDetails {
	VkSurfaceCapabilitiesKHR capabilities;
	std::vector<VkSurfaceFormatKHR> formats;
	std::vector<VkPresentModeKHR> present_modes;
};

// Helper: Query swapchain support on a physical device.
inline SwapchainSupportDetails query_swapchain_support(VkPhysicalDevice device, VkSurfaceKHR surface) {
	SwapchainSupportDetails details;

	vkGetPhysicalDeviceSurfaceCapabilitiesKHR(device, surface, &details.capabilities);

	uint32_t format_count = 0;
	vkGetPhysicalDeviceSurfaceFormatsKHR(device, surface, &format_count, nullptr);
	details.formats.resize(format_count);
	vkGetPhysicalDeviceSurfaceFormatsKHR(device, surface, &format_count, details.formats.data());

	uint32_t present_mode_count = 0;
	vkGetPhysicalDeviceSurfacePresentModesKHR(device, surface, &present_mode_count, nullptr);
	details.present_modes.resize(present_mode_count);
	vkGetPhysicalDeviceSurfacePresentModesKHR(device, surface, &present_mode_count, details.present_modes.data());

	return details;
}

// Choose a suitable surface format (color space and pixel format).
inline VkSurfaceFormatKHR choose_swap_surface_format(const std::vector<VkSurfaceFormatKHR>& formats) {
	// Prefer SRGB format if available.
	for (const auto& format : formats) {
		if (format.format == VK_FORMAT_B8G8R8A8_SRGB && format.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
			return format;
		}
	}
	// Fallback to first available format.
	return formats[0];
}

// Choose a suitable present mode (how frames are displayed).
inline VkPresentModeKHR choose_swap_present_mode(const std::vector<VkPresentModeKHR>& modes) {
	// Prefer mailbox (triple buffering) if available for smooth rendering.
	for (const auto& mode : modes) {
		if (mode == VK_PRESENT_MODE_MAILBOX_KHR) {
			return mode;
		}
	}
	// Fallback to FIFO (guaranteed to be available).
	return VK_PRESENT_MODE_FIFO_KHR;
}

// Choose swapchain extent (framebuffer resolution).
inline VkExtent2D choose_swap_extent(const VkSurfaceCapabilitiesKHR& capabilities, uint32_t width, uint32_t height) {
	if (capabilities.currentExtent.width != UINT32_MAX) {
		return capabilities.currentExtent;
	}

	VkExtent2D actual_extent = {width, height};
	actual_extent.width = std::max(capabilities.minImageExtent.width, 
	                                 std::min(capabilities.maxImageExtent.width, actual_extent.width));
	actual_extent.height = std::max(capabilities.minImageExtent.height,
	                                  std::min(capabilities.maxImageExtent.height, actual_extent.height));

	return actual_extent;
}

// RAII wrapper for VkSwapchainKHR (framebuffer management).
class Swapchain {
public:
	Swapchain(VkPhysicalDevice physical_device, VkDevice logical_device, VkSurfaceKHR surface, 
	          uint32_t graphics_queue_family, uint32_t width, uint32_t height)
		: logical_device(logical_device) {
		
		auto support = query_swapchain_support(physical_device, surface);

		VkSurfaceFormatKHR surface_format = choose_swap_surface_format(support.formats);
		VkPresentModeKHR present_mode = choose_swap_present_mode(support.present_modes);
		VkExtent2D extent = choose_swap_extent(support.capabilities, width, height);

		uint32_t image_count = support.capabilities.minImageCount + 1;
		if (support.capabilities.maxImageCount > 0 && image_count > support.capabilities.maxImageCount) {
			image_count = support.capabilities.maxImageCount;
		}

		VkSwapchainCreateInfoKHR create_info{};
		create_info.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
		create_info.surface = surface;
		create_info.minImageCount = image_count;
		create_info.imageFormat = surface_format.format;
		create_info.imageColorSpace = surface_format.colorSpace;
		create_info.imageExtent = extent;
		create_info.imageArrayLayers = 1;
		create_info.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
		create_info.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
		create_info.queueFamilyIndexCount = 0;
		create_info.preTransform = support.capabilities.currentTransform;
		create_info.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
		create_info.presentMode = present_mode;
		create_info.clipped = VK_TRUE;
		create_info.oldSwapchain = VK_NULL_HANDLE;

		if (vkCreateSwapchainKHR(logical_device, &create_info, nullptr, &swapchain) != VK_SUCCESS) {
			throw std::runtime_error("Failed to create swapchain");
		}

		// Retrieve swapchain images.
		uint32_t swapchain_image_count = 0;
		vkGetSwapchainImagesKHR(logical_device, swapchain, &swapchain_image_count, nullptr);
		images.resize(swapchain_image_count);
		vkGetSwapchainImagesKHR(logical_device, swapchain, &swapchain_image_count, images.data());

		format = surface_format.format;
		extent_value = extent;

		std::cout << "Swapchain created with " << images.size() << " images (" 
		          << extent_value.width << "x" << extent_value.height << ")" << std::endl;
	}

	~Swapchain() {
		if (swapchain != VK_NULL_HANDLE && logical_device != VK_NULL_HANDLE) {
			vkDestroySwapchainKHR(logical_device, swapchain, nullptr);
		}
	}

	Swapchain(const Swapchain&) = delete;
	Swapchain& operator=(const Swapchain&) = delete;

	VkSwapchainKHR get() const { return swapchain; }
	VkFormat get_format() const { return format; }
	VkExtent2D get_extent() const { return extent_value; }
	const std::vector<VkImage>& get_images() const { return images; }

private:
	VkDevice logical_device = VK_NULL_HANDLE;
	VkSwapchainKHR swapchain = VK_NULL_HANDLE;
	VkFormat format;
	VkExtent2D extent_value;
	std::vector<VkImage> images;
};

// RAII wrapper for VkImageView (view into swapchain images for rendering).
class ImageView {
public:
	ImageView(VkDevice device, VkImage image, VkFormat format) : device(device) {
		VkImageViewCreateInfo create_info{};
		create_info.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
		create_info.image = image;
		create_info.viewType = VK_IMAGE_VIEW_TYPE_2D;
		create_info.format = format;
		create_info.components.r = VK_COMPONENT_SWIZZLE_IDENTITY;
		create_info.components.g = VK_COMPONENT_SWIZZLE_IDENTITY;
		create_info.components.b = VK_COMPONENT_SWIZZLE_IDENTITY;
		create_info.components.a = VK_COMPONENT_SWIZZLE_IDENTITY;
		create_info.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
		create_info.subresourceRange.baseMipLevel = 0;
		create_info.subresourceRange.levelCount = 1;
		create_info.subresourceRange.baseArrayLayer = 0;
		create_info.subresourceRange.layerCount = 1;

		if (vkCreateImageView(device, &create_info, nullptr, &image_view) != VK_SUCCESS) {
			throw std::runtime_error("Failed to create image view");
		}
	}

	~ImageView() {
		if (image_view != VK_NULL_HANDLE && device != VK_NULL_HANDLE) {
			vkDestroyImageView(device, image_view, nullptr);
		}
	}

	ImageView(const ImageView&) = delete;
	ImageView& operator=(const ImageView&) = delete;

	// Move constructor: Transfer ownership from another ImageView.
	// noexcept: Promises this doesn't throw, allowing std::vector to safely move objects.
	ImageView(ImageView&& other) noexcept : device(other.device), image_view(other.image_view) {
		other.image_view = VK_NULL_HANDLE;  // Mark source as empty so it doesn't destroy on deletion.
	}

	// Move assignment: Transfer ownership from another ImageView.
	ImageView& operator=(ImageView&& other) noexcept {
		if (this != &other) {
			if (image_view != VK_NULL_HANDLE && device != VK_NULL_HANDLE) {
				vkDestroyImageView(device, image_view, nullptr);
			}
			device = other.device;
			image_view = other.image_view;
			other.image_view = VK_NULL_HANDLE;
		}
		return *this;
	}

	VkImageView get() const { return image_view; }

private:
	VkDevice device = VK_NULL_HANDLE;
	VkImageView image_view = VK_NULL_HANDLE;
};

// RAII wrapper for VkRenderPass (defines rendering operations and attachments).
class RenderPass {
public:
	RenderPass(VkDevice device, VkFormat format) : device(device) {
		// Color attachment: The image we render into.
		VkAttachmentDescription color_attachment{};
		color_attachment.format = format;
		color_attachment.samples = VK_SAMPLE_COUNT_1_BIT;
		color_attachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;  // Clear at start of render
		color_attachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;  // Save result after render
		color_attachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
		color_attachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
		color_attachment.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
		color_attachment.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;  // Ready for presentation

		// Attachment reference: Which attachment to use in this subpass.
		VkAttachmentReference color_attachment_ref{};
		color_attachment_ref.attachment = 0;
		color_attachment_ref.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

		// Subpass: A rendering operation (we only need one basic subpass).
		VkSubpassDescription subpass{};
		subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
		subpass.colorAttachmentCount = 1;
		subpass.pColorAttachments = &color_attachment_ref;

		// Subpass dependency: Synchronization between subpasses.
		VkSubpassDependency dependency{};
		dependency.srcSubpass = VK_SUBPASS_EXTERNAL;  // Before render pass
		dependency.dstSubpass = 0;  // Our subpass
		dependency.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
		dependency.srcAccessMask = 0;
		dependency.dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
		dependency.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;

		VkRenderPassCreateInfo render_pass_info{};
		render_pass_info.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
		render_pass_info.attachmentCount = 1;
		render_pass_info.pAttachments = &color_attachment;
		render_pass_info.subpassCount = 1;
		render_pass_info.pSubpasses = &subpass;
		render_pass_info.dependencyCount = 1;
		render_pass_info.pDependencies = &dependency;

		if (vkCreateRenderPass(device, &render_pass_info, nullptr, &render_pass) != VK_SUCCESS) {
			throw std::runtime_error("Failed to create render pass");
		}
	}

	~RenderPass() {
		if (render_pass != VK_NULL_HANDLE && device != VK_NULL_HANDLE) {
			vkDestroyRenderPass(device, render_pass, nullptr);
		}
	}

	RenderPass(const RenderPass&) = delete;
	RenderPass& operator=(const RenderPass&) = delete;

	VkRenderPass get() const { return render_pass; }

private:
	VkDevice device = VK_NULL_HANDLE;
	VkRenderPass render_pass = VK_NULL_HANDLE;
};

// RAII wrapper for VkFramebuffer (render target combining images and render pass).
class Framebuffer {
public:
	Framebuffer(VkDevice device, VkRenderPass render_pass, VkImageView image_view, 
	            uint32_t width, uint32_t height) : device(device) {
		VkFramebufferCreateInfo framebuffer_info{};
		framebuffer_info.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
		framebuffer_info.renderPass = render_pass;
		framebuffer_info.attachmentCount = 1;
		framebuffer_info.pAttachments = &image_view;
		framebuffer_info.width = width;
		framebuffer_info.height = height;
		framebuffer_info.layers = 1;

		if (vkCreateFramebuffer(device, &framebuffer_info, nullptr, &framebuffer) != VK_SUCCESS) {
			throw std::runtime_error("Failed to create framebuffer");
		}
	}

	~Framebuffer() {
		if (framebuffer != VK_NULL_HANDLE && device != VK_NULL_HANDLE) {
			vkDestroyFramebuffer(device, framebuffer, nullptr);
		}
	}

	Framebuffer(const Framebuffer&) = delete;
	Framebuffer& operator=(const Framebuffer&) = delete;

	// Move constructor.
	Framebuffer(Framebuffer&& other) noexcept : device(other.device), framebuffer(other.framebuffer) {
		other.framebuffer = VK_NULL_HANDLE;
	}

	// Move assignment.
	Framebuffer& operator=(Framebuffer&& other) noexcept {
		if (this != &other) {
			if (framebuffer != VK_NULL_HANDLE && device != VK_NULL_HANDLE) {
				vkDestroyFramebuffer(device, framebuffer, nullptr);
			}
			device = other.device;
			framebuffer = other.framebuffer;
			other.framebuffer = VK_NULL_HANDLE;
		}
		return *this;
	}

	VkFramebuffer get() const { return framebuffer; }

private:
	VkDevice device = VK_NULL_HANDLE;
	VkFramebuffer framebuffer = VK_NULL_HANDLE;
};

// RAII wrapper for VkCommandPool (allocates command buffers for recording GPU commands).
class CommandPool {
public:
	CommandPool(VkDevice device, uint32_t queue_family) : device(device) {
		VkCommandPoolCreateInfo pool_info{};
		pool_info.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
		pool_info.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;  // Allow resetting buffers
		pool_info.queueFamilyIndex = queue_family;

		if (vkCreateCommandPool(device, &pool_info, nullptr, &command_pool) != VK_SUCCESS) {
			throw std::runtime_error("Failed to create command pool");
		}
	}

	~CommandPool() {
		if (command_pool != VK_NULL_HANDLE && device != VK_NULL_HANDLE) {
			vkDestroyCommandPool(device, command_pool, nullptr);
		}
	}

	CommandPool(const CommandPool&) = delete;
	CommandPool& operator=(const CommandPool&) = delete;

	VkCommandPool get() const { return command_pool; }

private:
	VkDevice device = VK_NULL_HANDLE;
	VkCommandPool command_pool = VK_NULL_HANDLE;
};

// Helper: Allocate command buffers from a command pool.
inline std::vector<VkCommandBuffer> allocate_command_buffers(VkDevice device, VkCommandPool command_pool, uint32_t count) {
	VkCommandBufferAllocateInfo alloc_info{};
	alloc_info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
	alloc_info.commandPool = command_pool;
	alloc_info.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
	alloc_info.commandBufferCount = count;

	std::vector<VkCommandBuffer> command_buffers(count);
	if (vkAllocateCommandBuffers(device, &alloc_info, command_buffers.data()) != VK_SUCCESS) {
		throw std::runtime_error("Failed to allocate command buffers");
	}
	return command_buffers;
}

// RAII wrapper for VkSemaphore (GPU-to-GPU synchronization).
class Semaphore {
public:
	Semaphore(VkDevice device) : device(device) {
		VkSemaphoreCreateInfo semaphore_info{};
		semaphore_info.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

		if (vkCreateSemaphore(device, &semaphore_info, nullptr, &semaphore) != VK_SUCCESS) {
			throw std::runtime_error("Failed to create semaphore");
		}
	}

	~Semaphore() {
		if (semaphore != VK_NULL_HANDLE && device != VK_NULL_HANDLE) {
			vkDestroySemaphore(device, semaphore, nullptr);
		}
	}

	Semaphore(const Semaphore&) = delete;
	Semaphore& operator=(const Semaphore&) = delete;

	// Move constructor.
	Semaphore(Semaphore&& other) noexcept : device(other.device), semaphore(other.semaphore) {
		other.semaphore = VK_NULL_HANDLE;
	}

	// Move assignment.
	Semaphore& operator=(Semaphore&& other) noexcept {
		if (this != &other) {
			if (semaphore != VK_NULL_HANDLE && device != VK_NULL_HANDLE) {
				vkDestroySemaphore(device, semaphore, nullptr);
			}
			device = other.device;
			semaphore = other.semaphore;
			other.semaphore = VK_NULL_HANDLE;
		}
		return *this;
	}

	VkSemaphore get() const { return semaphore; }

private:
	VkDevice device = VK_NULL_HANDLE;
	VkSemaphore semaphore = VK_NULL_HANDLE;
};

// RAII wrapper for VkFence (CPU-to-GPU synchronization).
class Fence {
public:
	Fence(VkDevice device, bool signaled = true) : device(device) {
		VkFenceCreateInfo fence_info{};
		fence_info.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
		fence_info.flags = signaled ? VK_FENCE_CREATE_SIGNALED_BIT : 0;

		if (vkCreateFence(device, &fence_info, nullptr, &fence) != VK_SUCCESS) {
			throw std::runtime_error("Failed to create fence");
		}
	}

	~Fence() {
		if (fence != VK_NULL_HANDLE && device != VK_NULL_HANDLE) {
			vkDestroyFence(device, fence, nullptr);
		}
	}

	Fence(const Fence&) = delete;
	Fence& operator=(const Fence&) = delete;

	// Move constructor.
	Fence(Fence&& other) noexcept : device(other.device), fence(other.fence) {
		other.fence = VK_NULL_HANDLE;
	}

	// Move assignment.
	Fence& operator=(Fence&& other) noexcept {
		if (this != &other) {
			if (fence != VK_NULL_HANDLE && device != VK_NULL_HANDLE) {
				vkDestroyFence(device, fence, nullptr);
			}
			device = other.device;
			fence = other.fence;
			other.fence = VK_NULL_HANDLE;
		}
		return *this;
	}

	VkFence get() const { return fence; }

private:
	VkDevice device = VK_NULL_HANDLE;
	VkFence fence = VK_NULL_HANDLE;
};

// Get required instance extensions from GLFW.
// GLFW tells us which extensions are needed for window surface support.
inline std::vector<const char*> get_required_extensions() {
	uint32_t glfw_extension_count = 0;
	const char** glfw_extensions = glfwGetRequiredInstanceExtensions(&glfw_extension_count);

	std::vector<const char*> extensions(glfw_extensions, glfw_extensions + glfw_extension_count);
	// Note: Do NOT add VK_KHR_SWAPCHAIN_EXTENSION_NAME here.
	// Swapchain is a device extension, not an instance extension.
	return extensions;
}

// Find a suitable physical device (GPU) that supports required features.
// For now, just pick the first available device.
inline VkPhysicalDevice pick_physical_device(VkInstance instance) {
	uint32_t device_count = 0;
	vkEnumeratePhysicalDevices(instance, &device_count, nullptr);

	if (device_count == 0) {
		throw std::runtime_error("No Vulkan-capable GPU found");
	}

	std::vector<VkPhysicalDevice> devices(device_count);
	vkEnumeratePhysicalDevices(instance, &device_count, devices.data());

	// For simplicity, use the first device. In a real app, you'd evaluate properties.
	VkPhysicalDevice physical_device = devices[0];

	VkPhysicalDeviceProperties properties;
	vkGetPhysicalDeviceProperties(physical_device, &properties);
	std::cout << "Selected GPU: " << properties.deviceName << std::endl;

	return physical_device;
}

// Find a queue family that supports graphics operations.
// Queue families handle different types of work (graphics, compute, transfer, etc.).
inline uint32_t find_graphics_queue_family(VkPhysicalDevice physical_device) {
	uint32_t queue_family_count = 0;
	vkGetPhysicalDeviceQueueFamilyProperties(physical_device, &queue_family_count, nullptr);

	std::vector<VkQueueFamilyProperties> queue_families(queue_family_count);
	vkGetPhysicalDeviceQueueFamilyProperties(physical_device, &queue_family_count, queue_families.data());

	// Find the first queue family that supports graphics.
	for (uint32_t i = 0; i < queue_family_count; ++i) {
		if (queue_families[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) {
			return i;
		}
	}

	throw std::runtime_error("No graphics queue family found");
}

}  // namespace vk_helper

#endif  // VULKAN_HELPER_H
