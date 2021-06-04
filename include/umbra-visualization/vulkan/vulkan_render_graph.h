//
// Created by Craig Scott on 12/10/20.
//

#ifndef UMBRA_VISUALIZATION_VULKAN_RENDER_GRAPH_H
#define UMBRA_VISUALIZATION_VULKAN_RENDER_GRAPH_H

#include "graphics/render_graph.h"
#include "core/umbra_types.h"
#include "vulkan/vulkan_types.h"
#include "VulkanMemoryAllocator/src/vk_mem_alloc.h"
#include "vulkan/vulkan_pool.h"
#include "vulkan/vulkan_queue.h"
#include "vulkan/vulkan_device.h"
#include "vulkan/vulkan_swapchain.h"
#include <memory>
#include <span>
#include <array>
#include <set>
#include <unordered_map>
namespace umbra::vulkan {
    using namespace core;
    using namespace graphics;
    using namespace utility;
    class vulkan_render_graph;
    class vulkan_render_pass;
    class vulkan_device;
    enum class attachment_type{
        INPUT = 0,
        COLOR = 1,
        DEPTH_STENCIL = 2,
        RESOLVE = 3,
        PRESERVE = 4
    };

    enum class shader_lang{
        GLSL,
        HLSL,
        METAL,
        CG
    };

    enum class shader_stages{
        VERTEX = VK_SHADER_STAGE_VERTEX_BIT,
        GEOMETRY = VK_SHADER_STAGE_GEOMETRY_BIT,
        TESSELLATION_CONTROL = VK_SHADER_STAGE_TESSELLATION_CONTROL_BIT,
        TESSELLATION_EVALUATION = VK_SHADER_STAGE_TESSELLATION_EVALUATION_BIT,
        FRAGMENT = VK_SHADER_STAGE_FRAGMENT_BIT,
        COMPUTE = VK_SHADER_STAGE_COMPUTE_BIT
    };
    struct VkShaderInfo{
        VkShaderInfo& add_binding(VkDescriptorSetLayoutBinding binding){
            m_layout_bindings.push_back(binding);
            return *this;
        };
        VkShaderInfo& add_shader_stage(VkShaderStageFlagBits stage, std::string shader_path){
            m_shader_stages.insert(std::make_pair(stage,shader_path));
            return *this;
        }
        std::vector<VkDescriptorSetLayoutBinding>& get_bindings(){ return m_layout_bindings;}
        std::unordered_map<VkShaderStageFlagBits, std::string>& get_shader_path_map(){ return m_shader_stages;}

        VkShaderInfo& add_vertex_input(std::vector<VkVertexInputAttributeDescription> attributes) {
            m_vertex_attributes = attributes;
            return *this;
        }

        template <class TVertexType>
        VkShaderInfo& set_vertex_size() {
            m_vertex_size = sizeof(TVertexType);
            return *this;
        }

        size_t get_vertex_size() {
            return m_vertex_size;
        }

        VkShaderInfo& set_topology(VkPrimitiveTopology topology) {
            m_topology = topology;
            return *this;
        }

        VkPrimitiveTopology get_topology() {
            return m_topology;
        }

        std::vector<VkVertexInputAttributeDescription> get_vertex_input() {
            return m_vertex_attributes;
        }

        
    private:
        std::vector<VkVertexInputAttributeDescription> m_vertex_attributes;
        std::vector<VkDescriptorSetLayoutBinding> m_layout_bindings;
        std::unordered_map<VkShaderStageFlagBits, std::string> m_shader_stages;
        VkPrimitiveTopology m_topology{ VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST };
        size_t m_vertex_size{ 0 };
    };

    struct VkNodeShader{
        VkNodeShader() = default;
        VkNodeShader(std::vector<VkDescriptorSetLayoutBinding>& bindings, VkDevice device) : m_device(device){
            VkDescriptorSetLayoutCreateInfo info{};
            info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
            info.pNext = nullptr;
            info.flags = 0;
            info.bindingCount = bindings.size();
            info.pBindings = bindings.data();

            auto result = vkCreateDescriptorSetLayout(m_device, &info, nullptr, &m_layout);

            std::vector<VkDescriptorPoolSize> pool_sizes;
            std::unordered_map<VkDescriptorType, uint32_t> types;
            for(uint32_t i = 0; i < bindings.size(); ++i){
                auto type = bindings[i].descriptorType;
                ++types[type];
            }

            for (auto& pair : types) {
                pool_sizes.push_back({ pair.first, pair.second });
            }
            VkDescriptorPoolCreateInfo create_info{};
            create_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
            create_info.flags = 0;
            create_info.pNext = nullptr;
            create_info.maxSets = 1;
            create_info.pPoolSizes = pool_sizes.data();
            create_info.poolSizeCount = pool_sizes.size();

            result = vkCreateDescriptorPool(m_device, &create_info, nullptr, &m_pool);

            VkDescriptorSetAllocateInfo descriptor_info{};
            descriptor_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
            descriptor_info.pNext = nullptr;
            descriptor_info.pSetLayouts = &m_layout;
            descriptor_info.descriptorSetCount = 1;
            descriptor_info.descriptorPool = m_pool;

            result = vkAllocateDescriptorSets(m_device, &descriptor_info, &m_set);
        }

        VkNodeShader& bind_resource(uint32_t dst_binding, uint32_t count, VkDescriptorType type, VkDescriptorBufferInfo info );

        VkNodeShader& bind_resource(uint32_t dst_binding, uint32_t count, VkDescriptorType type, VkDescriptorImageInfo info ){
            VkWriteDescriptorSet write_set{};
            write_set.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
            write_set.pImageInfo = &info;
            write_set.dstArrayElement = 0;
            write_set.dstBinding = dst_binding;
            write_set.descriptorType = type;
            write_set.descriptorCount = count;
            write_set.dstSet = m_set;

            vkUpdateDescriptorSets(m_device, 1, &write_set, 0, nullptr);
            return *this;
        }

        VkNodeShader& bind_resource(uint32_t dst_binding, uint32_t count, VkDescriptorType type, VkBufferView* info ){
            VkWriteDescriptorSet write_set{};
            write_set.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
            write_set.pTexelBufferView = info;
            write_set.dstArrayElement = 0;
            write_set.dstBinding = dst_binding;
            write_set.descriptorType = type;
            write_set.descriptorCount = count;
            write_set.dstSet = m_set;
            vkUpdateDescriptorSets(m_device, 1, &write_set, 0, nullptr);
            return *this;
        }
        VkDescriptorSetLayout m_layout{VK_NULL_HANDLE};
        VkDescriptorSet m_set{VK_NULL_HANDLE};
        VkDescriptorPool m_pool{VK_NULL_HANDLE};
        VkDevice m_device{VK_NULL_HANDLE};
    };

    struct VkNodePipeline{
        VkPipeline pipeline{ VK_NULL_HANDLE };
        VkPipelineLayout pipeline_layout{ VK_NULL_HANDLE };
    };

    struct VkNode{
    public:
        VkNode(std::shared_ptr<vulkan_device> vdevice, VkRenderPass pass, VkShaderInfo& info);
        VkNode(VkNodeShader& node);
        VkNodeShader& shader(){ return m_shader;}
        VkNodeShader m_shader;
        VkNodePipeline m_pipeline;
        std::vector<VkMesh> m_meshes;
        std::shared_ptr<vulkan_device> m_device;
    };


    typedef enum{
        VK_GRAPH_NODE_READ_BIT = 0x00000001,
        VK_GRAPH_NODE_WRITE_BIT = 0x00000002
    }VK_GRAPH_NODE_FLAG_BITS;

    /*
    * A VkGraphNode represents a node within the rendergraph. All it needs is an input and output. A graph node represents a transformation
    * on a particular piece of memory.
    * 
    * Currently only renderpasses exist within the graph. The input and output of these transformations are the same. The input memory location
    * is the same location in the output.
    * 
    * If we wanted to add a transformation, say from a color attachment to a swapchain image
    */
    struct VkGraphNode {
        uint8_t access_flag = VK_GRAPH_NODE_FLAG_BITS::VK_GRAPH_NODE_READ_BIT | VK_GRAPH_NODE_FLAG_BITS::VK_GRAPH_NODE_WRITE_BIT;
        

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
                std::shared_ptr<vulkan_device> vk_device,
                std::shared_ptr<vulkan_render_graph> graph,
                bool sampleable = false);
        const int32_t id() const{ return m_id;}
        const buffer_type btype() const{ return m_buffer_type;}
        const attachment_type atype() const{ return m_attachment_type;}
        const VkFormat format() const{return m_format;}
        const uint32_t width() const{return m_width;}
        const uint32_t height() const{return m_height;}
        const bool sample() const { return m_sample; }
        static void save_screenshot(const char* filepath,
                vulkan_framebuffer_attachment attachment,
                vulkan_render_pass pass,
                std::shared_ptr<umbra::vulkan::vulkan_device> vdevice,
                std::shared_ptr<vulkan_render_graph> graph);

    private:
        int32_t m_id{-1};
        uint32_t m_width{0};
        uint32_t m_height{0};
        VkFormat m_format;
        bool m_sample{ false };
        //maybe just use m_id and type, can just use that to index
        buffer_type m_buffer_type;
        attachment_type m_attachment_type;
        std::shared_ptr<vulkan_render_graph> m_graph{nullptr};

    };

    class vulkan_render_pass{
    public:
        vulkan_render_pass(std::string pass_name, int32_t id, std::vector<uint32_t> attachments, buffer_type type, std::array<float,4> clear_color, std::shared_ptr<vulkan_render_graph> graph) : m_name(pass_name), m_id(id), m_attachments(attachments), m_type(type), m_clear_color(clear_color), m_graph(graph){}
        static vulkan_render_pass& create(std::string pass_name, std::vector<vulkan_framebuffer_attachment> attachments, buffer_type type, std::array<float,4> clear_color, std::shared_ptr<vulkan_device> vk_device, std::shared_ptr<vulkan_render_graph> graph);
        std::shared_ptr<VkNode> attach_node(std::string name, VkShaderInfo& info);
        const std::vector<std::shared_ptr<VkNode>>& get_nodes(){
            return m_nodes;
        }

        void attach_post_op(std::function<void(VkCommandBuffer&)> op) {
            m_post_op = op;
        }

        const std::string name() const{ return m_name;}
        const int32_t id() const{ return m_id;}
        const std::vector<uint32_t> attachments()const {return m_attachments;}
        const buffer_type btype() const {return m_type;}
        const std::array<float,4> color() const {return m_clear_color;};
        VkTexture get_attachment_texture(uint32_t id);
    private:
        std::string m_name{"Default_Renderpass"};
        int32_t m_id{-1}, m_in{-1}, m_out{-1};
        std::vector<uint32_t> m_attachments;
        std::vector<std::shared_ptr<VkNode>> m_nodes;
        buffer_type m_type;
        std::array<float,4> m_clear_color;
        std::function<void(VkCommandBuffer&)> m_post_op;
        std::shared_ptr<vulkan_render_graph> m_graph{nullptr};
    };


    class vulkan_render_graph{

    public:
        vulkan_render_graph(){};
        vulkan_render_graph(std::shared_ptr<vulkan_device> device) : m_device(device){}
        void reset();
        void clear();
        /*
        uint32_t insert_image_views(std::vector<VkImageView> views);
        uint32_t insert_images(std::vector<VkImage> images);
        uint32_t insert_allocations(std::vector<VmaAllocation> allocations);
        */
        uint32_t insert_textures(std::vector<VkTexture> textures);
        uint32_t insert_framebuffers(std::vector<VkFramebuffer> framebuffers);
        VkNode insert_node(std::string& name, VkRenderPass pass, VkShaderInfo& info);
        uint32_t insert_renderpass(VkRenderPass& vulkan_pass);
        vulkan_render_pass& insert_vulkan_renderpass(vulkan_render_pass& pass);
        void insert_attachment(vulkan_framebuffer_attachment& attachments);
        //const std::span<VkImageView> get_image_views(uint32_t begin, uint32_t size);
        //const std::span<VkImage> get_images(uint32_t begin, uint32_t size);
        const std::span<VkTexture> get_textures(uint32_t begin, uint32_t size);
        const std::span<VmaAllocation> get_allocations(uint32_t begin, uint32_t size);
        const std::span<vulkan_render_pass> get_renderpasses(uint32_t begin, uint32_t size);
        const std::span<vulkan_framebuffer_attachment> get_attachment(uint32_t begin, uint32_t size);
        const std::set<std::string>& node_set(){return m_node_set;}
        VkRenderPass get_pass(uint32_t id) {return m_vulkan_render_passes[id];}

        VkCommandBuffer generate_render_graph_commands();

        void attach_swapchain(std::shared_ptr<vulkan_swapchain<swapchain_type::NATIVE, buffer_type::SINGLE_BUFFER>> swapchain) {
            m_swapchain = swapchain;
        }
    // To support multi-threading
    // Create meta objects that once filled allow creation of actual vulkan objects
    private:
        std::shared_ptr<command_buffer_pool<SINGLE_BUFFER>> m_pool;
        std::shared_ptr<vulkan_device> m_device;
        std::vector<vulkan_render_pass> m_render_passes;
        std::vector<vulkan_framebuffer_attachment> m_attachments;
        std::vector<VkFramebuffer> m_render_graph_frame_buffers;
        std::vector<VkRenderPass> m_vulkan_render_passes;
        std::vector<VkTexture> m_render_graph_textures;
        std::set<std::string> m_node_set;
        std::vector<VkNode> m_nodes;
        std::shared_ptr<vulkan_swapchain<swapchain_type::NATIVE, buffer_type::SINGLE_BUFFER>> m_swapchain;
    };
}
#endif //UMBRA_VISUALIZATION_VULKAN_RENDER_GRAPH_H
