//
// Created by Craig Scott on 11/28/20.
//
#include <iostream>
#include <filesystem>
#include <umbra-visualization/vulkan/vulkan_device.h>
#include <umbra-visualization/vulkan/vulkan_render_graph.h>
#include <umbra-visualization/vulkan/vulkan_swapchain.h>
#include <umbra-visualization/vulkan/vulkan_scene.h>
#include <umbra-visualization/core/umbra_types.h>
#include <umbra-visualization/geometry/mesh.h>
#include <umbra-visualization/geometry/bspline.h>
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
int main() {

    std::filesystem::path shader_path{ "../../../shaders/" };
    constexpr auto window_width = 1680;
    constexpr auto window_height = 1050;
    if (!glfwInit())
    {
        // Initialization failed
    }
    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);

    std::shared_ptr<Camera> shadow_camera = std::make_shared<Camera>();
    shadow_camera->SetMode(ORTHO);
    shadow_camera->SetPosition(glm::vec3(30, 30, 30));
    shadow_camera->SetLookAt(glm::vec3(0, 0, 0));
    shadow_camera->SetClipping(0.1, 100);
    shadow_camera->SetFOV(45);
    shadow_camera->SetViewport(0, 0, 1024, 1024);
    shadow_camera->OrthoZoom(20.0f);

    std::shared_ptr<Camera> camera = std::make_shared<Camera>();
    camera->SetMode(FREE);
    camera->SetPosition(glm::vec3(10, 10, 10));
    camera->SetLookAt(glm::vec3(0, 0, 0));
    camera->SetClipping(0.1f, 100);
    camera->SetFOV(45);
    camera->SetViewport(0, 0, window_width, window_height);
    camera->OrthoZoom(20.0f);
    std::shared_ptr<glfw_window> window = std::make_shared<glfw_window>(window_width, window_height, "Vulkan", camera);

    void* native_handle = window->native_handle();
    auto handle = window->handle();
    logger::init();
    std::shared_ptr<vulkan_device> device = std::make_shared<vulkan_device>();
    device->init();
    std::shared_ptr<vulkan_render_graph> graph = std::make_shared<vulkan_render_graph>(device);
    std::shared_ptr<vulkan_swapchain<swapchain_type::NATIVE, buffer_type::SINGLE_BUFFER>> headless_swapchain =
        std::make_shared<vulkan_swapchain<swapchain_type::NATIVE, buffer_type::SINGLE_BUFFER>>(device, native_handle);
    std::shared_ptr<vulkan_scene> scene = std::make_shared<vulkan_scene>(device);
    headless_swapchain->create(window_width, window_height, false);
    graph->attach_swapchain(headless_swapchain);

    std::array<float, 4> color = { 1.0f,1.0f,1.0f,1.0f };

    auto attachment = vulkan_framebuffer_attachment::create(attachment_type::COLOR,
        buffer_type::SINGLE_BUFFER,
        window_width,
        window_height,
        1,
        VK_SAMPLE_COUNT_1_BIT,
        VK_FORMAT_R8G8B8A8_UNORM,
        VK_IMAGE_TILING_OPTIMAL,
        VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT,
        VMA_MEMORY_USAGE_GPU_ONLY,
        VK_IMAGE_ASPECT_COLOR_BIT,
        device,
        graph);

    auto depth_attachment = vulkan_framebuffer_attachment::create(attachment_type::DEPTH_STENCIL,
        buffer_type::SINGLE_BUFFER,
        window_width,
        window_height,
        1,
        VK_SAMPLE_COUNT_1_BIT,
        VK_FORMAT_D32_SFLOAT,
        VK_IMAGE_TILING_OPTIMAL,
        VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT,
        VMA_MEMORY_USAGE_GPU_ONLY,
        VK_IMAGE_ASPECT_DEPTH_BIT,
        device,
        graph);
    std::vector<vulkan_framebuffer_attachment> attachments;
    attachments.push_back(attachment);
    attachments.push_back(depth_attachment);
    auto& pass = vulkan_render_pass::create("Tessellate Lines Pass", attachments, buffer_type::SINGLE_BUFFER, color, device, graph);

    //Create resources
    std::filesystem::path resource_path{ "../../../resources/" };
    std::filesystem::path cube_texture_path{ resource_path.string() + "/textures/Stone.png" };

    auto camera_buffer = device->create_uniform_buffer<scene_uniform>(1);
    auto light_buffer = device->create_uniform_buffer<lighting_uniform>(1);
    auto trf_buffer = device->create_uniform_buffer<trf_uniform>(1);
    auto tess_level_buffer = device->create_uniform_buffer<tess_level_uniform>(1);

    // Construct renderpasses here
    //Create rendergraph


    std::filesystem::path vert_path{ shader_path.string() / std::filesystem::path("linesvert.spv") };
    std::filesystem::path frag_path{ shader_path.string() / std::filesystem::path("linesfrag.spv") };


    VkShaderInfo test_shader;
    test_shader
        .add_shader_stage(VK_SHADER_STAGE_VERTEX_BIT, vert_path.string())
        .add_shader_stage(VK_SHADER_STAGE_FRAGMENT_BIT, frag_path.string())
        .add_binding({ 0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1, VK_SHADER_STAGE_VERTEX_BIT, nullptr })
        .add_vertex_input({ { 0,0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(umbra::geometry::ctrl_pt,pos) },
        { 1,0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(umbra::geometry::ctrl_pt,color) } })
        .set_vertex_size<umbra::geometry::ctrl_pt>()
        .set_topology(VK_PRIMITIVE_TOPOLOGY_LINE_STRIP);
    auto node = pass.attach_node("Line Strip", test_shader);
    auto& shader_node = node->shader();
    shader_node
        .bind_resource(0, 1, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, camera_buffer.descriptor_info());

    std::filesystem::path pvert_path{ shader_path.string() / std::filesystem::path("pointsvert.spv") };
    std::filesystem::path pfrag_path{ shader_path.string() / std::filesystem::path("pointsfrag.spv") };

    VkShaderInfo point_shader;
    point_shader
        .add_shader_stage(VK_SHADER_STAGE_VERTEX_BIT, pvert_path.string())
        .add_shader_stage(VK_SHADER_STAGE_FRAGMENT_BIT, pfrag_path.string())
        .add_binding({ 0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1, VK_SHADER_STAGE_VERTEX_BIT, nullptr })
        .add_vertex_input({ { 0,0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(umbra::geometry::ctrl_pt,pos) },
        { 1,0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(umbra::geometry::ctrl_pt,color) } })
        .set_vertex_size<umbra::geometry::ctrl_pt>()
        .set_topology(VK_PRIMITIVE_TOPOLOGY_POINT_LIST);
    auto point_node = pass.attach_node("Point Node", point_shader);
    auto& point_shader_node = point_node->shader();
    point_shader_node
        .bind_resource(0, 1, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, camera_buffer.descriptor_info());

    umbra::geometry::ctrl_pt v1;
    v1.pos = { 0.0f,0.0f,-5.0f };
    v1.color = { 1.0f,0.0f,0.0f };
    umbra::geometry::ctrl_pt v2;
    v2.pos = { 0.0f,0.0f,4.0f };
    v2.color = { 1.0f,0.0f,0.0f };
    umbra::geometry::ctrl_pt v3;
    v3.pos = { 8.0f,0.0f,8.0f };
    v3.color = { 1.0f,0.0f,0.0f };
    umbra::geometry::ctrl_pt v4;
    v4.pos = { 4.0f,0.0f,0.0f };
    v4.color = { 1.0f,0.0f,0.0f };
    umbra::geometry::ctrl_pt v5;
    v5.pos = { -5.0f,0.0f,0.0f };
    v5.color = { 1.0f,0.0f,0.0f };
    std::vector<umbra::geometry::ctrl_pt> ctrl_pts{ v1, v2, v3, v4, v5 };

    umbra::geometry::bspline bc("Dummy Hull ID", umbra::geometry::rationality::nonrational, umbra::geometry::periodicity::open, 5, 0, { ctrl_pts });
    auto verts = bc.generate_2D_bspline(100);
    std::vector<uint32_t> indices;
    auto line_list = device->create_mesh_buffer(verts, indices);
    node->m_meshes.push_back(line_list);
    auto point_list = device->create_mesh_buffer(ctrl_pts, indices);
    node->m_meshes.push_back(point_list);
    point_node->m_meshes.push_back(point_list);

    while (!glfwWindowShouldClose(handle))
    {
        auto frame = headless_swapchain->acquire_next_frame();


        window->process_inputs();
        scene_uniform ubo{};
        camera->Update();
        camera->GetMatricies(ubo.projection, ubo.view);
        ubo.projection[1][1] *= -1;
        camera_buffer.update(ubo);
        //Memory ops

        lighting_uniform lubo{};
        lubo.eye_pos = glm::vec3(camera->camera_position);
        lubo.light_color = glm::vec3(1.0f, 1.0f, 1.0f);
        lubo.light_pos = glm::vec3(-1.0f, -1.0f, -1.0f);
        light_buffer.update(lubo);

        auto transfer_queue = device->transfer_queue();
        transfer_queue->execute_batch(frame, VK_PIPELINE_STAGE_TRANSFER_BIT);
        //frame.wait();
        //Draw ops
        auto graphics_queue = device->graphics_queue();
        //Kind of sketch since you need to acquire frame before generated commands but ok
        auto commands = graph->generate_render_graph_commands();
        graphics_queue->enqueue(commands);
        graphics_queue->execute_batch(frame);
        //frame.wait();
        headless_swapchain->present_frame(frame);
        //Present frame
        glfwPollEvents();
    }
    //if (rdoc_api) rdoc_api->EndFrameCapture(NULL, NULL);

    //vulkan_framebuffer_attachment::save_screenshot("renderpass.ppm", attachment, pass, device, graph);

    glfwTerminate();
    return 0;
}