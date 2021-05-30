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

    void command_queue::execute_batch(VkFrame& frame, VkPipelineStageFlagBits pipe_stage){
        if (m_batch_buffers.size() > 0) {

            auto& fence = frame.fence;
            auto& wait_sem = frame.wait_sem;
            auto& signal_sem = frame.signal_sem;

            VkPipelineStageFlags dst_stage = pipe_stage;
            //TO-DO: Wait before submit
            VkSubmitInfo submit_info{};
            submit_info.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
            submit_info.pNext = nullptr;
            submit_info.commandBufferCount = m_batch_buffers.size();
            submit_info.pCommandBuffers = m_batch_buffers.data();
            submit_info.pWaitSemaphores = &wait_sem;
            submit_info.pWaitDstStageMask = &dst_stage;
            submit_info.pSignalSemaphores = &signal_sem;
            submit_info.signalSemaphoreCount = 1;
            submit_info.waitSemaphoreCount = 1;

            vkQueueSubmit(m_queue, 1, &submit_info, fence);
            m_batch_buffers.clear();

            std::swap(frame.wait_sem, frame.signal_sem);
            frame.wait();
        }
    }

    void command_queue::execute_batch() {
        if (m_batch_buffers.size() > 0) {
            VkPipelineStageFlags dst_stage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
            //TO-DO: Wait before submit
            VkSubmitInfo submit_info{};
            submit_info.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
            submit_info.pNext = nullptr;
            submit_info.commandBufferCount = m_batch_buffers.size();
            submit_info.pCommandBuffers = m_batch_buffers.data();
            submit_info.pWaitSemaphores = nullptr;
            submit_info.pWaitDstStageMask = nullptr;
            submit_info.pSignalSemaphores = nullptr;
            submit_info.signalSemaphoreCount = 0;
            submit_info.waitSemaphoreCount = 0;

            vkQueueSubmit(m_queue, 1, &submit_info, VK_NULL_HANDLE);
            m_batch_buffers.clear();
        }
    }

    void command_queue::execute_cmd_blocking(VkCommandBuffer cmd, std::shared_ptr<VkFencePool> f_pool){
        auto fence = f_pool->generate_scoped_fence();
        VkSubmitInfo submit_info{};
        submit_info.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
        submit_info.pNext = nullptr;
        submit_info.waitSemaphoreCount = 0;
        submit_info.pWaitSemaphores = nullptr;
        submit_info.pCommandBuffers = &cmd;
        submit_info.commandBufferCount = 1;
        submit_info.pSignalSemaphores = nullptr;
        submit_info.signalSemaphoreCount = 0;

        vkQueueSubmit(m_queue, 1, &submit_info, fence.get());
        fence.wait();
    }
}
