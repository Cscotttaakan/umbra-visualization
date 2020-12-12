//
// Created by Craig Scott on 12/10/20.
//

#ifndef UMBRA_VISUALIZATION_VULKAN_RENDER_GRAPH_H
#define UMBRA_VISUALIZATION_VULKAN_RENDER_GRAPH_H

#include "graphics/render_graph.h"
#include "core/umbra_types.h"
#include "vulkan/vulkan_types.h"
#include "VulkanMemoryAllocator/src/vk_mem_alloc.h"
namespace umbra::vulkan {
    using namespace core;
    using namespace graphics;
    using namespace utility;
    class vulkan_render_graph;
    enum buffer_type{
        SINGLE_BUFFER = 1,
        DOUBLE_BUFFER = 2,
        TRIPLE_BUFFER = 3
    };

    class vulkan_framebuffer_attachment{
        friend class vulkan_render_graph;
        UMBRA_RESULT create(buffer_type type,
                uint32_t width,
                uint32_t height,
                uint32_t mip_levels,
                VkSampleCountFlagBits num_samples,
                VkFormat format,
                VkImageTiling tiling,
                VkImageUsageFlags usage,
                VkMemoryPropertyFlags properties,
                VkImageAspectFlags aspect_flags,
                VkDevice* device,
                VmaAllocator* allocator,
                vulkan_render_graph* graph);
    private:
        int32_t m_id{-1};
        UmbraRange m_image_views;
        UmbraRange m_images;
        UmbraRange m_image_memories;
        vulkan_render_graph* m_graph{nullptr};

    };

    class vulkan_render_pass : public render_pass {
        virtual UMBRA_RESULT connect_input(int32_t pass) override;
        virtual UMBRA_RESULT connect_output(int32_t out) override;

    private:
        uint32_t m_attachment;
    };


    class vulkan_render_graph{

        std::vector<vulkan_render_pass> m_render_passes;
        std::vector<vulkan_framebuffer_attachment> m_attachments;

        std::vector<VkImageView> m_render_graph_image_views;
        std::vector<VkImage> m_render_graph_images;
        std::vector<VmaAllocation> m_render_graph_allocations;
    };
}
#endif //UMBRA_VISUALIZATION_VULKAN_RENDER_GRAPH_H
