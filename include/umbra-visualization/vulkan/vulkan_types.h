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

    struct shadow_mapping_uniform {
        alignas(16) glm::mat4 view_projection;
    };

    struct scene_uniform{
        alignas(16) glm::mat4 view;
        alignas(16) glm::mat4 projection;
    };
    struct trf_uniform {
        alignas(16) glm::mat4 trf;
    };
    struct lighting_uniform{
        alignas(16) glm::vec3 eye_pos;
        alignas(16) glm::vec3 light_pos;
        alignas(16) glm::vec3 light_color;
    };

    struct tess_level_uniform {
        alignas(4) int level;
    };

    struct model_pc {
        uint32_t trf_index;
        uint32_t texture_index;
    };

    struct VkFrame{
        VkFence fence{VK_NULL_HANDLE};
        VkSemaphore wait_sem{VK_NULL_HANDLE};
        VkSemaphore signal_sem{VK_NULL_HANDLE};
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
        VkSampler sampler{ VK_NULL_HANDLE };
        uint32_t width, height;
        uint32_t layers;
        uint32_t levels;
        VkImageLayout layout;
        VkDescriptorImageInfo descriptor_info() {
            VkDescriptorImageInfo info{};
            info.sampler = sampler;
            info.imageView = view;
            info.imageLayout = layout;
            return info;
        }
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
