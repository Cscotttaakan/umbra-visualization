//
// Created by Craig Scott on 11/28/20.
//
#include <iostream>
#include <filesystem>
#include <umbra-visualization/vulkan/vulkan_device.h>
#include <umbra-visualization/vulkan/vulkan_render_graph.h>
#include <umbra-visualization/vulkan/vulkan_swapchain.h>
#include <umbra-visualization/core/umbra_types.h>
#include <umbra-visualization/geometry/mesh.h>
#include <umbra-visualization/vulkan/vulkan_types.h>
#include <umbra-visualization/graphics/camera.h>
#include <umbra-visualization/graphics/window.h>

#include "renderdoc/app/renderdoc_app.h"

#include "glfw/include/GLFW/glfw3.h"

#include <thread>

#ifdef _WIN32
#define GLFW_EXPOSE_NATIVE_WIN32
#endif
#include "glfw/include/GLFW/glfw3native.h"

//#include "umbra-visualization/graphics/camera.h"

RENDERDOC_API_1_1_2* rdoc_api = NULL;
using namespace umbra::core;
using namespace umbra::geometry;
using namespace umbra::vulkan;
using namespace umbra::graphics;
int main(){


    if (!glfwInit())
    {
        // Initialization failed
    }
    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);

    std::shared_ptr<Camera> camera = std::make_shared<Camera>();
    camera->SetMode(FREE);
    camera->SetPosition(glm::vec3(0, 0, -10));
    camera->SetLookAt(glm::vec3(0, 0, 0));
    camera->SetClipping(.1, 1000);
    camera->SetFOV(45);
    camera->SetViewport(0, 0, 800, 600);
    std::shared_ptr<glfw_window> window = std::make_shared<glfw_window>(800,600,"Vulkan",camera);

    void* native_handle = window->native_handle();
    auto handle = window->handle();
    logger::init();
    std::shared_ptr<vulkan_device> device = std::make_shared<vulkan_device>();
    device->init();
    std::shared_ptr<vulkan_render_graph> graph = std::make_shared<vulkan_render_graph>(device);
    std::shared_ptr<vulkan_swapchain<swapchain_type::NATIVE, buffer_type::SINGLE_BUFFER>> headless_swapchain =
            std::make_shared<vulkan_swapchain<swapchain_type::NATIVE, buffer_type::SINGLE_BUFFER>>(device,native_handle);
    headless_swapchain->create(800, 600, false);
    graph->attach_swapchain(headless_swapchain);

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
            std::array<float,4> color = {1.0f,1.0f,1.0f,1.0f};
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
            .add_binding({0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1, VK_SHADER_STAGE_VERTEX_BIT, nullptr})
            .add_binding({1, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr});

            auto camera_buffer = device->create_uniform_buffer<scene_uniform>(1);
            auto light_buffer = device->create_uniform_buffer<lighting_uniform>(1);
            auto& node = pass.attach_node("TestNode",test_shader);
            auto& shader_node = node.shader();
            shader_node
                .bind_resource(1, 1, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, light_buffer.descriptor_info())
                .bind_resource(0, 1, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, camera_buffer.descriptor_info());

            std::filesystem::path resource_path{ RESOURCE_PATH };
            std::filesystem::path cube_path{ resource_path.string() / std::filesystem::path("cube.obj") };
            std::thread([&]() {
                auto meshes = umbra::geometry::mesh::load_mesh_obj(cube_path.string().c_str());
                auto mesh = meshes.front();
                auto cube_buffer = device->create_mesh_buffer(mesh.m_vertices, mesh.m_indices);
                node.m_meshes.push_back(cube_buffer);
                }
            ).detach();

            if (HMODULE mod = GetModuleHandleA("renderdoc.dll"))
            {
                pRENDERDOC_GetAPI RENDERDOC_GetAPI =
                    (pRENDERDOC_GetAPI)GetProcAddress(mod, "RENDERDOC_GetAPI");
                int ret = RENDERDOC_GetAPI(eRENDERDOC_API_Version_1_1_2, (void**)&rdoc_api);
                assert(ret == 1);
            }

            //if (rdoc_api) rdoc_api->StartFrameCapture(NULL, NULL);

            while (!glfwWindowShouldClose(handle))
            {
                static auto startTime = std::chrono::high_resolution_clock::now();

                auto currentTime = std::chrono::high_resolution_clock::now();
                float time = std::chrono::duration<float, std::chrono::seconds::period>(currentTime - startTime).count();
                window->process_inputs();
                scene_uniform ubo{};
                camera->Update();
                camera->GetMatricies(ubo.projection, ubo.view, ubo.model);
                camera_buffer.update(ubo);
                //ubo.projection[1][1] *= -1;
                //Memory ops
                
                lighting_uniform lubo{};
                lubo.eye_pos = glm::vec4(camera->camera_position,1.0f);
                lubo.light_color = glm::vec4(1.0f, 1.0f, 1.0f,1.0f);
                lubo.light_pos = glm::vec4(2.0f, 2.0f, 2.0f, 1.0f);
                light_buffer.update(lubo);

                auto transfer_queue = device->transfer_queue();
                transfer_queue->execute_batch();
                //Draw ops
                auto graphics_queue = device->graphics_queue();
                //Kind of sketch since you need to acquire frame before generated commands but ok
                auto frame = headless_swapchain->acquire_next_frame();
                auto commands = graph->generate_render_graph_commands();
                graphics_queue->enqueue(commands);
                graphics_queue->execute_batch(frame);
                frame.wait();
                headless_swapchain->present_frame(frame);
                //Present frame
                glfwPollEvents();
            }
            //if (rdoc_api) rdoc_api->EndFrameCapture(NULL, NULL);
            
            //vulkan_framebuffer_attachment::save_screenshot("renderpass.ppm", attachment, pass, device, graph);

            glfwTerminate();
    return 0;
}