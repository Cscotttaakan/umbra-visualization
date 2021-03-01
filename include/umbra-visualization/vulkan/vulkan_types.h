//
// Created by Craig Scott on 12/6/20.
//

#ifndef UMBRA_VISUALIZATION_VULKAN_TYPES_H
#define UMBRA_VISUALIZATION_VULKAN_TYPES_H
#include "umbra-visualization/core/umbra_types.h"
#include "umbra-visualization/geometry/mesh.h"
#include "VulkanMemoryAllocator/src/vk_mem_alloc.h"
#include "umbra-visualization/core/utility.h"
#include <memory>
#ifdef __APPLE__
//TO-DO: Fix me
#define VK_USE_PLATFORM_IOS_MVK
#include <vulkan/vulkan_ios.h>
#elif _WIN32
#define VK_USE_PLATFORM_WIN32_KHR
#include <vulkan/vulkan_win32.h>
#endif
#include "vulkan/vulkan.h"
namespace umbra::vulkan::utility {
    bool VK_CHECK_SUCCESS(VkResult result, std::string fail_message);
    bool VK_CHECK_SUCCESS(VkResult result);
}

namespace umbra::vulkan{
    using namespace umbra::geometry;
    using namespace umbra::utility;

    struct scene_uniform{
        alignas(16) glm::mat4 model;
        alignas(16) glm::mat4 view;
        alignas(16) glm::mat4 projection;
    };

    struct lighting_uniform{
        glm::vec4 eye_pos;
        glm::vec4 light_pos;
        glm::vec4 light_color;
    };

    struct VkFrame{
        VkFence fence{VK_NULL_HANDLE};
        VkSemaphore acquire_sem{VK_NULL_HANDLE};
        VkSemaphore render_sem{VK_NULL_HANDLE};
        VkDevice device{ nullptr };
        void wait(){
            if(device) {
                vkWaitForFences(device, 1, &fence, VK_TRUE, UINT64_MAX);
                vkResetFences(device, 1, &fence);
            }
        }
    private:
    };

    struct VkTexture{
        VkImage image;
        VmaAllocation allocation;
        VkImageView view;
        uint32_t width, height;
        uint32_t layers;
        uint32_t levels;
    };


    template <typename TVertexType>
    static VkVertexInputBindingDescription get_binding_description() {
        VkVertexInputBindingDescription bindingDescription{};
        bindingDescription.binding = 0;
        bindingDescription.stride = sizeof(TVertexType);
        bindingDescription.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;

        return bindingDescription;
    }
}
#endif //UMBRA_VISUALIZATION_VULKAN_TYPES_H
