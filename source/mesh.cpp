#include <umbra-visualization/geometry/mesh.h>
#define TINYOBJLOADER_IMPLEMENTATION
#include <tinyobjloader/tiny_obj_loader.h>
#include <umbra-visualization/core/umbra_types.h>
namespace umbra::geometry{
    std::vector<mesh> mesh::load_mesh_obj(const char * filepath) {
        tinyobj::ObjReaderConfig reader_config;
        reader_config.mtl_search_path = "./"; // Path to material files
        reader_config.triangulate = true;
        reader_config.vertex_color = false;
        tinyobj::ObjReader reader;

        if (!reader.ParseFromFile(filepath, reader_config)) {
            if (!reader.Error().empty()) {
                LOG(ERROR) << "TinyObjReader: " << reader.Error();
            }
            exit(1);
        }

        if (!reader.Warning().empty()) {
            LOG(WARNING) << "TinyObjReader: " << reader.Warning();
        }

        auto& attrib = reader.GetAttrib();
        auto& shapes = reader.GetShapes();
        auto& materials = reader.GetMaterials();
        std::vector<mesh> meshes;
        meshes.reserve(shapes.size());

        // Loop over shapes
        for (size_t s = 0; s < shapes.size(); s++) {
            // Loop over faces(polygon)
            auto& mesh_obj = shapes[s].mesh;
            auto mesh_vert_size = mesh_obj.num_face_vertices.size();
            auto& indices = mesh_obj.indices;
            mesh umbra_mesh;
            auto& umbra_verts = umbra_mesh.m_vertices;
            umbra_verts.reserve(mesh_vert_size);
            auto& umbra_indices = umbra_mesh.m_indices;
            umbra_indices.reserve(indices.size());

            size_t index_offset = 0;
            for (size_t f = 0; f < mesh_vert_size; f++) {
                int fv = shapes[s].mesh.num_face_vertices[f];
                face umbra_face;
                umbra_indices.push_back(index_offset);
                umbra_indices.push_back(index_offset + 1);
                umbra_indices.push_back(index_offset + 2);
                // Loop over vertices in the face.
                for (size_t v = 0; v < fv; v++) {
                    // access to vertex
                    vertex umbra_vertex;
                    tinyobj::index_t idx = indices[index_offset + v];
                    if (idx.vertex_index > -1) {
                        umbra_vertex.pos[0] = attrib.vertices[3 * idx.vertex_index + 0];
                        umbra_vertex.pos[1] = attrib.vertices[3 * idx.vertex_index + 1];
                        umbra_vertex.pos[2] = attrib.vertices[3 * idx.vertex_index + 2];
                    }
                    if (idx.normal_index > -1) {
                        umbra_vertex.norm[0] = attrib.normals[3 * idx.normal_index + 0];
                        umbra_vertex.norm[1] = attrib.normals[3 * idx.normal_index + 1];
                        umbra_vertex.norm[2] = attrib.normals[3 * idx.normal_index + 2];
                    }
                    if (idx.texcoord_index > -1) {
                        umbra_vertex.texcoord[0] = attrib.texcoords[2 * idx.texcoord_index + 0];
                        umbra_vertex.texcoord[1] = attrib.texcoords[2 * idx.texcoord_index + 1];
                    }
                    umbra_vertex.color[0] = 0.0f;
                    umbra_vertex.color[1] = 0.0f;
                    umbra_vertex.color[2] = 0.2f;
                    // Optional: vertex colors
                    // tinyobj::real_t red = attrib.colors[3*idx.vertex_index+0];
                    // tinyobj::real_t green = attrib.colors[3*idx.vertex_index+1];
                    // tinyobj::real_t blue = attrib.colors[3*idx.vertex_index+2];

                    umbra_verts.push_back(umbra_vertex);
                }
                index_offset += fv;

                // per-face material
                shapes[s].mesh.material_ids[f];
            }
            meshes.push_back(umbra_mesh);
        }
        return meshes;
    }
}