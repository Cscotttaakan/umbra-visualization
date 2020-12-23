//
// Created by Craig Scott on 11/27/20.
//

#ifndef UMBRA_VISUALIZATION_VULKAN_DEVICE_H
#define UMBRA_VISUALIZATION_VULKAN_DEVICE_H

#include "vulkan/vulkan.h"
#include "umbra-visualization/graphics/device.h"
#include "umbra-visualization/vulkan/vulkan_queue.h"
#include "umbra-visualization/vulkan/vulkan_pool.h"
#include "umbra-visualization/vulkan/vulkan_render_graph.h"
#include "umbra-visualization/vulkan/vulkan_sync.h"
#include "VulkanMemoryAllocator/src/vk_mem_alloc.h"
#include <optional>
#include <unordered_map>
#include <memory>
namespace umbra::vulkan {
    struct VkQueueFamilyIndices{
        int compute{-1};
        int transfer{-1};
        int graphics{-1};
        int present{-1};
    };
class vulkan_device : public graphics::device{
public:
    virtual ~vulkan_device() override;
    virtual core::UMBRA_RESULT init() override;
    virtual core::UMBRA_RESULT deinit() override;

    static core::UMBRA_RESULT create_instance(VkInstance* instance, VkDebugUtilsMessengerEXT* messenger);
    static core::UMBRA_RESULT create_device(VkInstance* instance, VkDevice* logical_device, VkPhysicalDevice* physical_device, VkQueueFamilyIndices* indices);
    static std::optional<std::vector<VkPhysicalDevice>> query_gpus(VkInstance* instance);
    static core::UMBRA_RESULT create_allocator(VkInstance* instance, VkDevice* device, VkPhysicalDevice* physical_device, VmaAllocator* allocator);
private:
    void populate_queues(VkQueueFamilyIndices* indices, std::shared_ptr<command_queue> queue);
    VkDebugUtilsMessengerEXT m_vulkan_debug_messenger;
    VkInstance m_instance {VK_NULL_HANDLE};
    VkDevice m_device{VK_NULL_HANDLE};
    VkPhysicalDevice m_physical_device{VK_NULL_HANDLE};
    VkQueueFamilyIndices m_families;
    VmaAllocator m_allocator;
    std::shared_ptr<command_queue> m_graphics_queue;
    std::shared_ptr<command_buffer_pool> m_command_pool;
    std::shared_ptr<fence_pool> m_fence_pool;
    std::shared_ptr<semaphore_pool> m_semaphore_pool;
    std::shared_ptr<vulkan_render_graph> m_render_graph;
    std::shared_ptr<vulkan_ring_frame_pool<buffer_type::TRIPLE_BUFFER>> m_frame_pool;
    bool m_initialized{false};
};
}

#endif //UMBRA_VISUALIZATION_VULKAN_DEVICE_H
