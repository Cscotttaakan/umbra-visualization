//
// Created by Craig Scott on 11/27/20.
//

#ifndef UMBRA_VISUALIZATION_VULKAN_DEVICE_H
#define UMBRA_VISUALIZATION_VULKAN_DEVICE_H


#include "umbra-visualization/graphics/device.h"
#include "umbra-visualization/vulkan/vulkan_queue.h"
#include "umbra-visualization/vulkan/vulkan_pool.h"
//#include "umbra-visualization/vulkan/vulkan_render_graph.h"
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

//class vulkan_render_graph;
class vulkan_device : public graphics::device{
public:
    virtual ~vulkan_device() override;
    virtual core::UMBRA_RESULT init() override;
    virtual core::UMBRA_RESULT deinit() override;

    template <typename TBufferType>
    VkUniformBuffer<TBufferType> create_uniform_buffer(size_t buffer_size){
        VkUniformBuffer<TBufferType> buffer;
        buffer.allocator = &m_allocator;
        VkBufferCreateInfo buffer_info{};
        buffer_info.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
        buffer_info.pNext = nullptr;
        buffer_info.flags = 0;
        buffer_info.size = buffer.stride * buffer_size;
        buffer_info.usage = VkBufferUsageFlagBits::VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT;
        buffer_info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

        VmaAllocationCreateInfo allocation_info{};
        allocation_info.requiredFlags = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT;
        allocation_info.preferredFlags = VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
        allocation_info.flags = VMA_ALLOCATION_CREATE_MAPPED_BIT;

        auto result = vmaCreateBuffer(m_allocator, &buffer_info, &allocation_info, &buffer.buffer, &buffer.allocation, nullptr);
        return buffer;
    }

    template <typename TVertexType> 
    VkMeshBuffer<TVertexType> create_vertex_buffer(std::vector<TVertexType>& vertex_buffer) {

    }
    static core::UMBRA_RESULT create_instance(VkInstance* instance, VkDebugUtilsMessengerEXT* messenger);
    static core::UMBRA_RESULT create_device(VkInstance* instance, VkDevice* logical_device, VkPhysicalDevice* physical_device, VkQueueFamilyIndices* indices);
    static std::optional<std::vector<VkPhysicalDevice>> query_gpus(VkInstance* instance);
    static core::UMBRA_RESULT create_allocator(VkInstance* instance, VkDevice* device, VkPhysicalDevice* physical_device, VmaAllocator* allocator);
    static void insert_image_memory_barrier(
            VkCommandBuffer cmdbuffer,
            VkImage image,
            VkAccessFlags srcAccessMask,
            VkAccessFlags dstAccessMask,
            VkImageLayout oldImageLayout,
            VkImageLayout newImageLayout,
            VkPipelineStageFlags srcStageMask,
            VkPipelineStageFlags dstStageMask,
            VkImageSubresourceRange subresourceRange);

    VkInstance instance(){return m_instance;}
    VkDevice device(){return m_device;}
    VkPhysicalDevice physical_device(){return m_physical_device;}
    VmaAllocator allocator(){return m_allocator;}
    VkQueueFamilyIndices& family() { return m_families; }
    std::shared_ptr<VkFencePool> f_pool(){return m_fence_pool;}
    std::shared_ptr<VkSemaphorePool> s_pool(){ return m_semaphore_pool;}
    std::shared_ptr<command_queue> graphics_queue(){ return m_graphics_queue;}
    std::shared_ptr<command_buffer_pool> command_pool() {return m_command_pool;}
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
    std::shared_ptr<VkFencePool> m_fence_pool;
    std::shared_ptr<VkSemaphorePool> m_semaphore_pool;
    std::shared_ptr<VkImageViewPool> m_image_view_pool;
    bool m_initialized{false};
};

}

#endif //UMBRA_VISUALIZATION_VULKAN_DEVICE_H
