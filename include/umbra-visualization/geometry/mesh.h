//
// Created by Craig Scott on 11/26/20.
//

#ifndef UMBRA_VISUALIZATION_MESH_H
#define UMBRA_VISUALIZATION_MESH_H
#include <glm/glm.hpp>
#include <vector>
namespace umbra::geometry {
    struct face {
        uint32_t v1, v2, v3;
    };

    struct vertex {
        glm::vec3 pos;
        glm::vec3 norm;
        glm::vec3 tangent;
        glm::vec3 bitangent;
        glm::vec2 texcoord;
    };

    struct mesh {
        static std::vector<mesh> load_mesh_gltf(const char *filepath);

        std::vector<vertex> m_vertices;
        std::vector<face> m_faces;
    };
}

#endif //UMBRA_VISUALIZATION_MESH_H
