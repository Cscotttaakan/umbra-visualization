#ifndef UMBRA_VISUALIZATION_VULKAN_SCENE_H
#define UMBRA_VISUALIZATION_VULKAN_SCENE_H
#include "umbra-visualization/vulkan/vulkan_sync.h"
#include "umbra-visualization/vulkan/vulkan_device.h"
#include "umbra-visualization/graphics/scene.h"
#include <vulkan/vulkan.h>
#include <vector>
//Queue that contains vulkan commands to be executed.

namespace umbra::vulkan {
    class vulkan_scene : public umbra::graphics::scene {
	public:
		vulkan_scene() = default;
		vulkan_scene(std::shared_ptr<vulkan_device> d) : m_vulkan_device(d){}
		virtual ~vulkan_scene() override {};
		uint32_t create_mesh(std::filesystem::path mesh_path) override { return 0; };
		uint32_t create_mesh(geometry::mesh m) override { return 0; };
		uint32_t create_texture(std::filesystem::path texture_path) override { return 0; };
		uint32_t create_trf(glm::mat4 trf) override { return 0; };
		void update_trf(glm::mat4 trf) override {  };
	private:
		std::shared_ptr<vulkan_device> m_vulkan_device;
		//std::vector<
    };
}

#endif //UMBRA_VISUALIZATION_VULKAN_SCENE_H