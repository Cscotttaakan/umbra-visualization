//
// Created by Craig Scott on 11/26/20.
//

#ifndef UMBRA_VISUALIZATION_RENDER_GRAPH_H
#define UMBRA_VISUALIZATION_RENDER_GRAPH_H

#include "shader.h"
#include "umbra-visualization/core/umbra_types.h"
#include <memory>
#include <vector>
#include <unordered_map>
namespace umbra::graphics{

    using namespace core;
    class render_graph;
    class render_pass {

        int32_t m_pass_id{-1};
        int32_t m_shader{-1};
        int32_t input_pass{-1};
        int32_t output_pass{-1};

        virtual UMBRA_RESULT connect_input(int32_t pass) = 0;
        virtual UMBRA_RESULT connect_output(int32_t out) = 0;

        render_graph* m_graph{nullptr};
    };


    class render_graph{

    };
}

#endif //UMBRA_VISUALIZATION_RENDER_GRAPH_H
