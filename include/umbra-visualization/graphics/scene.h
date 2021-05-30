//
// Created by Craig Scott on 11/26/20.
//

#ifndef UMBRA_VISUALIZATION_SCENE_H
#define UMBRA_VISUALIZATION_SCENE_H


#include "umbra-visualization/core/umbra_types.h"
#include "umbra-visualization/graphics/device.h"
#include "umbra-visualization/geometry/mesh.h"
#include <memory>
#include <filesystem>
namespace umbra::graphics {

		struct scene_object_push_constants {
			uint32_t mesh_id;
			uint32_t trf_id;
			uint32_t tex_id;
		};

		struct scene_object {
			std::string name;
			scene_object_push_constants ids;
		};

		class scene {
		public:
			virtual ~scene() {};
			virtual uint32_t create_mesh(std::filesystem::path mesh_path) = 0;
			virtual uint32_t create_mesh(geometry::mesh m) = 0;
			virtual uint32_t create_texture(std::filesystem::path texture_path) = 0;
			virtual uint32_t create_trf(glm::mat4 trf) = 0;
			virtual void update_trf(glm::mat4 trf) = 0;
			
			//virtual uint32_t load_resource()
		};
}

#endif //UMBRA_VISUALIZATION_SCENE_H
