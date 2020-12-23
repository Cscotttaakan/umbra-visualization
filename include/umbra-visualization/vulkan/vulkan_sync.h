//
// Created by Craig Scott on 12/20/20.
//

#ifndef UMBRA_VISUALIZATION_VULKAN_SYNC_H
#define UMBRA_VISUALIZATION_VULKAN_SYNC_H
#include "core/umbra_types.h"
#include "vulkan/vulkan_types.h"
#include "vulkan/vulkan_pool.h"
#include <array>
namespace umbra::vulkan{
    using namespace core;
    using namespace utility;
    //TO-DO: Allow to be single or double buffer
    template<core::buffer_type type>
    class vulkan_ring_frame_pool{
    public:
        vulkan_ring_frame_pool(std::shared_ptr<fence_pool> fence_pool, std::shared_ptr<semaphore_pool> semaphore_pool) : m_fence_pool(fence_pool), m_semaphore_pool(semaphore_pool){
            m_frame_span = m_fence_pool->allocate_fences(type);
            auto fences = m_fence_pool->get_fences(m_frame_span);
            for(auto idx = 0; idx < type; ++idx){
                m_frames[idx].fence = fences[idx];
            }
        }

        const VkFrame acquire_next_frame(){
            const auto frame = m_frames[curr_idx];
            curr_idx = (curr_idx + 1 ) % type;
            return frame;
        }

    private:
        std::array<VkFrame, type> m_frames;
        uint32_t curr_idx = 0;
        umbra_span m_frame_span;
        std::shared_ptr<fence_pool> m_fence_pool;
        std::shared_ptr<semaphore_pool> m_semaphore_pool;
    };
}
#endif //UMBRA_VISUALIZATION_VULKAN_SYNC_H
