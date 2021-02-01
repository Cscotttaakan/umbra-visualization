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

    
}