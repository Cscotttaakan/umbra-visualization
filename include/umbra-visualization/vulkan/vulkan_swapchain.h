//
// Created by Craig Scott on 12/27/20.
//

#ifndef UMBRA_VISUALIZATION_VULKAN_SWAPCHAIN_H
#define UMBRA_VISUALIZATION_VULKAN_SWAPCHAIN_H
#include <core/umbra_types.h>
#include <vulkan/vulkan_types.h>
#include <vulkan/vulkan_pool.h>
#include <vulkan/vulkan_device.h>
namespace umbra::vulkan {
    using namespace core;
    template<swapchain_type TSwapType, buffer_type TBufferType>
        class vulkan_swapchain {
        public:
            vulkan_swapchain(std::shared_ptr<vulkan_device> device) : m_device(device) {
                auto fence_pool = m_device->f_pool();
                auto semaphore_pool = device->s_pool();
                m_frame_span = fence_pool->allocate_fences(TBufferType);
            }

            const VkFrame acquire_next_frame(){
                auto fence_pool = m_device->f_pool();
                auto fences = fence_pool->get_fences(m_frame_span);
                VkFrame frame{};
                frame.fence = fences[curr_idx];
                curr_idx = (curr_idx + 1) % TBufferType;
                return frame;
            }

        private:
            uint32_t curr_idx = 0;
            umbra_span m_frame_span;
            std::shared_ptr<vulkan_device> m_device;
        };
}
#endif //UMBRA_VISUALIZATION_VULKAN_SWAPCHAIN_H
