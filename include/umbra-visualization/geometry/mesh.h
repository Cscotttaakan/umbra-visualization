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

    namespace vertex_traits {
        struct pos_trait {
            alignas(16) glm::vec3 pos;
        };

        struct norm_trait {
            alignas(16) glm::vec3 norm;
        };

        struct color_trait {
            alignas(16) glm::vec3 color;
        };

        struct tex_trait {
            alignas(8) glm::vec2 texcoord;
        };
    }

    template <class ... TVertexTraits>
    struct vertex_impl : TVertexTraits...{};

    using vertex = vertex_impl <vertex_traits::pos_trait, vertex_traits::norm_trait, vertex_traits::color_trait, vertex_traits::tex_trait> ;
    using line_vertex = vertex_impl <vertex_traits::pos_trait, vertex_traits::color_trait>;
    using ctrl_pt = vertex_impl <vertex_traits::pos_trait, vertex_traits::color_trait>;

    struct mesh {
        static std::vector<mesh> load_mesh_obj(const char *filepath);

        std::vector<vertex> m_vertices;
        std::vector<uint32_t> m_indices;
    };
}

#endif //UMBRA_VISUALIZATION_MESH_H
