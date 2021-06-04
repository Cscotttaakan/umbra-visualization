//
// Created by Craig Scott on 12/10/20.
//

#include "umbra-visualization/vulkan/vulkan_render_graph.h"
#define VMA_IMPLEMENTATION
#include "VulkanMemoryAllocator/src/vk_mem_alloc.h"

#define STB_IMAGE_IMPLEMENTATION
#include <stb/stb_image.h>
#include <span>

namespace umbra::vulkan{

    VkNodeShader& VkNodeShader::bind_resource(uint32_t dst_binding, uint32_t count, VkDescriptorType type, VkDescriptorBufferInfo info ){
        VkWriteDescriptorSet write_set{};
        write_set.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        write_set.pNext = nullptr;
        write_set.pBufferInfo = &info;
        write_set.dstArrayElement = 0;
        write_set.dstBinding = dst_binding;
        write_set.descriptorType = type;
        write_set.descriptorCount = count;
        write_set.dstSet = m_set;
        vkUpdateDescriptorSets(m_device, 1, &write_set, 0, nullptr);
        return *this;
    }

}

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
                                                       std::shared_ptr<vulkan_device> vk_device,
                                                       std::shared_ptr<vulkan_render_graph> graph,
                                                       bool sampleable) {

        auto device = vk_device->device();
        auto allocator = vk_device->allocator();

        vulkan_framebuffer_attachment attachment;
        attachment.m_graph = graph;
        attachment.m_format = format;
        attachment.m_buffer_type = b_type;
        attachment.m_attachment_type = a_type;
        attachment.m_width = width;
        attachment.m_height = height;
        attachment.m_sample = sampleable;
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
        std::vector<VkTexture> textures;
        textures.resize(b_type);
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
                VK_CHECK_SUCCESS(vmaCreateImage(allocator, &info, &allocation_info, &images[idx], &allocations[idx], nullptr));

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
                VK_CHECK_SUCCESS(vkCreateImageView(device, &image_view_info, nullptr, &image_views[idx]));

                if(sampleable){
                    auto physical_device = vk_device->physical_device();
                    VkPhysicalDeviceProperties properties{};
                    vkGetPhysicalDeviceProperties(physical_device, &properties);

                    VkSamplerCreateInfo samplerInfo{};
                    samplerInfo.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
                    samplerInfo.magFilter = VK_FILTER_LINEAR;
                    samplerInfo.minFilter = VK_FILTER_LINEAR;
                    samplerInfo.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
                    samplerInfo.addressModeV = VK_SAMPLER_ADDRESS_MODE_REPEAT;
                    samplerInfo.addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT;
                    samplerInfo.anisotropyEnable = VK_FALSE;
                    samplerInfo.maxAnisotropy = properties.limits.maxSamplerAnisotropy;
                    samplerInfo.borderColor = VK_BORDER_COLOR_INT_OPAQUE_BLACK;
                    samplerInfo.unnormalizedCoordinates = VK_FALSE;
                    samplerInfo.compareEnable = VK_FALSE;
                    samplerInfo.compareOp = VK_COMPARE_OP_ALWAYS;
                    samplerInfo.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
                    

                    vkCreateSampler(device, &samplerInfo, nullptr, &textures[idx].sampler);
                    textures[idx].layout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
                }

                textures[idx].image = images[idx];
                textures[idx].view = image_views[idx];
                textures[idx].allocation = allocations[idx];
            }
        }
        graph->insert_textures(textures);
        graph->insert_attachment(attachment);
        return attachment;
    }

    void vulkan_framebuffer_attachment::save_screenshot(const char* filepath,
            vulkan_framebuffer_attachment attachment,
            vulkan_render_pass pass,
            std::shared_ptr<vulkan_device> vdevice,
            std::shared_ptr<vulkan_render_graph> graph){
        auto allocator = vdevice->allocator();
        auto device = vdevice->device();
        auto physical_device = vdevice->physical_device();
        auto cpool = vdevice->command_pool();
        auto fpool = vdevice->f_pool();
        auto queue = vdevice->graphics_queue();

        bool supportsBlit = true;

        // Check blit support for source and destination
        VkFormatProperties formatProps;

        // Check if the device supports blitting to linear images
        vkGetPhysicalDeviceFormatProperties(physical_device, VK_FORMAT_R8G8B8A8_UNORM, &formatProps);
        if (!(formatProps.linearTilingFeatures & VK_FORMAT_FEATURE_BLIT_DST_BIT)) {
            std::cerr << "Device does not support blitting to linear tiled images, using copy instead of blit!" << std::endl;
            supportsBlit = false;
        }

        VkImage dst_image{VK_NULL_HANDLE};
        VkImageCreateInfo image_info{};
        image_info.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
        image_info.pNext = nullptr;
        image_info.format = attachment.format();
        image_info.flags = 0;
        VkExtent3D extent{};
        extent.depth = 1;
        extent.width = attachment.width();
        extent.height = attachment.height();
        image_info.extent = extent;
        image_info.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        image_info.usage = VkImageUsageFlagBits::VK_IMAGE_USAGE_TRANSFER_DST_BIT;
        image_info.mipLevels = 1;
        image_info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
        image_info.samples = VkSampleCountFlagBits::VK_SAMPLE_COUNT_1_BIT;
        image_info.tiling = VK_IMAGE_TILING_LINEAR;
        image_info.arrayLayers = 1;
        image_info.imageType = VK_IMAGE_TYPE_2D;

        VmaAllocation allocation;
        VmaAllocationCreateInfo allocation_info{};
        allocation_info.usage = VMA_MEMORY_USAGE_CPU_ONLY;
        VK_CHECK_SUCCESS(vmaCreateImage(allocator, &image_info, &allocation_info, &dst_image, &allocation, nullptr));

        auto command = cpool->allocate_cmd_buffer(VK_COMMAND_BUFFER_LEVEL_PRIMARY);
        //Span of images could be triple buffered, need to figure out
        auto src_image = graph->get_textures(attachment.id(), attachment.btype()).data()->image;

        auto cmd = cpool->allocate_cmd_buffer(VK_COMMAND_BUFFER_LEVEL_PRIMARY);
        VkCommandBufferBeginInfo buffer_begin_info{};
        buffer_begin_info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
        buffer_begin_info.pNext = nullptr;
        buffer_begin_info.flags = 0;
        buffer_begin_info.pInheritanceInfo = nullptr;
        vkBeginCommandBuffer(cmd, &buffer_begin_info);
        VkImageSubresourceRange range{};
        range.aspectMask = VkImageAspectFlagBits::VK_IMAGE_ASPECT_COLOR_BIT;
        range.baseArrayLayer = 0;
        range.baseMipLevel = 0;
        range.layerCount = 1;
        range.levelCount = 1;
        vulkan_device::insert_image_memory_barrier(cmd,
                src_image,
                0,
                VK_ACCESS_TRANSFER_READ_BIT,
                VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                VK_PIPELINE_STAGE_TRANSFER_BIT,
                VK_PIPELINE_STAGE_TRANSFER_BIT,
                range);

        vulkan_device::insert_image_memory_barrier(cmd,
                                                   dst_image,
                                                   VK_ACCESS_TRANSFER_WRITE_BIT,
                                                   VK_ACCESS_TRANSFER_READ_BIT,
                                                   VK_IMAGE_LAYOUT_UNDEFINED,
                                                   VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                                                   VK_PIPELINE_STAGE_TRANSFER_BIT,
                                                   VK_PIPELINE_STAGE_TRANSFER_BIT,
                                                   range);

        if(supportsBlit){
            VkOffset3D offset{};
            offset.x = attachment.width();
            offset.y = attachment.height();
            offset.z = 1;

            VkImageBlit region{};
            region.dstOffsets[1] = offset;
            region.srcOffsets[1] = offset;
            region.dstSubresource.layerCount = 1;
            region.dstSubresource.baseArrayLayer = 0;
            region.dstSubresource.aspectMask = VkImageAspectFlagBits::VK_IMAGE_ASPECT_COLOR_BIT;
            region.dstSubresource.mipLevel = 1;

            region.srcSubresource.layerCount = 1;
            region.srcSubresource.baseArrayLayer = 0;
            region.srcSubresource.aspectMask = VkImageAspectFlagBits::VK_IMAGE_ASPECT_COLOR_BIT;
            region.srcSubresource.mipLevel = 1;

            vkCmdBlitImage(cmd,src_image,
                    VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                    dst_image,
                    VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                    1,
                    &region,
                    VK_FILTER_NEAREST);
        }else{
            VkOffset3D offset{};
            offset.x = attachment.width();
            offset.y = attachment.height();
            offset.z = 0;

            VkImageCopy image_copy{};
            image_copy.extent.width = attachment.width();
            image_copy.extent.height = attachment.height();
            image_copy.extent.depth = 1;
            image_copy.srcSubresource.mipLevel = 0;
            image_copy.srcSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
            image_copy.srcSubresource.baseArrayLayer = 0;
            image_copy.srcSubresource.layerCount = 1;
            image_copy.dstSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
            image_copy.dstSubresource.baseArrayLayer = 0;
            image_copy.dstSubresource.mipLevel = 0;
            image_copy.dstSubresource.layerCount = 1;

            vkCmdCopyImage(cmd,src_image,
                           VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                           dst_image,
                           VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                           1,
                           &image_copy);
        }

        vulkan_device::insert_image_memory_barrier(cmd,
                                                   src_image,
                                                   0,
                                                   VK_ACCESS_TRANSFER_READ_BIT,
                                                   VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                                                   VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                                                   VK_PIPELINE_STAGE_TRANSFER_BIT,
                                                   VK_PIPELINE_STAGE_TRANSFER_BIT,
                                                   range);

        vulkan_device::insert_image_memory_barrier(cmd,
                                                   dst_image,
                                                   0,
                                                   VK_ACCESS_TRANSFER_READ_BIT,
                                                   VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                                                   VK_IMAGE_LAYOUT_GENERAL,
                                                   VK_PIPELINE_STAGE_TRANSFER_BIT,
                                                   VK_PIPELINE_STAGE_TRANSFER_BIT,
                                                   range);
        vkEndCommandBuffer(cmd);

        VkImageSubresource subResource { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0 };
        VkSubresourceLayout subResourceLayout;
        vkGetImageSubresourceLayout(device, dst_image, &subResource, &subResourceLayout);

        queue->execute_cmd_blocking(cmd,fpool);
        const char* data;
        vmaMapMemory(allocator, allocation, (void**)&data);

        data += subResourceLayout.offset;

        std::ofstream file(filepath, std::ios::out | std::ios::binary);

        // ppm header
        file << "P6\n" << attachment.width() << "\n" << attachment.height() << "\n" << 255 << "\n";

        // ppm binary pixel data
        for (uint32_t y = 0; y < attachment.height(); y++)
        {
            unsigned int *row = (unsigned int*)data;
            for (uint32_t x = 0; x < attachment.width(); x++)
            {
                    file.write((char*)row+2, 1);
                    file.write((char*)row+1, 1);
                    file.write((char*)row, 1);
                row++;
            }
            data += subResourceLayout.rowPitch;
        }
        file.close();

        std::cout << "Screenshot saved to disk" << std::endl;

    }

    VkTexture vulkan_render_pass::get_attachment_texture(uint32_t id) {
        return m_graph->get_textures(id, 1).front();
    }

    //Just one for now
    vulkan_render_pass& vulkan_render_pass::create(std::string pass_name,std::vector<vulkan_framebuffer_attachment> attachments, buffer_type type, std::array<float,4> clear_color, std::shared_ptr<vulkan_device> vk_device, std::shared_ptr<vulkan_render_graph> graph){
        auto device = vk_device->device();
        auto allocator = vk_device->allocator();

        VkRenderPass vulkan_pass{VK_NULL_HANDLE};
        //TO-DO: Add multiple reference types
        std::vector<VkAttachmentDescription> attachment_descriptions;
        std::vector<VkAttachmentReference> attachment_references;

        std::vector<VkAttachmentDescription> depth_attachment_descriptions;
        std::vector<VkAttachmentReference> depth_attachment_references;

        for(uint32_t idx = 0; idx < attachments.size(); ++idx){
            VkAttachmentReference reference = {};
            // Need to check, only works for 1 depth 1 color
            reference.attachment = idx;

            VkAttachmentDescription description = {};
            description.format = attachments[idx].format();
            description.samples = VK_SAMPLE_COUNT_1_BIT;
            description.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
            description.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
            description.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
            description.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;

            const auto attachment_type = attachments[idx].atype();
            switch(attachment_type){
                case attachment_type::COLOR:
                    description.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
                    description.finalLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
                    reference.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

                    attachment_descriptions.push_back(description);
                    attachment_references.push_back(reference);
                    break;
                case attachment_type::DEPTH_STENCIL:
                    description.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
                    description.finalLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
                    reference.layout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;

                    if (attachments[idx].sample()) {
                        description.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
                        description.finalLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
                    }
                    depth_attachment_descriptions.push_back(description);
                    depth_attachment_references.push_back(reference);
                    break;
                default:
                    break;
                //TO-DO: Add other types later
            }
        }

        VkSubpassDescription subpass = {};
        subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
        subpass.colorAttachmentCount = attachment_references.size();
        subpass.pColorAttachments = attachment_references.data();
        subpass.pDepthStencilAttachment = depth_attachment_references.data();

        VkSubpassDependency dependency{};
        dependency.srcSubpass = VK_SUBPASS_EXTERNAL;
        dependency.dstSubpass = 0;
        dependency.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
        dependency.srcAccessMask = 0;
        dependency.dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
        dependency.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;

        std::vector<VkAttachmentDescription> renderpass_attachments;
        
        renderpass_attachments.insert(renderpass_attachments.end(), attachment_descriptions.begin(), attachment_descriptions.end());
        renderpass_attachments.insert(renderpass_attachments.end(), depth_attachment_descriptions.begin(), depth_attachment_descriptions.end());
        
        VkRenderPassCreateInfo renderpass_info = {};
        renderpass_info.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
        renderpass_info.attachmentCount = renderpass_attachments.size();
        renderpass_info.pAttachments = renderpass_attachments.data();
        renderpass_info.subpassCount = 1;
        renderpass_info.pSubpasses = &subpass;
        renderpass_info.pDependencies = &dependency;
        renderpass_info.dependencyCount = 1;

        std::vector<VkFramebuffer> frame_buffers;

        VK_CHECK_SUCCESS(vkCreateRenderPass(device, &renderpass_info, nullptr, &vulkan_pass), "Unable to create renderpass.");

        std::vector<VkImageView> framebuffer_image_views;
        for (auto& attachment : attachments) {
            auto textures = graph->get_textures(attachment.id(), attachment.btype());
            std::vector<VkImageView> image_views;
            for (auto& texture : textures) {
                image_views.push_back(texture.view);
            }
            framebuffer_image_views.insert(framebuffer_image_views.end(), image_views.begin(), image_views.end());
        }

        for(uint32_t idx = 0; idx < type; ++idx){
        VkFramebuffer frame_buffer;
        VkFramebufferCreateInfo framebuffer_info = {};
        framebuffer_info.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
        framebuffer_info.renderPass = vulkan_pass;
        framebuffer_info.attachmentCount = framebuffer_image_views.size();
        framebuffer_info.pAttachments = framebuffer_image_views.data();
        framebuffer_info.width = attachments.front().width();
        framebuffer_info.height = attachments.front().height();
        framebuffer_info.layers = 1;

        VK_CHECK_SUCCESS(vkCreateFramebuffer(device, &framebuffer_info, nullptr, &frame_buffer), "Unable to create framebuffer.");
        frame_buffers.push_back(frame_buffer);
        }

        graph->insert_framebuffers(frame_buffers);
        auto idx = graph->insert_renderpass(vulkan_pass);
        std::vector<uint32_t> ids;
        for(const auto& attachment : attachments){
            ids.push_back(attachment.id());
        }
        vulkan_render_pass pass{pass_name, static_cast<int32_t>(idx), ids, type, clear_color, graph};
        pass.m_nodes.reserve(100);
        return graph->insert_vulkan_renderpass(pass);
    }

    std::shared_ptr<VkNode> vulkan_render_pass::attach_node(std::string name, VkShaderInfo& info) {
        auto pass = m_graph->get_pass(m_id);
        auto node = std::make_shared<VkNode>(m_graph->insert_node(name, pass, info));
        m_nodes.push_back(node);
        return node;
    }

    void vulkan_render_graph::reset(){
        auto allocator = m_device->allocator();
        auto device = m_device->device();
        for(auto idx = 0; idx < m_render_graph_textures.size(); ++idx){
            auto& texture = m_render_graph_textures[idx];
            if(texture.image != VK_NULL_HANDLE) {
                vmaDestroyImage(allocator, texture.image, texture.allocation);
                vkDestroyImageView(device, texture.view, nullptr);
                texture.image = VK_NULL_HANDLE;
                texture.view = VK_NULL_HANDLE;
            }
        }

        for(auto idx = 0; idx < m_render_graph_frame_buffers.size(); ++idx){
            auto& framebuffer = m_render_graph_frame_buffers[idx];
            if(framebuffer != VK_NULL_HANDLE) {
                vkDestroyFramebuffer(device, framebuffer, nullptr);
                framebuffer = VK_NULL_HANDLE;
            }
        }

        for(auto idx = 0; idx < m_vulkan_render_passes.size(); ++idx){
            auto& renderpass = m_vulkan_render_passes[idx];
            if(renderpass != VK_NULL_HANDLE) {
                vkDestroyRenderPass(device, renderpass, nullptr);
                renderpass = VK_NULL_HANDLE;
            }
        }
    }

    /*
    uint32_t vulkan_render_graph::insert_image_views(std::vector<VkImageView> views){
        const auto idx = m_render_graph_image_views.size();
        m_render_graph_image_views.insert(m_render_graph_image_views.end(), views.begin(), views.end());
        return idx;
    }
    uint32_t vulkan_render_graph::insert_images(std::vector<VkImage> images){
        const auto idx = m_render_graph_images.size();
        m_render_graph_images.insert(m_render_graph_images.end(), images.begin(), images.end());
        return idx;
    }
    uint32_t vulkan_render_graph::insert_allocations(std::vector<VmaAllocation> allocations){
        const auto idx = m_render_graph_allocations.size();
        m_render_graph_allocations.insert(m_render_graph_allocations.end(), allocations.begin(), allocations.end());
        return idx;
    }
    */

    uint32_t vulkan_render_graph::insert_textures(std::vector<VkTexture> textures) {
        const auto idx = m_render_graph_textures.size();
        m_render_graph_textures.insert(m_render_graph_textures.end(), textures.begin(), textures.end());
        return idx;
    }

    uint32_t vulkan_render_graph::insert_renderpass(VkRenderPass& vulkan_pass){
        m_vulkan_render_passes.push_back(vulkan_pass);
        const auto idx = m_vulkan_render_passes.size() - 1;
        return idx == SIZE_MAX ? 0 : idx;
    }

    vulkan_render_pass& vulkan_render_graph::insert_vulkan_renderpass(vulkan_render_pass& pass){
        m_render_passes.push_back(pass);
        return m_render_passes.back();
    }


    uint32_t vulkan_render_graph::insert_framebuffers(std::vector<VkFramebuffer> framebuffers){
        const auto idx = m_render_graph_frame_buffers.size();
        m_render_graph_frame_buffers.insert(m_render_graph_frame_buffers.end(), framebuffers.begin(), framebuffers.end());
        return idx;
    }

    void vulkan_render_graph::insert_attachment(vulkan_framebuffer_attachment& attachment){
        attachment.m_id = m_attachments.size();
        m_attachments.push_back(attachment);
    }

    const std::span<VkTexture> vulkan_render_graph::get_textures(uint32_t begin, uint32_t size) {
        const auto view = std::span(m_render_graph_textures).subspan(begin, size);
        return view;
    }

/*
    const std::span<VkImageView> vulkan_render_graph::get_image_views(uint32_t begin, uint32_t size){
        const auto view = std::span(m_render_graph_image_views).subspan(begin,size);
        return view;
    }


    const std::span<VkImage> vulkan_render_graph::get_images(uint32_t begin, uint32_t size){
        const auto view = std::span(m_render_graph_images).subspan(begin,size);
        return view;
    }
*/
    /*
    const std::span<VmaAllocation>& get_allocations(std::vector<VmaAllocation> allocations, uint32_t begin, uint32_t size);
    const std::span<vulkan_render_pass>& get_renderpasses(std::vector<vulkan_render_pass> passes, uint32_t begin, uint32_t size);
    const std::span<vulkan_framebuffer_attachment>& get_attachment(vulkan_framebuffer_attachment& attachments, uint32_t begin, uint32_t size);
    */

    VkCommandBuffer vulkan_render_graph::generate_render_graph_commands(){
        auto command_pool = m_device->command_pool();
        command_pool->reset();
        auto command = command_pool->cycle();
        VkCommandBufferBeginInfo begin_info{};
        begin_info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
        //TO-DO: Use graph structure instead of for loop later on
        vulkan_framebuffer_attachment* last_attachment;
        vkBeginCommandBuffer(command, &begin_info);
        for(auto& renderpass : m_render_passes){
                //TO-DO: Hack using front attachment, assuming attachment and framebuffers same size
                last_attachment = &m_attachments[renderpass.attachments()[0]];
                VkRenderPassBeginInfo renderPassInfo{};
                renderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
                renderPassInfo.renderPass = m_vulkan_render_passes[renderpass.id()];
                //Maybe triple buffered
                renderPassInfo.framebuffer = m_render_graph_frame_buffers[renderpass.id()];
                renderPassInfo.renderArea.offset = {0, 0};
                renderPassInfo.renderArea.extent = VkExtent2D{last_attachment->width(), last_attachment->height()};

                std::array<VkClearValue, 2> clearValues{};
                auto color = renderpass.color();
                clearValues[0].color.float32[0] = color[0];
                clearValues[0].color.float32[1] = color[1];
                clearValues[0].color.float32[2] = color[2];
                clearValues[0].color.float32[3] = color[3];
                clearValues[1].depthStencil = {1.0f, 0};

                renderPassInfo.clearValueCount = static_cast<uint32_t>(clearValues.size());
                renderPassInfo.pClearValues = clearValues.data();

            auto& nodes = renderpass.get_nodes();
            VkViewport view_port{};
            view_port.height = last_attachment->height();
            view_port.width = last_attachment->width();
            view_port.x = 0;
            view_port.y = 0;
            view_port.minDepth = 0.0;
            view_port.maxDepth = 1.0;

            VkRect2D scissor{};
            scissor.offset.y = 0;
            scissor.offset.x = 0;
            scissor.extent.height = last_attachment->height();
            scissor.extent.width = last_attachment->width();

            vkCmdBeginRenderPass(command, &renderPassInfo, VK_SUBPASS_CONTENTS_INLINE);
            vkCmdSetViewport(command, 0, 1, &view_port);
            vkCmdSetScissor(command, 0, 1, &scissor);

            if(nodes.size() > 0) {
                for (auto &node : nodes) {
                    auto& descriptor_sets = node->m_shader.m_set;
                    auto& pipeline = node->m_pipeline.pipeline;
                    auto& pipeline_layout = node->m_pipeline.pipeline_layout;
                    auto& meshes = node->m_meshes;
                    if (pipeline) {
                        vkCmdBindPipeline(command, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);
                        vkCmdBindDescriptorSets(command, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline_layout, 0, 1, &descriptor_sets, 0, nullptr);
                        for (auto& mesh : meshes) {
                            VkDeviceSize offsets[] = { 0 };

                            if(mesh.vertex_count > 0)
                            vkCmdBindVertexBuffers(command, 0, 1, &mesh.vertices, &offsets[0]);

                            if (mesh.index_count > 0)
                                vkCmdBindIndexBuffer(command, mesh.indices, 0, VK_INDEX_TYPE_UINT32);

                            if (mesh.index_count > 0 && mesh.vertex_count > 0)
                                vkCmdDrawIndexed(command, mesh.index_count, 1, 0, 0, 0);
                            else
                                vkCmdDraw(command, mesh.vertex_count, 1, 0, 0);
                        }
                    }
                }
            }
            vkCmdEndRenderPass(command);
        }

        if (m_swapchain) {
            auto& src_image = m_render_graph_textures[last_attachment->id()].image;
            auto image = m_swapchain->image();
            {
                VkImageMemoryBarrier barrier{};
                barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
                barrier.pNext = nullptr;
                barrier.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
                barrier.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
                barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
                barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
                barrier.srcAccessMask = 0;
                barrier.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
                barrier.image = image;
                barrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
                barrier.subresourceRange.baseMipLevel = 0;
                barrier.subresourceRange.levelCount = 1;
                barrier.subresourceRange.baseArrayLayer = 0;
                barrier.subresourceRange.layerCount = 1;
                vkCmdPipelineBarrier(command, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, nullptr, 0, nullptr, 1, &barrier);
            }

            {
                VkImageMemoryBarrier barrier{};
                barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
                barrier.pNext = nullptr;
                barrier.oldLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
                barrier.newLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
                barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
                barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
                barrier.srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_READ_BIT;
                barrier.dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
                barrier.image = src_image;
                barrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
                barrier.subresourceRange.baseMipLevel = 0;
                barrier.subresourceRange.levelCount = 1;
                barrier.subresourceRange.baseArrayLayer = 0;
                barrier.subresourceRange.layerCount = 1;

                vkCmdPipelineBarrier(command, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, nullptr, 0, nullptr, 1, &barrier);
            }
            VkOffset3D offset{};
            offset.x = last_attachment->width();
            offset.y = last_attachment->height();
            offset.z = 1;

            VkImageBlit region{};
            region.dstOffsets[1] = offset;
            region.srcOffsets[1] = offset;
            region.dstSubresource.layerCount = 1;
            region.dstSubresource.baseArrayLayer = 0;
            region.dstSubresource.aspectMask = VkImageAspectFlagBits::VK_IMAGE_ASPECT_COLOR_BIT;
            region.dstSubresource.mipLevel = 0;

            region.srcSubresource.layerCount = 1;
            region.srcSubresource.baseArrayLayer = 0;
            region.srcSubresource.aspectMask = VkImageAspectFlagBits::VK_IMAGE_ASPECT_COLOR_BIT;
            region.srcSubresource.mipLevel = 0;

            vkCmdBlitImage(command, src_image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region, VK_FILTER_NEAREST);
            
            {
                VkImageMemoryBarrier barrier{};
                barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
                barrier.pNext = nullptr;
                barrier.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
                barrier.newLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
                barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
                barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
                barrier.srcAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
                barrier.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_READ_BIT;
                barrier.image = src_image;
                barrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
                barrier.subresourceRange.baseMipLevel = 0;
                barrier.subresourceRange.levelCount = 1;
                barrier.subresourceRange.baseArrayLayer = 0;
                barrier.subresourceRange.layerCount = 1;

                vkCmdPipelineBarrier(command, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, 0, 0, nullptr, 0, nullptr, 1, &barrier);
            }

            {
                VkImageMemoryBarrier barrier{};
                barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
                barrier.pNext = nullptr;
                barrier.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
                barrier.newLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
                barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
                barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
                barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
                barrier.dstAccessMask = VK_ACCESS_MEMORY_READ_BIT;
                barrier.image = image;
                barrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
                barrier.subresourceRange.baseMipLevel = 0;
                barrier.subresourceRange.levelCount = 1;
                barrier.subresourceRange.baseArrayLayer = 0;
                barrier.subresourceRange.layerCount = 1;
                vkCmdPipelineBarrier(command, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, 0, 0, nullptr, 0, nullptr, 1, &barrier);
            }
        }
        
        vkEndCommandBuffer(command);
        return command;
    }

    VkNode vulkan_render_graph::insert_node(std::string& name, VkRenderPass pass, VkShaderInfo& info) {
        m_node_set.insert(name);
        VkNode node(m_device, pass, info);
        return node;
    }

    VkNode::VkNode(std::shared_ptr<vulkan_device> vdevice, VkRenderPass pass, VkShaderInfo& info) : m_device(vdevice){
        using namespace umbra::utility;
        using shader_bytecode = std::vector<char>;
        auto device = vdevice->device();
        auto& shader_map = info.get_shader_path_map();
        auto& bindings = info.get_bindings();
        std::unordered_map<VkShaderStageFlagBits,shader_bytecode> shader_bytecodes;
        shader_bytecodes.reserve(shader_map.size());
        for(auto& pair : shader_map){
            shader_bytecode bytecode = read_file(pair.second);
            shader_bytecodes.insert(std::make_pair(pair.first, bytecode));
        }
        m_shader = VkNodeShader(bindings, device);
        std::unordered_map<VkShaderStageFlagBits, VkShaderModule> shader_modules;
        for(auto& pair : shader_bytecodes){
            VkShaderStageFlagBits stage = pair.first;
            shader_bytecode& buffer = pair.second;
            VkShaderModuleCreateInfo createInfo{};
            createInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
            createInfo.codeSize = buffer.size();
            createInfo.pCode = reinterpret_cast<const uint32_t*>(buffer.data());

            VkShaderModule shader_module;
            auto result = vkCreateShaderModule(device, &createInfo, nullptr, &shader_module);
            shader_modules.insert(std::make_pair(stage,shader_module));
        }


        std::vector<VkPipelineShaderStageCreateInfo> shader_stages{};
        for (auto& shader_pair : shader_modules) {
            VkPipelineShaderStageCreateInfo shader_stage_create_info{};
            shader_stage_create_info.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
            shader_stage_create_info.pNext = nullptr;
            shader_stage_create_info.pName = "main";
            shader_stage_create_info.module = shader_modules[shader_pair.first];
            shader_stage_create_info.stage = shader_pair.first;
            shader_stages.push_back(shader_stage_create_info);
        }


        VkVertexInputBindingDescription binding_description{};
        binding_description.binding = 0;
        binding_description.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;
        binding_description.stride = info.get_vertex_size();
        auto vertex_bindings = info.get_vertex_input();
        VkPipelineVertexInputStateCreateInfo vertex_input_create_info{};
        vertex_input_create_info.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
        vertex_input_create_info.pNext = nullptr;
        vertex_input_create_info.vertexBindingDescriptionCount = 0;
        vertex_input_create_info.vertexAttributeDescriptionCount = 0;
        vertex_input_create_info.pVertexBindingDescriptions = nullptr;
        vertex_input_create_info.pVertexAttributeDescriptions = nullptr;
        vertex_input_create_info.pVertexAttributeDescriptions = vertex_bindings.data();
        vertex_input_create_info.vertexAttributeDescriptionCount = vertex_bindings.size();
        vertex_input_create_info.pVertexBindingDescriptions = &binding_description;
        vertex_input_create_info.vertexBindingDescriptionCount = 1;
         

        VkPipelineInputAssemblyStateCreateInfo assembly_state_info{};
        assembly_state_info.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
        assembly_state_info.pNext = nullptr;
        assembly_state_info.topology = info.get_topology();

        VkPipelineViewportStateCreateInfo viewport_info{};
        viewport_info.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
        viewport_info.pNext = nullptr;
        viewport_info.flags = 0;
        viewport_info.viewportCount = 1;
        viewport_info.scissorCount = 1;

        VkPipelineRasterizationStateCreateInfo rasterization_info{};
        rasterization_info.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
        rasterization_info.flags = 0;
        rasterization_info.pNext = nullptr;
        rasterization_info.cullMode = VkCullModeFlagBits::VK_CULL_MODE_BACK_BIT;
        rasterization_info.depthBiasEnable = false;
        rasterization_info.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
        rasterization_info.lineWidth = 1.0f;
        rasterization_info.polygonMode = VK_POLYGON_MODE_FILL;

        VkPipelineMultisampleStateCreateInfo multisample_info{};
        multisample_info.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
        multisample_info.pNext = nullptr;
        multisample_info.flags = 0;
        multisample_info.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

        VkPipelineDepthStencilStateCreateInfo depth_info{};
        depth_info.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
        depth_info.depthTestEnable = VK_TRUE;
        depth_info.depthWriteEnable = VK_TRUE;
        depth_info.depthCompareOp = VK_COMPARE_OP_LESS;
        depth_info.depthBoundsTestEnable = VK_FALSE;
        depth_info.minDepthBounds = 0.0f; // Optional
        depth_info.maxDepthBounds = 1.0f; // Optional
        depth_info.stencilTestEnable = VK_FALSE;
        depth_info.front = {}; // Optional
        depth_info.back = {}; // Optional
        depth_info.pNext = nullptr;
        /*
        depth_info.depthCompareOp = VK_COMPARE_OP_LESS;
        depth_info.depthTestEnable = VK_TRUE;
        depth_info.depthWriteEnable = VK_TRUE;
        depth_info.stencilTestEnable = VK_FALSE;
        depth_info.depthBoundsTestEnable = VK_FALSE;
        */
        VkPipelineColorBlendAttachmentState color_state{};
        color_state.blendEnable = VK_FALSE;
        color_state.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;

        VkPipelineColorBlendStateCreateInfo color_blend_info{};
        color_blend_info.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
        color_blend_info.pNext = nullptr;
        color_blend_info.flags = 0;
        color_blend_info.pAttachments = &color_state;
        color_blend_info.attachmentCount = 1;
        color_blend_info.blendConstants[0] = 0.0f;
        color_blend_info.blendConstants[1] = 0.0f;
        color_blend_info.blendConstants[2] = 0.0f;
        color_blend_info.blendConstants[3] = 0.0f;
        color_blend_info.logicOpEnable = VK_FALSE;
        color_blend_info.logicOp = VK_LOGIC_OP_COPY;

        VkPipelineLayoutCreateInfo pipeline_info{};
        pipeline_info.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
        pipeline_info.setLayoutCount = 1;
        pipeline_info.pSetLayouts = &m_shader.m_layout;
        auto result = vkCreatePipelineLayout(device, &pipeline_info, nullptr, &m_pipeline.pipeline_layout);

        std::vector<VkDynamicState> dynamic_states{VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};

        VkPipelineDynamicStateCreateInfo dynamic_info{};
        dynamic_info.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
        dynamic_info.pNext = nullptr;
        dynamic_info.flags = 0;
        dynamic_info.dynamicStateCount = dynamic_states.size();
        dynamic_info.pDynamicStates = dynamic_states.data();




        VkGraphicsPipelineCreateInfo g_pipeline_info{};
        g_pipeline_info.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
        g_pipeline_info.flags = 0;
        g_pipeline_info.pNext = nullptr;
        g_pipeline_info.layout = m_pipeline.pipeline_layout;
        g_pipeline_info.basePipelineHandle = VK_NULL_HANDLE;
        g_pipeline_info.pColorBlendState = &color_blend_info;
        g_pipeline_info.pDepthStencilState = &depth_info;
        g_pipeline_info.pInputAssemblyState = &assembly_state_info;
        g_pipeline_info.pMultisampleState = &multisample_info;
        g_pipeline_info.pRasterizationState = &rasterization_info;
        g_pipeline_info.pStages = shader_stages.data();
        g_pipeline_info.stageCount = shader_stages.size();
        g_pipeline_info.pVertexInputState = &vertex_input_create_info;
        g_pipeline_info.pViewportState = &viewport_info;
        g_pipeline_info.renderPass = pass;
        g_pipeline_info.pDynamicState = &dynamic_info;
        if (shader_map.contains(VK_SHADER_STAGE_TESSELLATION_CONTROL_BIT) || shader_map.contains(VK_SHADER_STAGE_TESSELLATION_EVALUATION_BIT)) {
            VkPipelineTessellationStateCreateInfo tess_info{};
            tess_info.sType = VK_STRUCTURE_TYPE_PIPELINE_TESSELLATION_STATE_CREATE_INFO;
            tess_info.patchControlPoints = 16;
            g_pipeline_info.pTessellationState = &tess_info;
        }

        result = vkCreateGraphicsPipelines(device, VK_NULL_HANDLE, 1, &g_pipeline_info, nullptr, &m_pipeline.pipeline);

    }


}