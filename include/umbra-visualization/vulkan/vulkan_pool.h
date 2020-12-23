//
// Created by Craig Scott on 12/7/20.
//

#ifndef UMBRA_VISUALIZATION_VULKAN_POOL_H
#define UMBRA_VISUALIZATION_VULKAN_POOL_H
#include "umbra-visualization/core/umbra_types.h"
#include <vulkan/vulkan.h>
#include <span>
namespace umbra::vulkan {
    using namespace umbra::core;
    class command_buffer_pool {
    public:
        command_buffer_pool() = default;
        command_buffer_pool(VkDevice *device, int queue_family_index);
        void destroy();
        VkCommandBuffer allocate_cmd_buffer(VkCommandBufferLevel level);
        void reset();

    private:
        VkCommandPool m_pool{VK_NULL_HANDLE};
        VkDevice* m_device{nullptr};
    };

    class VkFenceScoped{
    public:
        VkFenceScoped(VkFence fence, VkDevice* device) : m_fence(fence), m_device(device){}
        VkFenceScoped() = delete;
        VkFenceScoped(const VkFenceScoped& fence) = delete;
        VkFenceScoped(VkFenceScoped&& fence) noexcept{
            m_device = fence.m_device;
            m_fence = fence.m_fence;
            fence.m_device = VK_NULL_HANDLE;
            fence.m_fence = VK_NULL_HANDLE;
        }
        VkFenceScoped& operator=(const VkFenceScoped& fence) = delete;
        VkFenceScoped& operator=(VkFenceScoped&& fence) noexcept{
            m_device = fence.m_device;
            m_fence = fence.m_fence;
            fence.m_device = VK_NULL_HANDLE;
            fence.m_fence = VK_NULL_HANDLE;
            return *this;
        }
        ~VkFenceScoped(){
            if(m_device && m_fence)
                vkDestroyFence(*m_device, m_fence, nullptr);
        }
        VkFence get()const{ return m_fence;};
        VkResult wait(){
            return vkWaitForFences(*m_device, 1, &m_fence, false, UINT64_MAX);
        }
    private:
        VkDevice* m_device{nullptr};
        VkFence m_fence{VK_NULL_HANDLE};
    };
    class fence_pool{
    public:
        fence_pool(VkDevice* device) : m_device(device){}
        void destroy();
        umbra_span allocate_fences(uint32_t num_fences);
        umbra_span allocate_fence();
        void reallocate_fences(const umbra_span span, VkFenceCreateFlagBits fence_flags);
        void reallocate_fence(VkFence& fence);
        void deallocate_fences(const umbra_span span);
        void deallocate_fence(VkFence& fence);
        void reset_fences(const umbra_span span);
        void reset_fence(VkFence& fence);
        std::span<VkFence> get_fences(const umbra_span span);
        VkFenceScoped generate_scoped_fence();

    private:
        std::vector<VkFence> m_fences;
        VkDevice* m_device;
    };

    class semaphore_pool{
    public:
        semaphore_pool(VkDevice* device) : m_device(device){}
        umbra_span allocate_semaphores(uint32_t num_semaphores);
        umbra_span allocate_semaphore(VkFenceCreateFlagBits fence_flags);
    private:
        std::vector<VkSemaphore> m_semaphores;
        VkDevice* m_device;
    };
}

#endif //UMBRA_VISUALIZATION_VULKAN_POOL_H
