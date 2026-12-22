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
    std::shared_ptr<glfw_window> window = std::make_shared<glfw_window>(window_width, window_height,"Vulkan",camera);

    void* native_handle = window->native_handle();
    auto handle = window->handle();
    logger::init();
    std::shared_ptr<vulkan_device> device = std::make_shared<vulkan_device>();
    device->init();
    std::shared_ptr<vulkan_render_graph> graph = std::make_shared<vulkan_render_graph>(device);
    std::shared_ptr<vulkan_swapchain<swapchain_type::NATIVE, buffer_type::SINGLE_BUFFER>> headless_swapchain =
            std::make_shared<vulkan_swapchain<swapchain_type::NATIVE, buffer_type::SINGLE_BUFFER>>(device,native_handle);
    std::shared_ptr<vulkan_scene> scene = std::make_shared<vulkan_scene>(device);
    headless_swapchain->create(window_width, window_height, false);
    graph->attach_swapchain(headless_swapchain);

    //Create resources
    std::filesystem::path resource_path{ "../../../resources/" };
    std::filesystem::path cube_texture_path{ resource_path.string() + "/textures/Stone.png" };

    auto texture_buffer = device->create_texture(cube_texture_path);
    auto camera_buffer = device->create_uniform_buffer<scene_uniform>(1);
    auto shadow_camera_buffer = device->create_uniform_buffer<shadow_mapping_uniform>(1);
    auto light_buffer = device->create_uniform_buffer<lighting_uniform>(1);
    auto trf_buffer = device->create_uniform_buffer<trf_uniform>(1);

    // Construct renderpasses here
            //Create rendergraph

    
            auto zpass_attachment = vulkan_framebuffer_attachment::create(attachment_type::DEPTH_STENCIL,
                buffer_type::SINGLE_BUFFER,
                1024,
                1024,
                1,
                VK_SAMPLE_COUNT_1_BIT,
                VK_FORMAT_D32_SFLOAT,
                VK_IMAGE_TILING_OPTIMAL,
                VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
                VMA_MEMORY_USAGE_GPU_ONLY,
                VK_IMAGE_ASPECT_DEPTH_BIT,
                device,
                graph,
                true);
            std::vector<vulkan_framebuffer_attachment> zpass_attachments;
            zpass_attachments.push_back(zpass_attachment);
            std::array<float, 4> color = { 1.0f,1.0f,1.0f,1.0f };
            auto& zpass = vulkan_render_pass::create("ZPass", zpass_attachments, buffer_type::SINGLE_BUFFER, color, device, graph);
            auto zpass_info = zpass.get_attachment_texture(0).descriptor_info();
            std::filesystem::path zvert_path{ shader_path.string() / std::filesystem::path("zpassvert.spv") };
            std::filesystem::path zfrag_path{ shader_path.string() / std::filesystem::path("zpassfrag.spv") };

            VkShaderInfo z_shader;
            z_shader
                .add_shader_stage(VK_SHADER_STAGE_VERTEX_BIT, zvert_path.string())
                .add_shader_stage(VK_SHADER_STAGE_FRAGMENT_BIT, zfrag_path.string())
                .add_binding({ 0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1, VK_SHADER_STAGE_VERTEX_BIT, nullptr })
                .add_binding({ 1, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1, VK_SHADER_STAGE_VERTEX_BIT, nullptr })
                .set_vertex_size < umbra::geometry::vertex>()
                .add_vertex_input({ { 0,0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(umbra::geometry::vertex,pos) },
                    { 1,0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(umbra::geometry::vertex,norm) },
                    { 2,0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(umbra::geometry::vertex,color) },
                    { 3,0, VK_FORMAT_R32G32_SFLOAT, offsetof(umbra::geometry::vertex,texcoord) } });
            auto znode = zpass.attach_node("ZNode", z_shader);
            auto& zshader_node = znode->shader();
            zshader_node
                .bind_resource(0, 1, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, shadow_camera_buffer.descriptor_info())
                .bind_resource(1, 1, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, trf_buffer.descriptor_info());
            auto& znode_meshes = znode->m_meshes;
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
            auto& pass = vulkan_render_pass::create("Draw Pass", attachments, buffer_type::SINGLE_BUFFER, color, device, graph);

            std::filesystem::path vert_path{shader_path.string() / std::filesystem::path("blinnvert.spv")};
            std::filesystem::path frag_path{shader_path.string() / std::filesystem::path("blinnfrag.spv")};
            std::filesystem::path geom_path{ shader_path.string() / std::filesystem::path("blinngeom.spv") };

            VkShaderInfo test_shader;
            test_shader
                .add_shader_stage(VK_SHADER_STAGE_VERTEX_BIT, vert_path.string())
                .add_shader_stage(VK_SHADER_STAGE_FRAGMENT_BIT, frag_path.string())
                //.add_shader_stage(VK_SHADER_STAGE_GEOMETRY_BIT, geom_path.string())
                .add_binding({ 0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1, VK_SHADER_STAGE_VERTEX_BIT, nullptr })
                .add_binding({ 1, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr })
                .add_binding({ 2, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr })
                .add_binding({ 3, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1, VK_SHADER_STAGE_VERTEX_BIT, nullptr })
                .add_binding({ 4, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1, VK_SHADER_STAGE_VERTEX_BIT, nullptr })
                .add_binding({ 5, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr })
                .add_vertex_input({ { 0,0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(umbra::geometry::vertex,pos) },
                    { 1,0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(umbra::geometry::vertex,norm) },
                    { 2,0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(umbra::geometry::vertex,color) },
                    { 3,0, VK_FORMAT_R32G32_SFLOAT, offsetof(umbra::geometry::vertex,texcoord) } })
                .set_vertex_size < umbra::geometry::vertex>();
            auto node = pass.attach_node("TestNode",test_shader);
            auto& shader_node = node->shader();
            shader_node
                .bind_resource(1, 1, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, light_buffer.descriptor_info())
                .bind_resource(0, 1, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, camera_buffer.descriptor_info())
                .bind_resource(2, 1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, texture_buffer.descriptor_info())
                .bind_resource(3, 1, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, trf_buffer.descriptor_info())
                .bind_resource(4, 1, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, shadow_camera_buffer.descriptor_info())
                //Hack using first attachment
                .bind_resource(5, 1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, zpass_info);
            
            std::filesystem::path norm_vert_path{ shader_path.string() / std::filesystem::path("emitvert.spv") };
            std::filesystem::path norm_frag_path{ shader_path.string() / std::filesystem::path("emitfrag.spv") };
            std::filesystem::path norm_geom_path{ shader_path.string() / std::filesystem::path("emitgeom.spv") };

            VkShaderInfo normal_shader;
            normal_shader
                .add_shader_stage(VK_SHADER_STAGE_VERTEX_BIT, norm_vert_path.string())
                .add_shader_stage(VK_SHADER_STAGE_FRAGMENT_BIT, norm_frag_path.string())
                .add_shader_stage(VK_SHADER_STAGE_GEOMETRY_BIT, norm_geom_path.string())
                .add_binding({ 0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_GEOMETRY_BIT, nullptr })
                .add_binding({ 1, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_GEOMETRY_BIT, nullptr })
                .add_vertex_input({ { 0,0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(umbra::geometry::vertex,pos) },
                { 1,0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(umbra::geometry::vertex,norm) },
                { 2,0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(umbra::geometry::vertex,color) },
                { 3,0, VK_FORMAT_R32G32_SFLOAT, offsetof(umbra::geometry::vertex,texcoord) } })
                .set_vertex_size < umbra::geometry::vertex>();

            auto normal_pass_node = pass.attach_node("NormalNode", normal_shader);
            auto& normal_node = normal_pass_node->shader();
            normal_node
                .bind_resource(0, 1, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, camera_buffer.descriptor_info())
                .bind_resource(1, 1, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, trf_buffer.descriptor_info());
            
            std::filesystem::path low_poly_path{ resource_path.string() / std::filesystem::path("low_poly.obj") };
            std::filesystem::path cube_path{ resource_path.string() / std::filesystem::path("cube.obj") };
            std::thread([&]() {
                auto meshes = umbra::geometry::mesh::load_mesh_obj(low_poly_path.string().c_str());
                for (auto& mesh : meshes) {
                    auto mesh_buffer = device->create_mesh_buffer(mesh.m_vertices, mesh.m_indices);
                    node->m_meshes.push_back(mesh_buffer);
                    znode->m_meshes.push_back(mesh_buffer);
                    //normal_pass_node->m_meshes.push_back(mesh_buffer);
                }

                meshes = umbra::geometry::mesh::load_mesh_obj(cube_path.string().c_str());
                for (auto& mesh : meshes) {
                    auto mesh_buffer = device->create_mesh_buffer(mesh.m_vertices, mesh.m_indices);
                    node->m_meshes.push_back(mesh_buffer);
                    znode_meshes.push_back(mesh_buffer);
                    //normal_pass_node->m_meshes.push_back(mesh_buffer);
                }
                }
            ).join();

#ifdef _WIN32
            if (HMODULE mod = GetModuleHandleA("renderdoc.dll"))
            {
                pRENDERDOC_GetAPI RENDERDOC_GetAPI =
                    (pRENDERDOC_GetAPI)GetProcAddress(mod, "RENDERDOC_GetAPI");
                int ret = RENDERDOC_GetAPI(eRENDERDOC_API_Version_1_1_2, (void**)&rdoc_api);
                assert(ret == 1);
            }
#endif

            //if (rdoc_api) rdoc_api->StartFrameCapture(NULL, NULL);
            glm::vec3 position{ 0.0f,0.0f,0.0f };
            auto trf_data = glm::mat4(1.0f);
            trf_data[3][0] = position.x;
            trf_data[3][1] = position.y;
            trf_data[3][2] = position.z;

            auto trf_mat = trf_uniform{ trf_data };
            trf_buffer.update(trf_mat);
            //trf_buffer.update(trf);

            //update directional light buffer for zpass
            shadow_mapping_uniform z_ubo{};
            glm::mat4 z_proj;
            glm::mat4 z_view;

            shadow_camera->Update();
            shadow_camera->GetMatricies(z_proj, z_view);
            z_proj[1][1] *= -1;
            z_ubo.view_projection = z_proj * z_view;
            shadow_camera_buffer.update(z_ubo);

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
                lubo.light_pos = glm::vec3(-1.0f,-1.0f,-1.0f);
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