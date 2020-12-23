//
// Created by Craig Scott on 12/10/20.
//

#ifndef UMBRA_VISUALIZATION_VULKAN_RENDER_GRAPH_H
#define UMBRA_VISUALIZATION_VULKAN_RENDER_GRAPH_H

#include "graphics/render_graph.h"
#include "core/umbra_types.h"
#include "vulkan/vulkan_types.h"
#include "VulkanMemoryAllocator/src/vk_mem_alloc.h"
#include "vulkan_pool.h"
#include <memory>
#include <span>
namespace umbra::vulkan {
    using namespace core;
    using namespace graphics;
    using namespace utility;
    class vulkan_render_graph;

    enum class attachment_type{
        INPUT = 0,
        COLOR = 1,
        DEPTH_STENCIL = 2,
        RESOLVE = 3,
        PRESERVE = 4
    };

    class vulkan_framebuffer_attachment{
        friend class vulkan_render_graph;
    public:
        static vulkan_framebuffer_attachment create(attachment_type a_type,
                buffer_type b_type,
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
                std::shared_ptr<vulkan_render_graph> graph);
        const int32_t id() const{ return m_id;}
        const buffer_type btype() const{ return m_buffer_type;}
        const attachment_type atype() const{ return m_attachment_type;}
        const VkFormat format() const{return m_format;}
        const uint32_t width() const{return m_width;}
        const uint32_t height() const{return m_height;}
    private:
        int32_t m_id{-1};
        uint32_t m_width{0};
        uint32_t m_height{0};
        VkFormat m_format;
        //maybe just use m_id and type, can just use that to index
        buffer_type m_buffer_type;
        attachment_type m_attachment_type;
        std::shared_ptr<vulkan_render_graph> m_graph{nullptr};

    };

    class vulkan_render_pass{
    public:
        vulkan_render_pass(int32_t id, std::vector<uint32_t> attachments, buffer_type type, std::shared_ptr<vulkan_render_graph> graph) : m_id(id), m_attachments(attachments), m_type(type), m_graph(graph){}
        static vulkan_render_pass create(std::vector<vulkan_framebuffer_attachment> attachments, buffer_type type, VkDevice* device, std::shared_ptr<vulkan_render_graph> graph);
        const std::string name() const{ return m_name;}
        const int32_t id() const{ return m_id;}
        const std::vector<uint32_t> attachments()const {return m_attachments;}
        const buffer_type btype() const {return m_type;}
    private:
        std::string m_name{"Default_Renderpass"};
        int32_t m_id{-1}, m_in{-1}, m_out{-1};
        std::vector<uint32_t> m_attachments;
        buffer_type m_type;

        std::shared_ptr<vulkan_render_graph> m_graph{nullptr};
    };


    class vulkan_render_graph{

    public:
        vulkan_render_graph(){};
        vulkan_render_graph(VkDevice* device, VmaAllocator* allocator, std::shared_ptr<command_buffer_pool> pool) : m_device(device), m_allocator(allocator), m_pool(pool){}
        void reset();
        void clear();
        void insert_image_views(std::vector<VkImageView> views);
        void insert_images(std::vector<VkImage> images);
        void insert_allocations(std::vector<VmaAllocation> allocations);
        void insert_framebuffers(std::vector<VkFramebuffer> framebuffers);
        uint32_t insert_renderpass(VkRenderPass& vulkan_pass);
        void insert_vulkan_renderpass(vulkan_render_pass pass);
        void insert_attachment(vulkan_framebuffer_attachment& attachments);
        const std::span<VkImageView> get_image_views(uint32_t begin, uint32_t size);
        const std::span<VkImage> get_images(uint32_t begin, uint32_t size);
        const std::span<VmaAllocation> get_allocations(uint32_t begin, uint32_t size);
        const std::span<vulkan_render_pass> get_renderpasses(uint32_t begin, uint32_t size);
        const std::span<vulkan_framebuffer_attachment> get_attachment(uint32_t begin, uint32_t size);

        VkCommandBuffer generate_render_graph_commands();


    // To support multi-threading
    // Create meta objects that once filled allow creation of actual vulkan objects
    private:
        std::shared_ptr<command_buffer_pool> m_pool;
        VkDevice* m_device;
        VmaAllocator* m_allocator;
        std::vector<vulkan_render_pass> m_render_passes;
        std::vector<vulkan_framebuffer_attachment> m_attachments;
        std::vector<VkFramebuffer> m_render_graph_frame_buffers;
        std::vector<VkRenderPass> m_vulkan_render_passes;
        std::vector<VkImageView> m_render_graph_image_views;
        std::vector<VkImage> m_render_graph_images;
        std::vector<VmaAllocation> m_render_graph_allocations;
    };
}
#endif //UMBRA_VISUALIZATION_VULKAN_RENDER_GRAPH_H
