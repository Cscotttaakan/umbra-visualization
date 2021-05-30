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
    using namespace umbra::vulkan::utility;
    template <int TBufferCount>
    class command_buffer_pool {
    public:
        command_buffer_pool() = default;
        VkCommandBuffer cycle() {
            VkCommandBuffer curr_command = m_ring_buffer[m_cycle];
            m_cycle = (m_cycle + 1) % TBufferCount;
            return curr_command;
        }
        command_buffer_pool(VkDevice* device, int queue_family_index) {
            m_device = device;
            VkCommandPoolCreateInfo cmd_pool_info = {};
            cmd_pool_info.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
            cmd_pool_info.pNext = NULL;
            cmd_pool_info.queueFamilyIndex = queue_family_index;
            cmd_pool_info.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
            auto result = vkCreateCommandPool(*m_device, &cmd_pool_info, nullptr, &m_pool);
            for (uint32_t i = 0; i < TBufferCount; ++i) {
                m_ring_buffer.push_back(allocate_cmd_buffer(VK_COMMAND_BUFFER_LEVEL_PRIMARY));
            }
            VK_CHECK_SUCCESS(result, "Unable to create command pool.");
        }

        void destroy() {
            if (m_pool && m_device)
                vkDestroyCommandPool(*m_device, m_pool, nullptr);
        }

        VkCommandBuffer allocate_cmd_buffer(VkCommandBufferLevel level) {
            VkCommandBuffer cmd{ VK_NULL_HANDLE };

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

        void reset() {
            auto result = vkResetCommandPool(*m_device, m_pool, VK_COMMAND_POOL_RESET_RELEASE_RESOURCES_BIT);
            VK_CHECK_SUCCESS(result, "Unable to reset command pool.");
        }

    private:
        uint32_t m_cycle{ 0 };
        VkCommandPool m_pool{VK_NULL_HANDLE};
        VkDevice* m_device{nullptr};
        std::vector<VkCommandBuffer> m_ring_buffer;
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


    template <class TPoolType, class TPoolTypeCreateInfo>
    class vulkan_pool {
    public:
        vulkan_pool() = default;
        umbra_span allocate(uint32_t num, TPoolTypeCreateInfo create_info) {
            std::vector<TPoolType> pool_data{ num };
            for (auto& data : pool_data) {
                func_allocate(m_device, &data, create_info);
            }
            const uint32_t span_begin = m_data.size();
            const uint32_t span_width = num;
            m_data.insert(m_data.end(), pool_data.begin(), pool_data.end());
            return umbra_span{ span_begin, span_width };
        }
        umbra_span allocate(TPoolTypeCreateInfo create_info) {
            TPoolType pool_data;
            func_allocate(m_device, &pool_data, create_info);
            const uint32_t span_begin = m_data.size();
            const uint32_t span_width = 1;
            m_data.push_back();
            return umbra_span{ span_begin, span_width };
        }
        void reallocate(const umbra_span span);
        void reallocate(TPoolType& fence);
        void deallocate(const umbra_span span);
        void deallocate(TPoolType& type);
        void reset(const umbra_span span);
        void reset(TPoolType& type);

        std::span<TPoolType> get_span(const umbra_span span) {
            return std::span<TPoolType>(m_data).subspan(span.span_start, span.span_width);
        }
        void destroy() {
            if (m_device) {
                for (auto& data : m_data) {
                    func_deallocate(m_device, &data);
                }
            }
        }
        std::span<TPoolType> get(const umbra_span span);
    protected:
        std::function<void(VkDevice*, TPoolType*, TPoolTypeCreateInfo&)> func_allocate;
        std::function<void(VkDevice*, TPoolType*)> func_deallocate;

        std::vector<TPoolType> m_data;
        VkDevice* m_device;
    };

    using vulkan_fence_pool = vulkan_pool<VkFence, VkFenceCreateInfo>;

    class VkFencePool : public vulkan_fence_pool {
    public:
        VkFencePool() = default;
        VkFencePool(VkDevice* device){
            m_device = device;
            func_allocate = [](VkDevice* device, VkFence* fence, VkFenceCreateInfo& info) {
                vkCreateFence(*device, &info, nullptr, fence);
            };

            func_deallocate = [](VkDevice* device, VkFence* fence) {
                if (device) {
                    vkDestroyFence(*device, *fence, nullptr);
                    *fence = VK_NULL_HANDLE;
                }
            };
        }

        static VkFenceCreateInfo create_info() {
            VkFenceCreateInfo info{};
            info.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
            info.flags = 0;
            info.pNext = nullptr;
            return info;
        }

        VkFenceScoped generate_scoped_fence() {
            VkFenceCreateInfo info = create_info();
            VkFence fence{ VK_NULL_HANDLE };
            func_allocate(m_device, &fence, info);
            return VkFenceScoped(fence, m_device);
        }
    };

    using vulkan_semaphore_pool = vulkan_pool<VkSemaphore, VkSemaphoreCreateInfo>;

    class VkSemaphorePool : public vulkan_semaphore_pool{
    public:
        VkSemaphorePool() = default;
        VkSemaphorePool(VkDevice* device) {
            m_device = device;
            func_allocate = [](VkDevice* device, VkSemaphore* semaphore, VkSemaphoreCreateInfo& info) {
                vkCreateSemaphore(*device, &info, nullptr, semaphore);
            };

            func_deallocate = [](VkDevice* device, VkSemaphore* semaphore) {
                if (device) {
                    vkDestroySemaphore(*device, *semaphore, nullptr);
                    *semaphore = VK_NULL_HANDLE;
                }
            };
        }

        static VkSemaphoreCreateInfo create_info() {
            VkSemaphoreCreateInfo create_info{};
            create_info.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
            create_info.pNext = nullptr;
            create_info.flags = 0;
            return create_info;
        }

    private:
    };

    using vulkan_image_view_pool = vulkan_pool<VkImageView, VkImageViewCreateInfo>;
    class VkImageViewPool : public vulkan_image_view_pool {
    public:
        VkImageViewPool() = default;
        VkImageViewPool(VkDevice* device) {
            m_device = device;
            func_allocate = [](VkDevice* device, VkImageView* image_view, VkImageViewCreateInfo& info) {
                vkCreateImageView(*device, &info, nullptr, image_view);
            };

            func_deallocate = [](VkDevice* device, VkImageView* image_view) {
                if (device) {
                    vkDestroyImageView(*device, *image_view, nullptr);
                    *image_view = VK_NULL_HANDLE;
                }
            };
        }

        static VkImageViewCreateInfo create_info() {
            VkImageViewCreateInfo create_info{};
            return create_info;
        }

    private:
    };
}

#endif //UMBRA_VISUALIZATION_VULKAN_POOL_H
