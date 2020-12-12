//
// Created by Craig Scott on 12/6/20.
//

#ifndef UMBRA_VISUALIZATION_VULKAN_TYPES_H
#define UMBRA_VISUALIZATION_VULKAN_TYPES_H
#include "umbra-visualization/core/umbra_types.h"
namespace umbra::vulkan::utility {
    bool VK_CHECK_SUCCESS(VkResult result, std::string fail_message);
    bool VK_CHECK_SUCCESS(VkResult result);

}
#endif //UMBRA_VISUALIZATION_VULKAN_TYPES_H
