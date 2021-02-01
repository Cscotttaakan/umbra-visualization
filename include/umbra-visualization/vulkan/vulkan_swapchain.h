//
// Created by Craig Scott on 12/27/20.
//

#ifndef UMBRA_VISUALIZATION_VULKAN_SWAPCHAIN_H
#define UMBRA_VISUALIZATION_VULKAN_SWAPCHAIN_H
#include <core/umbra_types.h>
#include <vulkan/vulkan_types.h>
#include <vulkan/vulkan_pool.h>
#include <vulkan/vulkan_device.h>
namespace umbra::vulkan {
    using namespace core;
    template<swapchain_type TSwapType, buffer_type TBufferType>
        class vulkan_swapchain {
        public:
            vulkan_swapchain(std::shared_ptr<umbra::vulkan::vulkan_device> device, void* window_handle = nullptr) : m_device(device), m_raw_window_handle(window_handle) {
                auto fence_pool = m_device->f_pool();
                auto semaphore_pool = device->s_pool();
                m_fence_span = fence_pool->allocate(TBufferType, VkFencePool::create_info());
                m_semaphore_acquire_span = semaphore_pool->allocate(TBufferType, VkSemaphorePool::create_info());
                m_semaphore_render_span = semaphore_pool->allocate(TBufferType, VkSemaphorePool::create_info());
                if (TSwapType == swapchain_type::NATIVE) {
                    auto instance = m_device->instance();
                    auto vulkan_device = m_device->device();
                    auto gpu = m_device->physical_device();
                    m_images.resize(TBufferType);
                    //m_image_views.resize(TBufferType);

#ifdef VK_USE_PLATFORM_WIN32_KHR
                    VkWin32SurfaceCreateInfoKHR surface_info{};
                    surface_info.sType = VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR;
                    surface_info.hinstance = GetModuleHandle(nullptr);
                    surface_info.hwnd = (HWND)window_handle;
                    surface_info.pNext = nullptr;
                    surface_info.flags = 0;
                    VK_CHECK_SUCCESS(vkCreateWin32SurfaceKHR(instance, &surface_info, nullptr, &m_surface), "Unabled to create surface");
#endif
                }
            }

            UMBRA_RESULT create(uint32_t width, uint32_t height, bool vsync) {

                auto device = m_device->device();
                auto physical_device = m_device->physical_device();

                auto props = VkPhysicalDeviceProperties{};
                vkGetPhysicalDeviceProperties(physical_device, &props);

                VkSwapchainKHR old_swapchain = m_swapchain;

                VkSurfaceCapabilitiesKHR surface_capabilities{};
                auto result = vkGetPhysicalDeviceSurfaceCapabilitiesKHR(physical_device, m_surface, &surface_capabilities);

                uint32_t surface_count{ 0 };
                result = vkGetPhysicalDeviceSurfaceFormatsKHR(physical_device, m_surface, &surface_count, nullptr);

                std::vector<VkSurfaceFormatKHR> surface_formats;
                surface_formats.resize(surface_count);

                result = vkGetPhysicalDeviceSurfaceFormatsKHR(physical_device, m_surface, &surface_count, surface_formats.data());

                uint32_t present_count{ 0 };
                vkGetPhysicalDeviceSurfacePresentModesKHR(physical_device, m_surface, &present_count, nullptr);

                std::vector<VkPresentModeKHR> present_modes;
                present_modes.resize(present_count);

                vkGetPhysicalDeviceSurfacePresentModesKHR(physical_device, m_surface, &present_count, present_modes.data());

                uint32_t                      desired_number_of_images = get_swap_count(surface_capabilities);
                VkSurfaceFormatKHR            desired_format = get_swap_format(surface_formats);
                VkExtent2D                    desired_extent = get_swap_extent(surface_capabilities);
                VkImageUsageFlags             desired_usage = get_swap_usage_flags(surface_capabilities);
                VkSurfaceTransformFlagBitsKHR desired_transform = get_swap_transform(surface_capabilities);
                VkPresentModeKHR              desired_present_mode = get_swap_present_mode(present_modes);

                if (static_cast<int>(desired_usage) == -1) {
                    return UMBRA_RESULT::UMBRA_FAIL;
                }
                if (static_cast<int>(desired_present_mode) == -1) {
                    return UMBRA_RESULT::UMBRA_FAIL;
                }

                VkSwapchainCreateInfoKHR swap_chain_create_info = {
                  VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR,  // VkStructureType                sType
                  nullptr,                                      // const void                    *pNext
                  0,                                            // VkSwapchainCreateFlagsKHR      flags
                  m_surface,                   // VkSurfaceKHR                   surface
                  desired_number_of_images,                     // uint32_t                       minImageCount
                  desired_format.format,                        // VkFormat                       imageFormat
                  desired_format.colorSpace,                    // VkColorSpaceKHR                imageColorSpace
                  desired_extent,                               // VkExtent2D                     imageExtent
                  1,                                            // uint32_t                       imageArrayLayers
                  desired_usage,                                // VkImageUsageFlags              imageUsage
                  VK_SHARING_MODE_EXCLUSIVE,                    // VkSharingMode                  imageSharingMode
                  0,                                            // uint32_t                       queueFamilyIndexCount
                  nullptr,                                      // const uint32_t                *pQueueFamilyIndices
                  desired_transform,                            // VkSurfaceTransformFlagBitsKHR  preTransform
                  VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR,            // VkCompositeAlphaFlagBitsKHR    compositeAlpha
                  desired_present_mode,                         // VkPresentModeKHR               presentMode
                  VK_TRUE,                                      // VkBool32                       clipped
                  old_swapchain                                // VkSwapchainKHR                 oldSwapchain
                };
                auto& families = m_device->family();
                VkBool32 supported{};
                vkGetPhysicalDeviceSurfaceSupportKHR(physical_device, families.graphics, m_surface, &supported);

                VK_CHECK_SUCCESS(vkCreateSwapchainKHR(device, &swap_chain_create_info, nullptr, &m_swapchain), "Unable to create Swapchain!");

                uint32_t image_count = 0;
                vkGetSwapchainImagesKHR(device, m_swapchain, &image_count, nullptr);

                m_images.resize(image_count);
                VK_CHECK_SUCCESS(vkGetSwapchainImagesKHR(device, m_swapchain, &image_count, m_images.data()), "Unable to get swapchain images!");
                /*
                auto command = m_device->command_pool()->allocate_cmd_buffer(VK_COMMAND_BUFFER_LEVEL_PRIMARY);
                VkCommandBufferBeginInfo command_info{};
                command_info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;

                vkBeginCommandBuffer(command, &command_info);
                auto queue = m_device->graphics_queue()->queue();
                for (VkImage image : m_images) {
                }
                vkEndCommandBuffer(command);
                VkSubmitInfo info{};
                info.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
                info.pNext = nullptr;
                info.commandBufferCount = 1;
                info.pCommandBuffers = &command;
                
                vkQueueSubmit(queue, 1, &info, nullptr);
                vkQueueWaitIdle(queue);
                //To-Do: Free command buffer
                //vkFreeCommandBuffers()
                */
                return UMBRA_RESULT::UMBRA_SUCCESS;
            }

            const VkFrame acquire_next_frame(){
                auto fence_pool = m_device->f_pool();
                auto semaphore_pool = m_device->s_pool();
                auto fences = fence_pool->get_span(m_fence_span);
                auto acquire_semaphores = semaphore_pool->get_span(m_semaphore_acquire_span);
                auto render_semaphores = semaphore_pool->get_span(m_semaphore_render_span);
                auto device = m_device->device();
                VkFrame frame{};
                frame.fence = fences[curr_idx];
                frame.acquire_sem = acquire_semaphores[curr_idx];
                frame.render_sem = render_semaphores[curr_idx];
                frame.device = device;
                curr_idx = (curr_idx + 1) % TBufferType;

                if (m_raw_window_handle) {
                    vkAcquireNextImageKHR(device, m_swapchain, UINT64_MAX, frame.acquire_sem, VK_NULL_HANDLE, &image_idx);
                }

                return frame;
            }

            VkResult present_frame(VkFrame frame) {
                auto queue = m_device->graphics_queue()->queue();
                VkPresentInfoKHR info{};
                info.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
                info.pSwapchains = &m_swapchain;
                info.pWaitSemaphores = &frame.render_sem;
                info.swapchainCount = 1;
                info.waitSemaphoreCount = 1;
                info.pImageIndices = &image_idx;
                
                return vkQueuePresentKHR(queue, &info);
            }

            const VkImage image() {
                return m_images[image_idx];
            }

        private:

            uint32_t get_swap_count(VkSurfaceCapabilitiesKHR& surface_capabilities) {
                uint32_t swap_image_count = surface_capabilities.minImageCount + 1;

                if ((surface_capabilities.maxImageCount > 0) &&
                    (swap_image_count > surface_capabilities.maxImageCount)) {
                    swap_image_count = surface_capabilities.maxImageCount;
                }

                return swap_image_count;
            }

            VkSurfaceFormatKHR get_swap_format(std::vector<VkSurfaceFormatKHR>& surface_formats) {
                // If the list contains only one entry with undefined format
                // it means that there are no preferred surface formats and any can be chosen
                if ((surface_formats.size() == 1) &&
                    (surface_formats[0].format == VK_FORMAT_UNDEFINED)) {
                    return{ VK_FORMAT_R8G8B8A8_UNORM, VK_COLORSPACE_SRGB_NONLINEAR_KHR };
                }

                // Check if list contains most widely used R8 G8 B8 A8 format
                // with nonlinear color space
                for (VkSurfaceFormatKHR& surface_format : surface_formats) {
                    if (surface_format.format == VK_FORMAT_R8G8B8A8_UNORM) {
                        return surface_format;
                    }
                }

                // Return the first format from the list
                return surface_formats[0];
            }

            VkExtent2D get_swap_extent(VkSurfaceCapabilitiesKHR& surface_capabilities) {
                // Special value of surface extent is width == height == -1
// If this is so we define the size by ourselves but it must fit within defined confines
                if (surface_capabilities.currentExtent.width == -1) {
                    VkExtent2D swap_chain_extent = { 640, 480 };
                    if (swap_chain_extent.width < surface_capabilities.minImageExtent.width) {
                        swap_chain_extent.width = surface_capabilities.minImageExtent.width;
                    }
                    if (swap_chain_extent.height < surface_capabilities.minImageExtent.height) {
                        swap_chain_extent.height = surface_capabilities.minImageExtent.height;
                    }
                    if (swap_chain_extent.width > surface_capabilities.maxImageExtent.width) {
                        swap_chain_extent.width = surface_capabilities.maxImageExtent.width;
                    }
                    if (swap_chain_extent.height > surface_capabilities.maxImageExtent.height) {
                        swap_chain_extent.height = surface_capabilities.maxImageExtent.height;
                    }
                    return swap_chain_extent;
                }

                // Most of the cases we define size of the swap_chain images equal to current window's size
                return surface_capabilities.currentExtent;
            }

            VkImageUsageFlagBits get_swap_usage_flags(VkSurfaceCapabilitiesKHR& surface_capabilities) {
                // Color attachment flag must always be supported
                // We can define other usage flags but we always need to check if they are supported
                if (surface_capabilities.supportedUsageFlags & VK_IMAGE_USAGE_TRANSFER_DST_BIT) {
                    return static_cast<VkImageUsageFlagBits>(VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT);
                }
                LOG(INFO) << "VK_IMAGE_USAGE_TRANSFER_DST image usage is not supported by the swap chain!" << std::endl
                    << "Supported swap chain's image usages include:" << std::endl
                    << (surface_capabilities.supportedUsageFlags & VK_IMAGE_USAGE_TRANSFER_SRC_BIT ? "    VK_IMAGE_USAGE_TRANSFER_SRC\n" : "")
                    << (surface_capabilities.supportedUsageFlags & VK_IMAGE_USAGE_TRANSFER_DST_BIT ? "    VK_IMAGE_USAGE_TRANSFER_DST\n" : "")
                    << (surface_capabilities.supportedUsageFlags & VK_IMAGE_USAGE_SAMPLED_BIT ? "    VK_IMAGE_USAGE_SAMPLED\n" : "")
                    << (surface_capabilities.supportedUsageFlags & VK_IMAGE_USAGE_STORAGE_BIT ? "    VK_IMAGE_USAGE_STORAGE\n" : "")
                    << (surface_capabilities.supportedUsageFlags & VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT ? "    VK_IMAGE_USAGE_COLOR_ATTACHMENT\n" : "")
                    << (surface_capabilities.supportedUsageFlags & VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT ? "    VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT\n" : "")
                    << (surface_capabilities.supportedUsageFlags & VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT ? "    VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT\n" : "")
                    << (surface_capabilities.supportedUsageFlags & VK_IMAGE_USAGE_INPUT_ATTACHMENT_BIT ? "    VK_IMAGE_USAGE_INPUT_ATTACHMENT" : "")
                    << std::endl;
                return static_cast<VkImageUsageFlagBits>(-1);
            }


            VkSurfaceTransformFlagBitsKHR get_swap_transform(VkSurfaceCapabilitiesKHR& surface_capabilities) {
                // Sometimes images must be transformed before they are presented (i.e. due to device's orienation
                // being other than default orientation)
                // If the specified transform is other than current transform, presentation engine will transform image
                // during presentation operation; this operation may hit performance on some platforms
                // Here we don't want any transformations to occur so if the identity transform is supported use it
                // otherwise just use the same transform as current transform
                if (surface_capabilities.supportedTransforms & VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR) {
                    return VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR;
                }
                else {
                    return surface_capabilities.currentTransform;
                }
            }

            VkPresentModeKHR get_swap_present_mode(std::vector<VkPresentModeKHR>& present_modes) {
                // FIFO present mode is always available
                // MAILBOX is the lowest latency V-Sync enabled mode (something like triple-buffering) so use it if available
                for (VkPresentModeKHR& present_mode : present_modes) {
                    if (present_mode == VK_PRESENT_MODE_MAILBOX_KHR) {
                        return present_mode;
                    }
                }
                for (VkPresentModeKHR& present_mode : present_modes) {
                    if (present_mode == VK_PRESENT_MODE_FIFO_KHR) {
                        return present_mode;
                    }
                }
                std::cout << "FIFO present mode is not supported by the swap chain!" << std::endl;
                return static_cast<VkPresentModeKHR>(-1);
            }
            uint32_t image_idx = 0;
            uint32_t curr_idx = 0;
            umbra_span m_fence_span;
            umbra_span m_semaphore_acquire_span;
            umbra_span m_semaphore_render_span;
            VkSurfaceKHR m_surface{ VK_NULL_HANDLE };
            VkSwapchainKHR m_swapchain{ VK_NULL_HANDLE };
            void* m_raw_window_handle{nullptr};
            std::shared_ptr<vulkan_device> m_device;
            std::vector<VkImage> m_images;
        };
}
#endif //UMBRA_VISUALIZATION_VULKAN_SWAPCHAIN_H
