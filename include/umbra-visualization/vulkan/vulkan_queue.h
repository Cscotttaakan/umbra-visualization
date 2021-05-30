//
// Created by Craig Scott on 12/6/20.
//

#ifndef UMBRA_VISUALIZATION_VULKAN_QUEUE_H
#define UMBRA_VISUALIZATION_VULKAN_QUEUE_H
#include "umbra-visualization/vulkan/vulkan_sync.h"
#include <vulkan/vulkan.h>
#include <vector>
//Queue that contains vulkan commands to be executed.

namespace umbra::vulkan{
    class command_queue{
    public:
        command_queue() = default;
        command_queue(VkDevice* device, int queue_index) noexcept;
        ~command_queue() = default;
        void enqueue(VkCommandBuffer command);
        void execute_batch(VkFrame& frame, VkPipelineStageFlagBits pipe_stage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT);
        void execute_batch();
        void execute_cmd_blocking(VkCommandBuffer cmd, std::shared_ptr<VkFencePool> f_pool);
        VkQueue queue() { return m_queue; }

    private:
        std::vector<VkCommandBuffer> m_batch_buffers;
        VkQueue m_queue{VK_NULL_HANDLE};
        VkDevice* m_device{nullptr};
    };
}

#endif //UMBRA_VISUALIZATION_VULKAN_QUEUE_H
