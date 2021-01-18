//
// Created by Craig Scott on 11/28/20.
//
#include <iostream>
#include <filesystem>
#include <umbra-visualization/vulkan/vulkan_device.h>
#include <umbra-visualization/vulkan/vulkan_swapchain.h>
#include <umbra-visualization/core/umbra_types.h>
#include <umbra-visualization/geometry/mesh.h>
#include <umbra-visualization/vulkan/vulkan_types.h>
#define GLM_FORCE_RADIANS
#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#define GLM_ENABLE_EXPERIMENTAL
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtx/hash.hpp>
using namespace umbra::core;
using namespace umbra::geometry;
using namespace umbra::vulkan;
using namespace umbra::graphics;
int main(){

    logger::init();
    std::shared_ptr<vulkan_device> device = std::make_shared<vulkan_device>();
    device->init();
    std::shared_ptr<vulkan_render_graph> graph = std::make_shared<vulkan_render_graph>(device);
    std::shared_ptr<vulkan_swapchain<swapchain_type::HEADLESS, buffer_type::SINGLE_BUFFER>> headless_swapchain =
            std::make_shared<vulkan_swapchain<swapchain_type::HEADLESS, buffer_type::SINGLE_BUFFER>>(device);
    // Construct renderpasses here

    const int width = 800;
            const int height = 600;
            //Create rendergraph
            auto attachment = vulkan_framebuffer_attachment::create(attachment_type::COLOR,
                    buffer_type::SINGLE_BUFFER,
                    width,
                    height,
                    1,
                    VK_SAMPLE_COUNT_1_BIT,
                    VK_FORMAT_R8G8B8A8_UNORM,
                    VK_IMAGE_TILING_OPTIMAL,
                    VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT,
                    VMA_MEMORY_USAGE_GPU_ONLY,
                    VK_IMAGE_ASPECT_COLOR_BIT,
                    device,
                    graph);
            std::vector<vulkan_framebuffer_attachment> attachments;
            attachments.push_back(attachment);
            std::array<float,4> color = {1.0f,0.5f,1.0f,1.0f};
            auto& pass = vulkan_render_pass::create(attachments, buffer_type::SINGLE_BUFFER, color, device, graph);

            std::filesystem::path shader_path{SHADER_PATH};
            std::filesystem::path vert_path{shader_path.string() / std::filesystem::path("vert.spv")};
            std::filesystem::path frag_path{shader_path.string() / std::filesystem::path("frag.spv")};
            std::vector<std::string> shader_paths{
                vert_path.string(), frag_path.string()
            };

            VkShaderInfo test_shader;
            test_shader
            .add_shader_stage(shader_stages::VERTEX, vert_path.string())
            .add_shader_stage(shader_stages::FRAGMENT,frag_path.string())
            .add_binding({0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1, VK_SHADER_STAGE_VERTEX_BIT, nullptr});

            auto camera_buffer = device->create_uniform_buffer<scene_uniform>(1);
            auto& node = pass.attach_node("TestNode",test_shader);
            auto& shader_node = node.shader();
            shader_node.bind_resource(0,1, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, camera_buffer.descriptor_info());

            scene_uniform ubo{};
            ubo.model = glm::rotate(glm::mat4(1.0f), glm::radians(30.0f), glm::vec3(0.0f, 0.0f, 1.0f));
            ubo.view = glm::lookAt(glm::vec3(2.0f, 2.0f, 2.0f), glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, 1.0f));
            ubo.projection = glm::perspective(glm::radians(45.0f), 800.0f / (float) 600.0f, 0.1f, 10.0f);
            ubo.projection[1][1] *= -1;

            camera_buffer.update(ubo);

            auto commands = graph->generate_render_graph_commands();
            auto frame = headless_swapchain->acquire_next_frame();
            auto graphics_queue = device->graphics_queue();
            graphics_queue->enqueue(commands);
            graphics_queue->execute_batch(frame);
            frame.wait();
            vulkan_framebuffer_attachment::save_screenshot("renderpass.ppm", attachment, pass, device, graph);
    return 0;
}