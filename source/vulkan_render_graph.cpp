//
// Created by Craig Scott on 12/10/20.
//

#include "umbra-visualization/vulkan/vulkan_render_graph.h"
#define VMA_IMPLEMENTATION
#include "VulkanMemoryAllocator/src/vk_mem_alloc.h"
#include <span>
namespace umbra::vulkan {
    vulkan_framebuffer_attachment vulkan_framebuffer_attachment::create(attachment_type a_type, buffer_type b_type,
                                                       uint32_t width,
                                                       uint32_t height,
                                                       uint32_t mip_levels,
                                                       VkSampleCountFlagBits num_samples,
                                                       VkFormat format,
                                                       VkImageTiling tiling,
                                                       VkImageUsageFlags usage,
                                                       VkMemoryPropertyFlags properties,
                                                       VkImageAspectFlags aspect_flags,
                                                       VkDevice *device,
                                                       VmaAllocator *allocator,
                                                       vulkan_render_graph *graph) {

        vulkan_framebuffer_attachment attachment;
        attachment.m_graph = graph;
        attachment.m_format = format;
        attachment.m_buffer_type = b_type;
        attachment.m_attachment_type = a_type;
        VkExtent3D extent{width, height, 1};
        if (!graph)
            LOG(ERROR) << "Invalid vulkan graph object passed vulkan attachment.\n";
        else
            attachment.m_graph = graph;

        std::vector<VkImage> images;
        images.resize(b_type);
        std::vector<VmaAllocation> allocations;
        allocations.resize(b_type);
        std::vector<VkImageView> image_views;
        image_views.resize(b_type);
        {
            for (uint32_t idx{0}; idx < b_type; ++idx) {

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
                VmaAllocationCreateInfo allocation_info = {};
                allocation_info.usage = VMA_MEMORY_USAGE_GPU_ONLY;
                VK_CHECK_SUCCESS(vmaCreateImage(*allocator, &info, &allocation_info, &images[idx], &allocations[idx], nullptr));

                VkImageViewCreateInfo image_view_info = {};
                image_view_info.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
                image_view_info.pNext = nullptr;
                image_view_info.flags = 0;
                image_view_info.image = images[idx];
                image_view_info.viewType = VK_IMAGE_VIEW_TYPE_2D;
                image_view_info.format = format;
                image_view_info.components = VkComponentMapping{VK_COMPONENT_SWIZZLE_IDENTITY,
                                           VK_COMPONENT_SWIZZLE_IDENTITY,
                                           VK_COMPONENT_SWIZZLE_IDENTITY,
                                           VK_COMPONENT_SWIZZLE_IDENTITY};
                image_view_info.subresourceRange = VkImageSubresourceRange{
                                aspect_flags,
                                0,
                                1,
                                0,
                                1
                        };
                VK_CHECK_SUCCESS(vkCreateImageView(*device, &image_view_info, nullptr, &image_views[idx]));
            }
        }
        graph->insert_image_views(image_views);
        graph->insert_images(images);
        graph->insert_allocations(allocations);
        graph->insert_attachment(attachment);
        return attachment;
    }

    //Just one for now
    vulkan_render_pass vulkan_render_pass::create(uint32_t width, uint32_t height, std::vector<vulkan_framebuffer_attachment> attachments, buffer_type type, VkDevice* device, vulkan_render_graph* graph){
        VkRenderPass vulkan_pass{VK_NULL_HANDLE};
        //TO-DO: Add multiple reference types
        std::vector<VkAttachmentDescription> attachment_descriptions;
        std::vector<VkAttachmentReference> attachment_references;

        for(uint32_t idx = 0; idx < attachments.size(); ++idx){
            VkAttachmentReference reference = {};
            reference.attachment = idx;

            VkAttachmentDescription description = {};
            description.format = attachments[idx].format();
            description.samples = VK_SAMPLE_COUNT_1_BIT;
            description.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
            description.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
            description.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
            description.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
            description.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
            const auto attachment_type = attachments[idx].atype();
            switch(attachment_type){
                case attachment_type::COLOR:
                    description.finalLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
                    reference.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
                    break;
                case attachment_type::DEPTH_STENCIL:
                    description.finalLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
                    reference.layout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
                    break;
                default:
                    break;
                //TO-DO: Add other types later
            }
            attachment_descriptions.push_back(description);
            attachment_references.push_back(reference);

        }

        VkSubpassDescription subpass = {};
        subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
        subpass.colorAttachmentCount = attachment_references.size();
        subpass.pColorAttachments = attachment_references.data();

        VkRenderPassCreateInfo renderpass_info = {};
        renderpass_info.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
        renderpass_info.attachmentCount = attachments.size();
        renderpass_info.pAttachments = attachment_descriptions.data();
        renderpass_info.subpassCount = 1;
        renderpass_info.pSubpasses = &subpass;
        std::vector<VkFramebuffer> frame_buffers;

        VK_CHECK_SUCCESS(vkCreateRenderPass(*device, &renderpass_info, nullptr, &vulkan_pass), "Unable to create renderpass.");

        for(uint32_t idx = 0; idx < type; ++idx){
        VkFramebuffer frame_buffer;
        VkFramebufferCreateInfo framebuffer_info = {};
        framebuffer_info.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
        framebuffer_info.renderPass = vulkan_pass;
        framebuffer_info.attachmentCount = 1;
        framebuffer_info.pAttachments = graph->get_image_views(attachments.front().id(), attachments.front().btype()).data();
        framebuffer_info.width = width;
        framebuffer_info.height = height;
        framebuffer_info.layers = 1;

        VK_CHECK_SUCCESS(vkCreateFramebuffer(*device, &framebuffer_info, nullptr, &frame_buffer), "Unable to create framebuffer.");
        frame_buffers.push_back(frame_buffer);
        }

        graph->insert_framebuffers(frame_buffers);
        auto idx = graph->insert_renderpass(vulkan_pass);
        std::vector<uint32_t> ids;
        for(const auto& attachment : attachments){
            ids.push_back(attachment.id());
        }
        vulkan_render_pass pass{static_cast<int32_t>(idx), ids, type, graph};
        graph->insert_vulkan_renderpass(pass);
        return pass;
    }

    vulkan_render_graph::~vulkan_render_graph(){
        vkDeviceWaitIdle(*m_device);

    }

    void vulkan_render_graph::insert_image_views(std::vector<VkImageView> views){
        m_render_graph_image_views.insert(m_render_graph_image_views.end(), views.begin(), views.end());
    }
    void vulkan_render_graph::insert_images(std::vector<VkImage> images){
        m_render_graph_images.insert(m_render_graph_images.end(), images.begin(), images.end());
    }
    void vulkan_render_graph::insert_allocations(std::vector<VmaAllocation> allocations){
        m_render_graph_allocations.insert(m_render_graph_allocations.end(), allocations.begin(), allocations.end());
    }
    uint32_t vulkan_render_graph::insert_renderpass(VkRenderPass& vulkan_pass){
        m_vulkan_render_passes.push_back(vulkan_pass);
        const auto idx = m_vulkan_render_passes.size() - 1;
        return idx == SIZE_T_MAX ? 0 : idx;
    }

    void vulkan_render_graph::insert_vulkan_renderpass(vulkan_render_pass pass){
        m_render_passes.push_back(pass);
    }


    void vulkan_render_graph::insert_framebuffers(std::vector<VkFramebuffer> framebuffers){
        m_render_graph_frame_buffers.insert(m_render_graph_frame_buffers.begin(), framebuffers.begin(), framebuffers.end());
    }

    void vulkan_render_graph::insert_attachment(vulkan_framebuffer_attachment& attachment){
        const auto idx = m_attachments.size() - 1;
        attachment.m_id = idx == SIZE_T_MAX ? 0 : idx;
        m_attachments.push_back(attachment);
    }

    const std::span<VkImageView>& vulkan_render_graph::get_image_views(uint32_t begin, uint32_t size){
        const auto view = std::span(m_render_graph_image_views).subspan(begin,size);
        return view;
    }

    /*
    const std::span<VkImage>& get_images(std::vector<VkImage> images, uint32_t begin, uint32_t size);
    const std::span<VmaAllocation>& get_allocations(std::vector<VmaAllocation> allocations, uint32_t begin, uint32_t size);
    const std::span<vulkan_render_pass>& get_renderpasses(std::vector<vulkan_render_pass> passes, uint32_t begin, uint32_t size);
    const std::span<vulkan_framebuffer_attachment>& get_attachment(vulkan_framebuffer_attachment& attachments, uint32_t begin, uint32_t size);
    */
}