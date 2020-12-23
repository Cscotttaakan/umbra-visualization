//
// Created by Craig Scott on 12/6/20.
//

#include "umbra-visualization/vulkan/vulkan_queue.h"

namespace umbra::vulkan{
    command_queue::command_queue(VkDevice *device, int queue_index) noexcept{
        m_device = device;
        vkGetDeviceQueue(*device, queue_index, 0, &m_queue);
    }
    void command_queue::enqueue(VkCommandBuffer command){
        m_batch_buffers.push_back(command);
    }
    void command_queue::execute(VkFrame frame){
        auto fence = frame.fence;
        auto wait_sem = frame.wait;
        auto signal_sem = frame.signal;

        //TO-DO: Wait before submit
        VkSubmitInfo submit_info{};
        submit_info.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
        submit_info.pNext = nullptr;
        submit_info.commandBufferCount = m_batch_buffers.size();
        submit_info.pCommandBuffers = m_batch_buffers.data();
        submit_info.pWaitSemaphores = nullptr;
        submit_info.pWaitDstStageMask = nullptr;
        submit_info.signalSemaphoreCount = 0;
        submit_info.waitSemaphoreCount = 0;

        vkQueueSubmit(m_queue, 1, &submit_info, fence);
        m_batch_buffers.clear();
    }

    void command_queue::execute_cmd(VkCommandBuffer cmd, fence_pool f_pool, command_buffer_pool cmd_pool){

    }
}
