//
// Created by Craig Scott on 12/7/20.
//
#include "umbra-visualization/vulkan/vulkan_types.h"
#include "umbra-visualization/vulkan/vulkan_pool.h"

//Command buffer pool
namespace umbra::vulkan{
    using namespace utility;
    command_buffer_pool::command_buffer_pool(VkDevice* device, int queue_family_index){
        m_device = device;
        VkCommandPoolCreateInfo cmd_pool_info = {};
        cmd_pool_info.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
        cmd_pool_info.pNext = NULL;
        cmd_pool_info.queueFamilyIndex = queue_family_index;
        cmd_pool_info.flags = 0;
        auto result = vkCreateCommandPool(*m_device,&cmd_pool_info, nullptr, &m_pool);
        VK_CHECK_SUCCESS(result, "Unable to create command pool.");
    }

    void command_buffer_pool::destroy() {
        if(m_pool && m_device)
            vkDestroyCommandPool(*m_device, m_pool, nullptr);
    }

    VkCommandBuffer command_buffer_pool::allocate_cmd_buffer(VkCommandBufferLevel level){
        VkCommandBuffer cmd{VK_NULL_HANDLE};

        VkCommandBufferAllocateInfo info = {};
        info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
        info.pNext = NULL;
        info.commandPool = m_pool;
        info.level = level;
        info.commandBufferCount = 1;
        auto result = vkAllocateCommandBuffers(*m_device, &info, &cmd);
        VK_CHECK_SUCCESS(result, "Unable to create command buffer.");
        return cmd;
    }

    void command_buffer_pool::reset(){
        auto result = vkResetCommandPool(*m_device, m_pool, VK_COMMAND_POOL_RESET_RELEASE_RESOURCES_BIT);
        VK_CHECK_SUCCESS(result, "Unable to reset command pool.");
    }
}

//Fence pool
namespace umbra::vulkan{
    void fence_pool::destroy(){
        for(auto fence : m_fences){
            vkDestroyFence(*m_device, fence, nullptr);
        }
    }
    umbra_span fence_pool::allocate_fences(uint32_t num_fences){
        VkFenceCreateInfo info{};
        info.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
        info.flags = 0;
        info.pNext = nullptr;

        std::vector<VkFence> fences{num_fences, VK_NULL_HANDLE};
        vkCreateFence(*m_device, &info, nullptr, fences.data());
        const uint32_t span_begin = m_fences.size();
        const uint32_t span_width = num_fences;
        m_fences.insert(m_fences.end(), fences.begin(), fences.end());
        return umbra_span{span_begin, span_width};
    }
    umbra_span fence_pool::allocate_fence(){
        VkFenceCreateInfo info{};
        info.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
        info.flags = 0;
        info.pNext = nullptr;

        VkFence fence{VK_NULL_HANDLE};
        vkCreateFence(*m_device, &info, nullptr, &fence);
        const uint32_t span_begin = m_fences.size();
        const uint32_t span_width = 1;
        m_fences.push_back(fence);
        return umbra_span{span_begin, span_width};
    }
    void reallocate_fences(std::span<VkFence>& fences, VkFenceCreateFlagBits fence_flags);
    void reallocate_fence(VkFence& fence);
    void deallocate_fences(std::span<VkFence>& fences);
    void deallocate_fence(VkFence& fence);
    void reset_fences(std::span<VkFence>& fences);
    void reset_fence(VkFence& fence);

    VkFenceScoped fence_pool::generate_scoped_fence(){
        VkFenceCreateInfo info{};
        info.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
        info.flags = 0;
        info.pNext = nullptr;

        VkFence fence{VK_NULL_HANDLE};
        vkCreateFence(*m_device, &info, nullptr, &fence);
        return VkFenceScoped(fence,m_device);
    }

    std::span<VkFence> fence_pool::get_fences(const umbra_span span){
        return std::span<VkFence>(m_fences).subspan(span.span_start, span.span_width);
    }
}