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
        glm::vec3 color;
        glm::vec2 texcoord;
        /*
        glm::vec3 tangent;
        glm::vec3 bitangent;
        */
    };

    struct mesh {
        static std::vector<mesh> load_mesh_obj(const char *filepath);

        std::vector<vertex> m_vertices;
        std::vector<uint32_t> m_indices;
    };
}

#endif //UMBRA_VISUALIZATION_MESH_H
