//
// Created by Craig Scott on 12/6/20.
//

#include "umbra-visualization/vulkan/vulkan_types.h"

namespace umbra::vulkan::utility{
    bool VK_CHECK_SUCCESS(VkResult result, std::string fail_message){
        if(result != VK_SUCCESS){
            LOG(AixLog::Severity::graphics) << fail_message << " - VkResult : " << result << "\n";
            return false;
        }
        return true;
    }

    bool VK_CHECK_SUCCESS(VkResult result){
        if(result != VK_SUCCESS){
            LOG(AixLog::Severity::graphics) << result << "\n";
            return false;
        }
        return true;
    }
}

namespace umbra::vulkan{

}