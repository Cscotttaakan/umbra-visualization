cmake_minimum_required(VERSION 3.15)
project(umbra_visualization CXX)

set(CMAKE_CXX_STANDARD 17)
set(UMBRA_INCLUDE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/include/umbra-visualization)
set(UMBRA_SOURCE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/source)

find_package(Vulkan)

set(EXTERNAL_DIR ${CMAKE_CURRENT_SOURCE_DIR}/external)

set(UMBRA_INCLUDES
        ${UMBRA_INCLUDE_DIR}/core/umbra_types.h
        ${UMBRA_INCLUDE_DIR}/graphics/device.h
        ${UMBRA_INCLUDE_DIR}/graphics/shader.h
        ${UMBRA_INCLUDE_DIR}/graphics/render_graph.h
        ${UMBRA_INCLUDE_DIR}/vulkan/vulkan_device.h
        ${UMBRA_INCLUDE_DIR}/vulkan/vulkan_types.h
        ${UMBRA_INCLUDE_DIR}/vulkan/vulkan_queue.h
        ${UMBRA_INCLUDE_DIR}/vulkan/vulkan_pool.h
        ${UMBRA_INCLUDE_DIR}/vulkan/vulkan_render_graph.h
        )

set(UMBRA_SOURCES
        ${UMBRA_SOURCE_DIR}/vulkan_device.cpp
        ${UMBRA_SOURCE_DIR}/umbra_types.cpp
        ${UMBRA_SOURCE_DIR}/vulkan_types.cpp
        ${UMBRA_SOURCE_DIR}/vulkan_queue.cpp
        ${UMBRA_SOURCE_DIR}/vulkan_pool.cpp
        ${UMBRA_SOURCE_DIR}/vulkan_render_graph.cpp
        )
add_library(umbra_visualization STATIC ${UMBRA_INCLUDES} ${UMBRA_SOURCES})
target_include_directories(umbra_visualization PUBLIC include ${UMBRA_INCLUDE_DIR} ${EXTERNAL_DIR})
target_link_libraries(umbra_visualization PUBLIC Vulkan::Vulkan)
set_target_properties(umbra_visualization PROPERTIES LINKER_LANGUAGE CXX)

add_executable(test main.cpp)
target_link_libraries(test PRIVATE umbra_visualization)
target_include_directories(test PRIVATE ${CMAKE_SOURCE_DIR}/include)
