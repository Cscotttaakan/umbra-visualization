//
// Created by Craig Scott on 12/6/20.
//

#include "umbra-visualization/vulkan/vulkan_queue.h"

namespace umbra::vulkan{
    command_queue::command_queue(VkDevice *device, int queue_index) noexcept{
        m_device = device;
        vkGetDeviceQueue(*device, queue_index, 0, &m_queue);
    }
}
