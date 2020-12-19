//
// Created by Craig Scott on 12/7/20.
//

#ifndef UMBRA_VISUALIZATION_VULKAN_POOL_H
#define UMBRA_VISUALIZATION_VULKAN_POOL_H
#include <vulkan/vulkan.h>
namespace umbra::vulkan {
    class command_buffer_pool {
    public:
        command_buffer_pool() = default;
        command_buffer_pool(VkDevice *device, int queue_family_index);
        ~command_buffer_pool();
        VkCommandBuffer allocate_cmd_buffer(VkCommandBufferLevel level);
        void reset();

    private:
        VkCommandPool m_pool{VK_NULL_HANDLE};
        VkDevice* m_device{nullptr};
    };
}

#endif //UMBRA_VISUALIZATION_VULKAN_POOL_H
