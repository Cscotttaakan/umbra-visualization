//
// Created by Craig Scott on 12/29/20.
//

#ifndef UMBRA_VISUALIZATION_UTILITY_H
#define UMBRA_VISUALIZATION_UTILITY_H
#include "umbra-visualization/core/umbra_types.h"
#include <vector>
#include <string>
#include <iostream>
#include <fstream>
#include <filesystem>

#include<functional>
#include<tuple>
#include<cstddef>
#include<type_traits>
namespace umbra::utility{
    static std::vector<char> read_file(const std::string& filename) {
        std::ifstream file(filename, std::ios::ate | std::ios::binary);

        if (!file.is_open()) {
            LOG(ERROR) << "Failed to load file!\n";
        }

        size_t fileSize = (size_t)std::filesystem::file_size(filename);
        std::vector<char> buffer(fileSize);

        file.seekg(0);
        file.read(buffer.data(), fileSize);

        file.close();

        return buffer;
    }

    template<std::size_t N, typename... T, std::size_t... I>
    std::tuple<std::tuple_element_t<N+I, std::tuple<T...>>...>
    sub(std::index_sequence<I...>);

    template<std::size_t N, typename... T>
    using subpack = decltype(sub<N, T...>(std::make_index_sequence<sizeof...(T) - N>{}));

}
#endif //UMBRA_VISUALIZATION_UTILITY_H
