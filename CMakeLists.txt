cmake_minimum_required(VERSION 3.15)
project(umbra_visualization CXX)

set(CMAKE_CXX_STANDARD 20)
set(UMBRA_INCLUDE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/include/umbra-visualization)
set(UMBRA_SOURCE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/source)

find_package(Vulkan)
message("Using vulkan library: ${Vulkan_LIBRARIES}")
set(EXTERNAL_DIR ${CMAKE_CURRENT_SOURCE_DIR}/external)

set(GLFW_DIR ${EXTERNAL_DIR}/glfw)
set(GLFW_INCLUDE_DIR ${GLFW_DIR}/include)
add_subdirectory(${GLFW_DIR})

set(UMBRA_INCLUDES
        ${UMBRA_INCLUDE_DIR}/core/umbra_types.h
        ${UMBRA_INCLUDE_DIR}/core/utility.h
        ${UMBRA_INCLUDE_DIR}/graphics/device.h
        ${UMBRA_INCLUDE_DIR}/graphics/shader.h
        ${UMBRA_INCLUDE_DIR}/graphics/render_graph.h
        ${UMBRA_INCLUDE_DIR}/geometry/mesh.h
        ${UMBRA_INCLUDE_DIR}/geometry/bspline.h
        ${UMBRA_INCLUDE_DIR}/graphics/camera.h
        ${UMBRA_INCLUDE_DIR}/graphics/window.h
        ${UMBRA_INCLUDE_DIR}/graphics/scene.h
        ${UMBRA_INCLUDE_DIR}/vulkan/vulkan_device.h
        ${UMBRA_INCLUDE_DIR}/vulkan/vulkan_types.h
        ${UMBRA_INCLUDE_DIR}/vulkan/vulkan_queue.h
        ${UMBRA_INCLUDE_DIR}/vulkan/vulkan_pool.h
        ${UMBRA_INCLUDE_DIR}/vulkan/vulkan_render_graph.h
        ${UMBRA_INCLUDE_DIR}/vulkan/vulkan_sync.h
        ${UMBRA_INCLUDE_DIR}/vulkan/vulkan_swapchain.h
        ${UMBRA_INCLUDE_DIR}/vulkan/vulkan_scene.h
        )

set(UMBRA_SOURCES
        ${UMBRA_SOURCE_DIR}/window.cpp
        ${UMBRA_SOURCE_DIR}/camera.cpp
        ${UMBRA_SOURCE_DIR}/vulkan_device.cpp
        ${UMBRA_SOURCE_DIR}/umbra_types.cpp
        ${UMBRA_SOURCE_DIR}/vulkan_types.cpp
        ${UMBRA_SOURCE_DIR}/vulkan_queue.cpp
        ${UMBRA_SOURCE_DIR}/vulkan_pool.cpp
        ${UMBRA_SOURCE_DIR}/vulkan_render_graph.cpp
        ${EXTERNAL_DIR}/VulkanMemoryAllocator/src/vk_mem_alloc.h
        ${UMBRA_SOURCE_DIR}/mesh.cpp
        )

add_definitions(-DRESOURCE_PATH="${CMAKE_SOURCE_DIR}/resources" -DSHADER_PATH="${CMAKE_SOURCE_DIR}/shaders" -DUNICODE -D_UNICODE)

add_library(umbra_visualization STATIC ${UMBRA_SOURCES})
target_include_directories(umbra_visualization PUBLIC include ${UMBRA_INCLUDE_DIR} ${EXTERNAL_DIR} )
target_link_libraries(umbra_visualization PUBLIC Vulkan::Vulkan glfw)
set_target_properties(umbra_visualization PROPERTIES LINKER_LANGUAGE CXX)
target_compile_definitions(umbra_visualization PRIVATE -D_VULKAN_VALIDATION_ENABLE)

add_executable(shadow_mapping "techniques/shadow_mapping.cpp" "include/umbra-visualization/graphics/window.h")
target_link_libraries(shadow_mapping PRIVATE umbra_visualization)
target_include_directories(shadow_mapping PRIVATE ${CMAKE_SOURCE_DIR}/include)

add_executable(lines "techniques/lines.cpp" "include/umbra-visualization/graphics/window.h")
target_link_libraries(lines PRIVATE umbra_visualization)
target_include_directories(lines PRIVATE ${CMAKE_SOURCE_DIR}/include)

add_executable(points "techniques/points.cpp" "include/umbra-visualization/graphics/window.h")
target_link_libraries(points PRIVATE umbra_visualization)
target_include_directories(points PRIVATE ${CMAKE_SOURCE_DIR}/include)

add_executable(bezier_curve "techniques/bezier_curve.cpp" "include/umbra-visualization/graphics/window.h")
target_link_libraries(bezier_curve PRIVATE umbra_visualization)
target_include_directories(bezier_curve PRIVATE ${CMAKE_SOURCE_DIR}/include)

add_executable(uniform_open_bspline "techniques/uniform_open_bspline.cpp" "include/umbra-visualization/graphics/window.h")
target_link_libraries(uniform_open_bspline PRIVATE umbra_visualization)
target_include_directories(uniform_open_bspline PRIVATE ${CMAKE_SOURCE_DIR}/include)

add_executable(bezier_surface "techniques/bezier_surface.cpp" "include/umbra-visualization/graphics/window.h")
target_link_libraries(bezier_surface PRIVATE umbra_visualization)
target_include_directories(bezier_surface PRIVATE ${CMAKE_SOURCE_DIR}/include)