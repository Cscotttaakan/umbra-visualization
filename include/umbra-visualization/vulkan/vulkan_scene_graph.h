//
// Created by Craig Scott on 12/29/20.
//

#ifndef UMBRA_VISUALIZATION_VULKAN_SCENE_GRAPH_H
#define UMBRA_VISUALIZATION_VULKAN_SCENE_GRAPH_H
#include <umbra-visualization/vulkan/vulkan_types.h>
#include <umbra-visualization/vulkan/vulkan_device.h>
#include <vector>
#include <string>
namespace umbra::vulkan {
    class vulkan_scene_graph {
        vulkan_scene_graph(std::shared_ptr<vulkan_device> device) : m_device(device){
        };

        VkSceneBuffer& create_scene_buffer(size_t size);
        std::shared_ptr<vulkan_device> m_device;
        std::vector<VkMesh> m_meshes;
        std::vector<VkTexture> m_textures;
        std::vector<VkSceneBuffer> m_scenes;
        std::vector<VkLightBuffer> m_lights;
    };
}
#endif //UMBRA_VISUALIZATION_VULKAN_SCENE_GRAPH_H
