//
// Created by Craig Scott on 11/27/20.
//

#ifndef UMBRA_VISUALIZATION_VULKAN_DEVICE_H
#define UMBRA_VISUALIZATION_VULKAN_DEVICE_H


#include "umbra-visualization/graphics/device.h"
#include "umbra-visualization/vulkan/vulkan_queue.h"
#include "umbra-visualization/vulkan/vulkan_pool.h"
//#include "umbra-visualization/vulkan/vulkan_render_graph.h"
#include "umbra-visualization/vulkan/vulkan_sync.h"
#include "VulkanMemoryAllocator/src/vk_mem_alloc.h"
#include <stb/stb_image.h>
#include <optional>
#include <unordered_map>
#include <memory>
#include <atomic>
#include <filesystem>
namespace umbra::vulkan {

    class vulkan_device;

    struct VkMemory {
        VkBuffer buffer{ VK_NULL_HANDLE };
        VmaAllocation allocation;
        VmaAllocator allocator;
    };

    template <typename TBufferType>
    struct VkMappable : public VkMemory {
        static constexpr size_t stride = sizeof(TBufferType);
        void update(TBufferType& buffer_data) {
            auto allocator = VkMemory::allocator;
            if (allocator && buffer) {
                void* data;
                vmaMapMemory(allocator, allocation, &data);
                memcpy(data, &buffer_data, stride);
                vmaUnmapMemory(allocator, allocation);
            }
        }
    };

    template <typename TBufferType>
    struct VkTransferable : public VkMemory {
        static constexpr size_t stride = sizeof(TBufferType);
        command_queue* queue{ nullptr };
        command_buffer_pool<SINGLE_BUFFER>* pool{ nullptr };
        void update(TBufferType& buffer_data) {
            auto allocator = VkMemory::allocator;
            if (allocator && buffer) {
                VkBufferCreateInfo buffer_info{};
                buffer_info.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
                buffer_info.pNext = nullptr;
                buffer_info.flags = 0;
                buffer_info.size = stride;
                buffer_info.usage = VkBufferUsageFlagBits::VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
                buffer_info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

                VmaAllocationCreateInfo allocation_info{};
                allocation_info.requiredFlags = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT;
                allocation_info.preferredFlags = VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
                allocation_info.flags = VMA_ALLOCATION_CREATE_MAPPED_BIT;
                auto result = vmaCreateBuffer(allocator, &buffer_info, &allocation_info, &buffer.buffer, &buffer.allocation, nullptr);

                void* data;
                vmaMapMemory(allocator, allocation, &data);
                memcpy(data, &buffer_data, stride);
                vmaUnmapMemory(allocator, allocation);
            }
        }
    };

    template <typename TUniformType>
    struct VkUniformBuffer : public VkMappable<TUniformType> {
        VkDescriptorBufferInfo descriptor_info() {
            VkDescriptorBufferInfo info{};
            info.buffer = VkMemory::buffer;
            info.offset = 0;
            info.range = VkMappable<TUniformType>::stride;
            return info;
        }
    private:
        int m_items{ 0 };
    };

    template <typename TMeshAttributeType>
    struct VkMeshBuffer : VkTransferable<TMeshAttributeType>{
        size_t count{ 0 };
        static constexpr size_t stride = sizeof(TMeshAttributeType);
        VkBuffer buffer{ VK_NULL_HANDLE };
        VmaAllocation allocation;
        VmaAllocator* allocator{ nullptr };

    };

    struct VkTransferBuffer {
        VkTransferBuffer(const VkTransferBuffer& t_buffer) {
            buffer_offset.store(t_buffer.buffer_offset);
            buffer_size.store(t_buffer.buffer_size);
            buffer = t_buffer.buffer;
            allocation = t_buffer.allocation;
            allocator = t_buffer.allocator;
        }
        VkTransferBuffer() = default;
        std::atomic<size_t> buffer_offset{ 0 };
        std::atomic<size_t> buffer_size{ 0 };
        VkBuffer buffer{ VK_NULL_HANDLE };
        VmaAllocation allocation;
        VmaAllocator allocator{ nullptr };
        void reset() {
            buffer_offset.store(0);
        }

        void reserve(size_t r) {
            buffer_size.store(r);
        }
        
        template <typename TDataType>
        void push_back(std::vector<TDataType>& buffer_data) {
            constexpr size_t stride = sizeof(TDataType);
            const size_t byte_size = stride * buffer_data.size();
            const auto offset = buffer_offset.load();
            if (buffer && allocator && byte_size + offset <= buffer_size) {
                void* data;
                vmaMapMemory(allocator, allocation, &data);
                data = static_cast<void*>(static_cast<char*>(data) + offset);
                memcpy(data, buffer_data.data(), byte_size);
                vmaUnmapMemory(allocator, allocation);
                buffer_offset.fetch_add(byte_size);
            }
        }

        template <typename TDataType>
        void copy(TDataType* buffer_data, size_t copy_size) {
            constexpr size_t stride = sizeof(TDataType);
            const size_t byte_size = stride * copy_size;
            const auto offset = buffer_offset.load();
            if (buffer && allocator && byte_size + offset <= buffer_size) {
                void* data;
                vmaMapMemory(allocator, allocation, &data);
                data = static_cast<void*>(static_cast<char*>(data) + offset);
                memcpy(data, buffer_data, byte_size);
                vmaUnmapMemory(allocator, allocation);
                buffer_offset.fetch_add(byte_size);
            }
        }
        

        size_t size() {
            return buffer_size.load();
        }
    };

    using VkSceneBuffer = VkUniformBuffer<scene_uniform>;
    using VkLightBuffer = VkUniformBuffer<lighting_uniform>;
    using VkVertexBuffer = VkMeshBuffer<umbra::geometry::vertex>;
    using VkIndexBuffer = VkMeshBuffer<uint32_t>;
    struct VkMesh {
        VkBuffer vertices;
        VkBuffer indices;
        int vertex_count;
        int index_count;
    };

    struct VkQueueFamilyIndices{
        int compute{-1};
        int transfer{-1};
        int graphics{-1};
        int present{-1};
    };

//class vulkan_render_graph;
class vulkan_device : public graphics::device{
public:
    virtual ~vulkan_device() override;
    virtual core::UMBRA_RESULT init() override;
    virtual core::UMBRA_RESULT deinit() override;

    template <typename TBufferType>
    VkUniformBuffer<TBufferType> create_uniform_buffer(size_t buffer_size){
        VkUniformBuffer<TBufferType> buffer;
        buffer.allocator = allocator();
        create_buffer(allocator(),
            buffer.buffer,
            buffer.allocation,
            buffer.stride * buffer_size,
            VkBufferUsageFlagBits::VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
            VkMemoryPropertyFlagBits::VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT,
            VkMemoryPropertyFlagBits::VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
            VmaAllocationCreateFlagBits::VMA_ALLOCATION_CREATE_MAPPED_BIT,
            VK_SHARING_MODE_EXCLUSIVE, nullptr);
        return buffer;
    }
    
    template <typename TVertexType> 
    VkMesh create_mesh_buffer(std::vector<TVertexType>& vertices, std::vector<uint32_t>& indices) {
        auto queue_indices = buffer_queue_indices();
        VkMeshBuffer<TVertexType> vertex_buffer;
        size_t vertex_buffer_bytes = vertex_buffer.stride * vertices.size();
        vertex_buffer.allocator = &m_allocator;
        vertex_buffer.count = vertices.size();

        VkMeshBuffer<uint32_t> index_buffer;
        index_buffer.count = indices.size();
        size_t index_buffer_bytes = index_buffer.stride * indices.size();
        index_buffer.allocator = &m_allocator;

        VkTransferBuffer transfer_buffer;
        transfer_buffer.allocator = allocator();
        transfer_buffer.reserve(index_buffer_bytes + vertex_buffer_bytes);
        create_buffer(m_allocator, vertex_buffer.buffer, vertex_buffer.allocation, vertex_buffer_bytes, static_cast<VkBufferUsageFlagBits>(VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT), VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, static_cast<VkMemoryPropertyFlagBits>(0), static_cast<VmaAllocationCreateFlagBits>(0), VK_SHARING_MODE_CONCURRENT, &queue_indices);
        if(indices.size() > 0)
        create_buffer(m_allocator, index_buffer.buffer, index_buffer.allocation, index_buffer_bytes, static_cast<VkBufferUsageFlagBits>(VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_INDEX_BUFFER_BIT), VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, static_cast<VkMemoryPropertyFlagBits>(0), static_cast<VmaAllocationCreateFlagBits>(0), VK_SHARING_MODE_CONCURRENT, &queue_indices);
        create_buffer(allocator(),
            transfer_buffer.buffer,
            transfer_buffer.allocation,
            transfer_buffer.size(),
            VkBufferUsageFlagBits::VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
            VkMemoryPropertyFlagBits::VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT,
            VkMemoryPropertyFlagBits::VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
            VmaAllocationCreateFlagBits::VMA_ALLOCATION_CREATE_MAPPED_BIT,
            VK_SHARING_MODE_EXCLUSIVE,
            nullptr
        );
        VkMesh mesh;

        if (indices.size() > 0) {
            mesh.indices = index_buffer.buffer;
            mesh.index_count = index_buffer.count;
        }
        mesh.vertices = vertex_buffer.buffer;
        mesh.vertex_count = vertex_buffer.count;

        //std::thread([transfer_buffer,this, vertex_buffer, index_buffer, &vertices, &indices, vertex_buffer_bytes, index_buffer_bytes]() mutable {
        
            transfer_buffer.push_back<TVertexType>(vertices);
            if (indices.size() > 0)
            transfer_buffer.push_back<uint32_t>(indices);

            auto cmd = m_transfer_command_pool->cycle();
            auto queue = m_transfer_queue;
            VkBufferCopy copyRegion{};
            copyRegion.size = vertex_buffer_bytes;
            copyRegion.srcOffset = 0;
            VkCommandBufferBeginInfo begin_info{};
            begin_info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
            begin_info.flags = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
            vkBeginCommandBuffer(cmd, &begin_info);
            vkCmdCopyBuffer(cmd, transfer_buffer.buffer, vertex_buffer.buffer, 1, &copyRegion);
            if (indices.size() > 0) {
                copyRegion.size = index_buffer_bytes;
                copyRegion.srcOffset = vertex_buffer_bytes;
                vkCmdCopyBuffer(cmd, transfer_buffer.buffer, index_buffer.buffer, 1, &copyRegion);

            }
                vkEndCommandBuffer(cmd);
            queue->enqueue(cmd);
            //queue->execute_batch();
            //}).detach();
            
        return mesh;
    }

    VkTexture create_texture(std::filesystem::path& texture_path) {
        auto queue_indices = buffer_queue_indices();

        int texWidth, texHeight, texChannels;
        stbi_uc* pixels = stbi_load(texture_path.string().c_str(), &texWidth, &texHeight, &texChannels, STBI_rgb_alpha);
        VkDeviceSize imageSize = texWidth * texHeight * 4;

        if (!pixels) {
            LOG(ERROR) << "Unable to read texture.";
        }

        VkTexture texture{};
        texture.height = texHeight;
        texture.width = texWidth;
        texture.layers = 1;
        texture.levels = 1;
        texture.layout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        
        VkTransferBuffer transfer_buffer;
        transfer_buffer.allocator = allocator();
        transfer_buffer.reserve(imageSize);

        create_buffer(allocator(),
            transfer_buffer.buffer,
            transfer_buffer.allocation,
            transfer_buffer.size(),
            VkBufferUsageFlagBits::VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
            VkMemoryPropertyFlagBits::VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT,
            VkMemoryPropertyFlagBits::VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
            VmaAllocationCreateFlagBits::VMA_ALLOCATION_CREATE_MAPPED_BIT,
            VK_SHARING_MODE_EXCLUSIVE,
            nullptr
        );

        transfer_buffer.copy(pixels, imageSize);

        stbi_image_free(pixels);

        create_image(texWidth, texHeight, VK_FORMAT_R8G8B8A8_SRGB,
            VK_IMAGE_TILING_OPTIMAL,
            VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
            VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, texture.image, texture.allocation, m_allocator, VK_SHARING_MODE_CONCURRENT, &queue_indices);


        auto cmd = m_command_pool->cycle();
        auto queue = m_graphics_queue;
        VkBufferCopy copyRegion{};
        copyRegion.size = imageSize;
        copyRegion.srcOffset = 0;
        VkCommandBufferBeginInfo begin_info{};
        begin_info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
        begin_info.flags = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        vkBeginCommandBuffer(cmd, &begin_info);
        
        VkImageSubresourceRange range{};
        range.aspectMask = VkImageAspectFlagBits::VK_IMAGE_ASPECT_COLOR_BIT;
        range.baseArrayLayer = 0;
        range.baseMipLevel = 0;
        range.layerCount = 1;
        range.levelCount = 1;

        insert_image_memory_barrier(cmd, texture.image,
            static_cast<VkAccessFlagBits>(0),
            VkAccessFlagBits::VK_ACCESS_TRANSFER_WRITE_BIT,
            VK_IMAGE_LAYOUT_UNDEFINED,
            VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
            VkPipelineStageFlagBits::VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VkPipelineStageFlagBits::VK_PIPELINE_STAGE_TRANSFER_BIT,
            range, VK_QUEUE_FAMILY_IGNORED, VK_QUEUE_FAMILY_IGNORED);

        VkBufferImageCopy region{};
        region.bufferOffset = 0;
        region.bufferRowLength = 0;
        region.bufferImageHeight = 0;

        region.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        region.imageSubresource.mipLevel = 0;
        region.imageSubresource.baseArrayLayer = 0;
        region.imageSubresource.layerCount = 1;

        region.imageOffset = { 0, 0, 0 };
        region.imageExtent = {
            static_cast<uint32_t>(texWidth),
            static_cast<uint32_t>(texHeight),
            1
        };

        vkCmdCopyBufferToImage(
            cmd,
            transfer_buffer.buffer,
            texture.image,
            VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
            1,
            &region
        );

        insert_image_memory_barrier(cmd, texture.image,
            VkAccessFlagBits::VK_ACCESS_TRANSFER_WRITE_BIT,
            VkAccessFlagBits::VK_ACCESS_SHADER_READ_BIT,
            VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
            VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
            VkPipelineStageFlagBits::VK_PIPELINE_STAGE_TRANSFER_BIT, VkPipelineStageFlagBits::VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
            range, VK_QUEUE_FAMILY_IGNORED, VK_QUEUE_FAMILY_IGNORED);

        vkEndCommandBuffer(cmd);

        queue->execute_cmd_blocking(cmd,m_fence_pool);

        VkImageViewCreateInfo viewInfo{};
        viewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        viewInfo.image = texture.image;
        viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
        viewInfo.format = VK_FORMAT_R8G8B8A8_SRGB;
        viewInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        viewInfo.subresourceRange.baseMipLevel = 0;
        viewInfo.subresourceRange.levelCount = 1;
        viewInfo.subresourceRange.baseArrayLayer = 0;
        viewInfo.subresourceRange.layerCount = 1;

        VK_CHECK_SUCCESS(vkCreateImageView(m_device, &viewInfo, nullptr, &texture.view));

        VkPhysicalDeviceProperties properties{};
        vkGetPhysicalDeviceProperties(m_physical_device, &properties);

        VkSamplerCreateInfo samplerInfo{};
        samplerInfo.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
        samplerInfo.magFilter = VK_FILTER_LINEAR;
        samplerInfo.minFilter = VK_FILTER_LINEAR;
        samplerInfo.addressModeU = VK_SAMPLER_ADDRESS_MODE_REPEAT;
        samplerInfo.addressModeV = VK_SAMPLER_ADDRESS_MODE_REPEAT;
        samplerInfo.addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT;
        samplerInfo.anisotropyEnable = VK_TRUE;
        samplerInfo.maxAnisotropy = properties.limits.maxSamplerAnisotropy;
        samplerInfo.borderColor = VK_BORDER_COLOR_INT_OPAQUE_BLACK;
        samplerInfo.unnormalizedCoordinates = VK_FALSE;
        samplerInfo.compareEnable = VK_FALSE;
        samplerInfo.compareOp = VK_COMPARE_OP_ALWAYS;
        samplerInfo.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;

        vkCreateSampler(m_device, &samplerInfo, nullptr, &texture.sampler);

        return texture;
    }

    
    static core::UMBRA_RESULT create_instance(VkInstance* instance, VkDebugUtilsMessengerEXT* messenger);
    static core::UMBRA_RESULT create_device(VkInstance* instance, VkDevice* logical_device, VkPhysicalDevice* physical_device, VkQueueFamilyIndices* indices);
    static std::optional<std::vector<VkPhysicalDevice>> query_gpus(VkInstance* instance);
    static core::UMBRA_RESULT create_allocator(VkInstance* instance, VkDevice* device, VkPhysicalDevice* physical_device, VmaAllocator* allocator);
    static void insert_image_memory_barrier(
            VkCommandBuffer cmdbuffer,
            VkImage image,
            VkAccessFlags srcAccessMask,
            VkAccessFlags dstAccessMask,
            VkImageLayout oldImageLayout,
            VkImageLayout newImageLayout,
            VkPipelineStageFlags srcStageMask,
            VkPipelineStageFlags dstStageMask,
            VkImageSubresourceRange subresourceRange,
        uint32_t src_queue_family = VK_QUEUE_FAMILY_IGNORED, uint32_t dst_queue_family = VK_QUEUE_FAMILY_IGNORED);
    static void create_buffer(VmaAllocator allocator, VkBuffer& buffer,
        VmaAllocation& allocation,
        size_t buffer_size,
        VkBufferUsageFlagBits usage_flags,
        VkMemoryPropertyFlagBits required_memory_flags,
        VkMemoryPropertyFlagBits preferred_memory_flags,
        VmaAllocationCreateFlagBits allocation_flags,
        VkSharingMode sharing_mode,
        std::vector<uint32_t>* queue_indices);

    void create_image(uint32_t width, uint32_t height, VkFormat format, VkImageTiling tiling, VkImageUsageFlags usage, VkMemoryPropertyFlags properties, VkImage& image, VmaAllocation& allocation, VmaAllocator allocator, VkSharingMode sharing_mode = VK_SHARING_MODE_EXCLUSIVE,
        std::vector<uint32_t>* queue_indices = nullptr);
    VkInstance instance();
    VkDevice device();
    VkPhysicalDevice physical_device();
    VmaAllocator allocator();
    VkQueueFamilyIndices& family();
    std::shared_ptr<VkFencePool> f_pool();
    std::shared_ptr<VkSemaphorePool> s_pool();
    std::shared_ptr<command_queue> graphics_queue();
    std::shared_ptr<command_buffer_pool<SINGLE_BUFFER>> command_pool();
    std::shared_ptr<command_queue> transfer_queue();
    std::vector<uint32_t> buffer_queue_indices();
private:
    void populate_queues(VkQueueFamilyIndices* indices, std::shared_ptr<command_queue> queue);
    VkDebugUtilsMessengerEXT m_vulkan_debug_messenger;
    VkInstance m_instance {VK_NULL_HANDLE};
    VkDevice m_device{VK_NULL_HANDLE};
    VkPhysicalDevice m_physical_device{VK_NULL_HANDLE};
    VkQueueFamilyIndices m_families;
    VmaAllocator m_allocator;
    std::shared_ptr<command_queue> m_graphics_queue;
    std::shared_ptr<command_queue> m_transfer_queue;
    std::shared_ptr<command_buffer_pool<SINGLE_BUFFER>> m_command_pool;
    std::shared_ptr<command_buffer_pool<TRIPLE_BUFFER>> m_transfer_command_pool;
    std::shared_ptr<VkFencePool> m_fence_pool;
    std::shared_ptr<VkSemaphorePool> m_semaphore_pool;
    std::shared_ptr<VkImageViewPool> m_image_view_pool;
    std::vector<std::function<void()>> m_memory_queue;
    bool m_initialized{false};
};

}

#endif //UMBRA_VISUALIZATION_VULKAN_DEVICE_H
