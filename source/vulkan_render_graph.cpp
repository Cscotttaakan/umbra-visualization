//
// Created by Craig Scott on 12/10/20.
//

#include "umbra-visualization/vulkan/vulkan_render_graph.h"

namespace umbra::vulkan{
    UMBRA_RESULT vulkan_framebuffer_attachment::create(buffer_type type,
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
                                                                 vulkan_render_graph* graph)
{

    VkExtent3D extent{width,height,1};
    if(!graph)
    LOG(ERROR) << "Invalid vulkan graph object passed vulkan attachment.\n";
    else
    m_graph = graph;

    VkImage image;
    VmaAllocation allocation;
    VkImageView image_view;

    auto* images = &m_graph->m_render_graph_images;
    auto* allocations = &m_graph->m_render_graph_allocations;
    auto* views = &m_graph->m_render_graph_image_views;

{
    for(uint32_t idx{0}; idx < type; ++idx){

    VkImageCreateInfo info{
            VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
            nullptr,
            0,
            VK_IMAGE_TYPE_2D,
            format,
            extent,
            mip_levels,
            1,
            num_samples,
            tiling,
            usage,
            VK_SHARING_MODE_EXCLUSIVE,
            0,
            nullptr,
            VK_IMAGE_LAYOUT_UNDEFINED

    };
    VmaAllocationCreateInfo allocation_info;
    allocation_info.usage = VMA_MEMORY_USAGE_GPU_ONLY;
    VK_CHECK_SUCCESS(vmaCreateImage(*allocator, &info, &allocation_info, &image, &allocation, nullptr));

    VkImageViewCreateInfo image_view_info{
            VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
            nullptr,
            0,
            image,
            VK_IMAGE_VIEW_TYPE_2D,
            format,
            VkComponentMapping{VK_COMPONENT_SWIZZLE_IDENTITY,
                               VK_COMPONENT_SWIZZLE_IDENTITY,
                               VK_COMPONENT_SWIZZLE_IDENTITY,
                               VK_COMPONENT_SWIZZLE_IDENTITY},
            VkImageSubresourceRange{
                    aspect_flags,
                    mip_levels,
                    0,
                    1,
                    0
            }
    };
    VK_CHECK_SUCCESS(vkCreateImageView(*device,&image_view_info, nullptr, &image_view));
}
}
}

}