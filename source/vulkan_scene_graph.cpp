//
// Created by Craig Scott on 12/29/20.
//
#include <umbra-visualization/vulkan/vulkan_scene_graph.h>
#include <umbra-visualization/core/utility.h>
#include <stddef.h>
namespace umbra::vulkan{

    VkSceneBuffer& vulkan_scene_graph::create_scene_buffer(size_t size) {
        m_scenes.push_back(m_device->create_uniform_buffer<scene_uniform>(size));
        return m_scenes.back();
    }

}

