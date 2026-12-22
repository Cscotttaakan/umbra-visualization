//
// Created by Craig Scott on 11/27/20.
//


#include <algorithm>
#include "umbra-visualization/vulkan/vulkan_device.h"
#include "umbra-visualization/vulkan/vulkan_types.h"
#include <vector>
#include <set>
#include <iostream>
#include <thread>


namespace umbra::vulkan {
    using namespace core;
    using namespace utility;
    namespace helpers {
        struct queue_info {
            uint32_t family_index;
            std::vector<float> priorities;
        };
    }

    static VKAPI_ATTR VkBool32 VKAPI_CALL debugCallback(VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity, VkDebugUtilsMessageTypeFlagsEXT messageType, const VkDebugUtilsMessengerCallbackDataEXT* pCallbackData, void* pUserData) {
        LOG(GRAPHICS) << pCallbackData->pMessage << "\n";
        return VK_FALSE;
    }

    VkResult CreateDebugUtilsMessengerEXT(VkInstance instance, const VkDebugUtilsMessengerCreateInfoEXT* pCreateInfo, const VkAllocationCallbacks* pAllocator, VkDebugUtilsMessengerEXT* pDebugMessenger) {
        auto func = (PFN_vkCreateDebugUtilsMessengerEXT) vkGetInstanceProcAddr(instance, "vkCreateDebugUtilsMessengerEXT");
        if (func != nullptr) {
            return func(instance, pCreateInfo, pAllocator, pDebugMessenger);
        } else {
            return VK_ERROR_EXTENSION_NOT_PRESENT;
        }
    }

    void DestroyDebugUtilsMessengerEXT(VkInstance instance, VkDebugUtilsMessengerEXT debugMessenger, const VkAllocationCallbacks* pAllocator) {
        auto func = (PFN_vkDestroyDebugUtilsMessengerEXT) vkGetInstanceProcAddr(instance, "vkDestroyDebugUtilsMessengerEXT");
        if (func != nullptr) {
            func(instance, debugMessenger, pAllocator);
        }
    }

    void populateDebugMessengerCreateInfo(VkDebugUtilsMessengerCreateInfoEXT& createInfo) {
        createInfo = {};
        createInfo.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
        createInfo.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
        createInfo.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
        createInfo.pfnUserCallback = debugCallback;
    }


    vulkan_device::~vulkan_device() {
        vkDeviceWaitIdle(m_device);

        if(m_fence_pool){
            m_fence_pool->destroy();
        }
        if(m_command_pool){
            m_command_pool->destroy();
        }
        if(m_allocator){
            vmaDestroyAllocator(m_allocator);
        }
        if(m_device){
            vkDestroyDevice(m_device, nullptr);
        }
        if(m_vulkan_debug_messenger){
            DestroyDebugUtilsMessengerEXT(m_instance, m_vulkan_debug_messenger, nullptr);
        }
        if(m_instance){
            vkDestroyInstance(m_instance, nullptr);
        }
    }

    UMBRA_RESULT vulkan_device::init() {
        if (m_initialized) {
            LOG(INFO) << "This Vulkan Device has already been intialized!\n";
            return UMBRA_RESULT::UMBRA_FAIL;
        }
        {
            UMBRA_RESULT result = create_instance(&m_instance,&m_vulkan_debug_messenger);
            if (result != UMBRA_RESULT::UMBRA_SUCCESS) {
                LOG(ERROR) << "Failed to create Vulkan Instance!\n";
                return UMBRA_RESULT::UMBRA_FAIL;
            }

            result = create_device(&m_instance, &m_device, &m_physical_device, &m_families);

            if (result != UMBRA_RESULT::UMBRA_SUCCESS) {
                LOG(ERROR) << "Failed to create Vulkan Device!\n";
                return UMBRA_RESULT::UMBRA_FAIL;
            }

            m_graphics_queue = std::make_shared<command_queue>(&m_device,m_families.graphics);
            m_command_pool = std::make_shared<command_buffer_pool<SINGLE_BUFFER>>(&m_device, m_families.graphics);
            m_transfer_queue = std::make_shared<command_queue>(&m_device, m_families.transfer);
            m_transfer_command_pool = std::make_shared<command_buffer_pool<TRIPLE_BUFFER>>(&m_device, m_families.transfer);

            result = create_allocator(&m_instance, &m_device, &m_physical_device, &m_allocator);
            m_fence_pool = std::make_shared<VkFencePool>(&m_device);
            m_semaphore_pool = std::make_shared<VkSemaphorePool>(&m_device);
            m_image_view_pool = std::make_shared<VkImageViewPool>(&m_device);
        }
        m_initialized = true;
        return UMBRA_RESULT::UMBRA_SUCCESS;
    }

    UMBRA_RESULT vulkan_device::deinit() {
        return UMBRA_RESULT::UMBRA_FAIL;
    }

    UMBRA_RESULT vulkan_device::create_instance(VkInstance *instance, VkDebugUtilsMessengerEXT* messenger) {
        VkApplicationInfo application_info;
        application_info.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
        application_info.applicationVersion = VK_MAKE_VERSION(0, 0, 1);
        application_info.pEngineName = "Umbra Visualization";
        application_info.engineVersion = VK_MAKE_VERSION(0, 0, 1);
        application_info.apiVersion = VK_API_VERSION_1_1;
        application_info.pApplicationName = "Visualization Module";
        application_info.pNext = nullptr;

        // GLFW must already be initialised; it knows the surface extensions for this OS
        uint32_t glfw_extension_count{0};
        const char** glfw_extensions = glfwGetRequiredInstanceExtensions(&glfw_extension_count);
        std::vector<const char *> instanceExtensions(glfw_extensions, glfw_extensions + glfw_extension_count);
#ifdef __APPLE__
        instanceExtensions.push_back(VK_KHR_PORTABILITY_ENUMERATION_EXTENSION_NAME);
#endif

        uint32_t extensions_count{0};
        VkResult result = vkEnumerateInstanceExtensionProperties(nullptr, &extensions_count, nullptr);
        if ( extensions_count == 0 || !VK_CHECK_SUCCESS(result, "Unable to acquire instance extensions.\n")) {
            return UMBRA_RESULT::UMBRA_FAIL;
        }

        std::vector<VkExtensionProperties> available_extensions;
        available_extensions.resize(extensions_count);

        result = vkEnumerateInstanceExtensionProperties(nullptr, &extensions_count, available_extensions.data());
        if (extensions_count == 0 || !VK_CHECK_SUCCESS(result, "Unable to enumerate instance extensions.\n")) {
            return UMBRA_RESULT::UMBRA_FAIL;
        }

        std::vector<const char *> supported_extensions;
        for (auto &extension : available_extensions) {
            supported_extensions.push_back(extension.extensionName);
        }

        std::vector<const char *> enabled_extensions;

        for (auto desired_extension : instanceExtensions) {
            bool desired_found{false};
            for (auto supported_extension : supported_extensions) {
                if (strcmp(desired_extension, supported_extension) == 0) {
                    LOG(INFO) << "Desired extension found: " << desired_extension << ".\n";
                    enabled_extensions.push_back(desired_extension);
                    desired_found = true;
                    break;
                }
            }
            if (!desired_found)
                LOG(WARNING) << "Desired extension NOT found: " << desired_extension << ".\n";
        }

        VkInstanceCreateInfo create_info;
        create_info.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
        create_info.pNext = nullptr;
        create_info.pApplicationInfo = &application_info;
        create_info.enabledExtensionCount = enabled_extensions.size();
        create_info.ppEnabledExtensionNames = enabled_extensions.data();
        create_info.enabledLayerCount = 0;
        create_info.ppEnabledLayerNames = nullptr;
        create_info.flags = 0;
#ifdef __APPLE__
        create_info.flags |= VK_INSTANCE_CREATE_ENUMERATE_PORTABILITY_BIT_KHR;
#endif
        // The VK_LAYER_KHRONOS_validation contains all current validation functionality.
        // Note that on Android this layer requires at least NDK r20
#ifdef _VULKAN_VALIDATION_ENABLE
        std::vector<const char*> validationLayerNames = {"VK_LAYER_KHRONOS_validation"/*, "VK_LAYER_LUNARG_api_dump"*/};
        const char* debugExt = VK_EXT_DEBUG_UTILS_EXTENSION_NAME;
        // Check if this layer is available at instance level
        uint32_t instanceLayerCount;
        vkEnumerateInstanceLayerProperties(&instanceLayerCount, nullptr);
        std::vector<VkLayerProperties> instanceLayerProperties(instanceLayerCount);
        vkEnumerateInstanceLayerProperties(&instanceLayerCount, instanceLayerProperties.data());
        bool validationLayerPresent = false;
        for(const char * validationLayerName : validationLayerNames){
        for (VkLayerProperties layer : instanceLayerProperties) {
            if (strcmp(layer.layerName, validationLayerName) == 0) {
                validationLayerPresent = true;

                LOG(INFO) << "Using validation layer : ";
                LOG(INFO) << validationLayerName;
                LOG(INFO) << "\n";
                break;
            }
        }
        }
        if (validationLayerPresent) {
            enabled_extensions.push_back(debugExt);
            create_info.ppEnabledLayerNames = validationLayerNames.data();
            create_info.enabledLayerCount = validationLayerNames.size();
            create_info.ppEnabledExtensionNames = enabled_extensions.data();
            create_info.enabledExtensionCount = enabled_extensions.size();
        } else {
            LOG(WARNING) << "Validation layer VK_LAYER_KHRONOS_validation not present, validation is disabled \n";
            return UMBRA_RESULT::UMBRA_FAIL;
        }
        VkDebugUtilsMessengerCreateInfoEXT debug_create_info;
        populateDebugMessengerCreateInfo(debug_create_info);
        create_info.pNext = (VkDebugUtilsMessengerCreateInfoEXT*) &debug_create_info;
#endif

            result = vkCreateInstance(&create_info, nullptr, instance);
            if (!VK_CHECK_SUCCESS(result, "Unable to create Vulkan instance!\n")) {
                return UMBRA_RESULT::UMBRA_FAIL;
            }
            LOG(INFO) << "Instance creation successful.\n";
#ifdef _VULKAN_VALIDATION_ENABLE

        VkDebugUtilsMessengerCreateInfoEXT createInfo;
        populateDebugMessengerCreateInfo(createInfo);
        if(!VK_CHECK_SUCCESS(CreateDebugUtilsMessengerEXT(*instance, &createInfo, nullptr, messenger)))
            return UMBRA_RESULT::UMBRA_FAIL;
#endif
        return UMBRA_RESULT::UMBRA_SUCCESS;

    }

    UMBRA_RESULT vulkan_device::create_device(VkInstance *instance, VkDevice *logical_device, VkPhysicalDevice *physical_device,
                                 VkQueueFamilyIndices *indices) {
        std::optional<std::vector<VkPhysicalDevice>> query_gpu = query_gpus(instance);
        if (query_gpu == std::nullopt) {
            LOG(ERROR) << "Unable to find a suitable GPU.\n";
            return UMBRA_RESULT::UMBRA_FAIL;
        }

        auto devices = *query_gpu;
        for (auto &device : devices) {
            auto props = VkPhysicalDeviceProperties{};
            vkGetPhysicalDeviceProperties(device, &props);

            // Chooses first discrete GPU
            if (props.deviceType == VkPhysicalDeviceType::VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU) {
                *physical_device = device;
                break;
            } else if (props.deviceType == VkPhysicalDeviceType::VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU) {
                *physical_device = device;
            }

            // Determine the available device local memory.
            auto memoryProps = VkPhysicalDeviceMemoryProperties{};
            vkGetPhysicalDeviceMemoryProperties(device, &memoryProps);

            auto heapsPointer = memoryProps.memoryHeaps;
            auto heaps = std::vector<VkMemoryHeap>(heapsPointer, heapsPointer + memoryProps.memoryHeapCount);

            for (const auto &heap : heaps) {
                if (heap.flags & VkMemoryHeapFlagBits::VK_MEMORY_HEAP_DEVICE_LOCAL_BIT) {
                }

            }
        }

        uint32_t extensions_count{0};

        auto result = vkEnumerateDeviceExtensionProperties(*physical_device, nullptr, &extensions_count, nullptr);
        if (extensions_count == 0 || !VK_CHECK_SUCCESS(result, "Unable to enumerate device extensions.\n") )
            return UMBRA_RESULT::UMBRA_FAIL;

        std::vector<VkExtensionProperties> available_extensions;
        available_extensions.resize(extensions_count);

        result = vkEnumerateDeviceExtensionProperties(*physical_device, nullptr, &extensions_count,
                                                      available_extensions.data());

        if (!VK_CHECK_SUCCESS(result))
            return UMBRA_RESULT::UMBRA_FAIL;

        std::vector<const char*> desired_extensions{
            VK_KHR_SWAPCHAIN_EXTENSION_NAME,
            "VK_KHR_portability_subset" // only enabled when offered (MoltenVK); required by the spec there
        };
        
        std::vector<const char*> enabled_extensions;
        for(auto vk_extension : available_extensions){
            for(auto extension : desired_extensions){
                if(strcmp(extension, vk_extension.extensionName) == 0)
                    enabled_extensions.push_back(extension);
            }
        }


        VkPhysicalDeviceFeatures device_features;
        vkGetPhysicalDeviceFeatures(*physical_device, &device_features);
        device_features.samplerAnisotropy = VK_TRUE;
        VkPhysicalDeviceProperties device_properties;
        vkGetPhysicalDeviceProperties(*physical_device, &device_properties);

        uint32_t queue_family_count{0};
        VkQueueFlags graphics_flag{VK_QUEUE_GRAPHICS_BIT};
        VkQueueFlags compute_flag{VK_QUEUE_COMPUTE_BIT};
        VkQueueFlags transfer_flag{ VK_QUEUE_TRANSFER_BIT };
        vkGetPhysicalDeviceQueueFamilyProperties(*physical_device, &queue_family_count, nullptr);

        if (queue_family_count == 0) {
            LOG(WARNING) << "Unable to get physical device family properties\n";
            return UMBRA_RESULT::UMBRA_FAIL;
        }

        std::vector<VkQueueFamilyProperties> queue_families;
        queue_families.resize(queue_family_count);
        vkGetPhysicalDeviceQueueFamilyProperties(*physical_device, &queue_family_count, queue_families.data());

        if (queue_family_count == 0) {
            LOG(WARNING) << "Unable to get physical device family properties\n";
            return UMBRA_RESULT::UMBRA_FAIL;
        }

        for (uint32_t index = 0; index < queue_families.size(); ++index) {
            const auto queue_family = queue_families[index];
            if (queue_family.queueCount > 0 && queue_family.queueFlags) {
                if (queue_family.queueFlags & graphics_flag) {
                    indices->graphics = index;
                    //indices->present = index;
                }/*
                else if (queue_family.queueFlags & compute_flag) {
                    indices->compute = index;
                }*/
                else if (queue_family.queueFlags & transfer_flag){
                    indices->transfer = index;
                }
            }
        }
        // Graphics queues implicitly support transfer; MoltenVK exposes only one family.
        if (indices->transfer < 0)
            indices->transfer = indices->graphics;

            std::vector<helpers::queue_info> queue_infos;
            if (indices->graphics < 0 ) {
                LOG(WARNING) << "Graphics queue unsupported.\n";
                return UMBRA_RESULT::UMBRA_FAIL;
            }else{
                queue_infos.push_back(
                        helpers::queue_info{(uint32_t) indices->graphics, std::vector<float>(1, 1.0f)});
            }

            if(indices->compute < 0){
                LOG(WARNING) << "Compute queue unsupported.\n";
            }else{
                queue_infos.push_back(
                        helpers::queue_info{(uint32_t) indices->compute, std::vector<float>(1, 1.0f)});
            }

            if (indices->transfer < 0) {
                LOG(WARNING) << "Transfer queue unsupported.\n";
            }
            else if (indices->transfer != indices->graphics) {
                queue_infos.push_back(
                    helpers::queue_info{ (uint32_t)indices->transfer, std::vector<float>(1, 1.0f) });
            }

            std::vector<VkDeviceQueueCreateInfo> queue_create_infos;
            for (auto &info : queue_infos) {
                queue_create_infos.push_back(
                        VkDeviceQueueCreateInfo{
                                VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
                                nullptr,
                                0,
                                info.family_index,
                                (uint32_t) info.priorities.size(),
                                info.priorities.data()
                        }
                );
            }
            {
                VkDeviceCreateInfo create_info{
                        VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
                        nullptr,
                        0,
                        (uint32_t) queue_create_infos.size(),
                        queue_create_infos.data(),
                        0,
                        nullptr,
                        (uint32_t)enabled_extensions.size(),
                        enabled_extensions.data(),
                        &device_features
                };

                auto result = vkCreateDevice(*physical_device, &create_info, nullptr, logical_device);
                if (result != VK_SUCCESS) {
                    LOG(ERROR) << "Unable to create logical device.\n";
                    return UMBRA_RESULT::UMBRA_FAIL;
                }
            }

            LOG(INFO) << "Successfully created Vulkan Device.\n";
            return UMBRA_RESULT::UMBRA_SUCCESS;
    }

    std::optional<std::vector<VkPhysicalDevice>> vulkan_device::query_gpus(VkInstance *instance) {
        uint32_t devices_count{0};
        auto result = vkEnumeratePhysicalDevices(*instance, &devices_count, nullptr);
        if (devices_count < 1 || !VK_CHECK_SUCCESS(result))
            return std::nullopt;

        std::vector<VkPhysicalDevice> available_devices;
        available_devices.resize(devices_count);

        result = vkEnumeratePhysicalDevices(*instance, &devices_count, available_devices.data());

        if (!VK_CHECK_SUCCESS(result))
            return std::nullopt;
        return available_devices;
    }


    core::UMBRA_RESULT vulkan_device::create_allocator(VkInstance* instance, VkDevice* device, VkPhysicalDevice* physical_device, VmaAllocator* allocator){
        VmaAllocatorCreateInfo info = {};
        info.vulkanApiVersion = VK_API_VERSION_1_1;
        info.physicalDevice = *physical_device;
        info.device = *device;
        info.instance = *instance;

        if(!VK_CHECK_SUCCESS(vmaCreateAllocator(&info, allocator), "Unable to create Vulkan Memory Allocator"))
            return UMBRA_RESULT::UMBRA_FAIL;

        return UMBRA_RESULT::UMBRA_SUCCESS;
    }

    void vulkan_device::insert_image_memory_barrier(VkCommandBuffer cmdbuffer, VkImage image, VkAccessFlags srcAccessMask, VkAccessFlags dstAccessMask, VkImageLayout oldImageLayout, VkImageLayout newImageLayout, VkPipelineStageFlags srcStageMask, VkPipelineStageFlags dstStageMask, VkImageSubresourceRange subresourceRange, uint32_t src_queue_family, uint32_t dst_queue_family) {

        VkImageMemoryBarrier imageMemoryBarrier{};
        imageMemoryBarrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
        imageMemoryBarrier.srcAccessMask = srcAccessMask;
        imageMemoryBarrier.dstAccessMask = dstAccessMask;
        imageMemoryBarrier.oldLayout = oldImageLayout;
        imageMemoryBarrier.newLayout = newImageLayout;
        imageMemoryBarrier.image = image;
        imageMemoryBarrier.subresourceRange = subresourceRange;
        imageMemoryBarrier.srcQueueFamilyIndex = src_queue_family;
        imageMemoryBarrier.dstQueueFamilyIndex = dst_queue_family;


        vkCmdPipelineBarrier(
                cmdbuffer,
                srcStageMask,
                dstStageMask,
                0,
                0, nullptr,
                0, nullptr,
                1, &imageMemoryBarrier);
    }

    void vulkan_device::create_buffer(VmaAllocator allocator, VkBuffer& buffer,
        VmaAllocation& allocation,
        size_t buffer_size,
        VkBufferUsageFlagBits usage_flags = static_cast<VkBufferUsageFlagBits>(0),
        VkMemoryPropertyFlagBits required_memory_flags = static_cast<VkMemoryPropertyFlagBits>(0),
        VkMemoryPropertyFlagBits preferred_memory_flags = static_cast<VkMemoryPropertyFlagBits>(0),
        VmaAllocationCreateFlagBits allocation_flags = static_cast<VmaAllocationCreateFlagBits>(0),
        VkSharingMode sharing_mode = VK_SHARING_MODE_EXCLUSIVE,
        std::vector<uint32_t>* queue_indices = nullptr) {

        VkBufferCreateInfo buffer_info{};
        buffer_info.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
        buffer_info.pNext = nullptr;
        buffer_info.flags = 0;
        buffer_info.size = buffer_size;
        buffer_info.usage = usage_flags;
        buffer_info.sharingMode = sharing_mode;
        if (queue_indices && queue_indices->size() > 1) {
            buffer_info.pQueueFamilyIndices = queue_indices->data();
            buffer_info.queueFamilyIndexCount = queue_indices->size();
        } else {
            buffer_info.sharingMode = VK_SHARING_MODE_EXCLUSIVE; // concurrent needs two or more families
        }

        VmaAllocationCreateInfo allocation_info{};
        allocation_info.requiredFlags = required_memory_flags;
        allocation_info.preferredFlags = preferred_memory_flags;
        allocation_info.flags = allocation_flags;

        auto result = vmaCreateBuffer(allocator, &buffer_info, &allocation_info, &buffer, &allocation, nullptr);

    }

    void vulkan_device::create_image(uint32_t width, uint32_t height, VkFormat format, VkImageTiling tiling, VkImageUsageFlags usage, VkMemoryPropertyFlags properties, VkImage& image, VmaAllocation& allocation, VmaAllocator allocator, VkSharingMode sharing_mode,
        std::vector<uint32_t>* queue_indices) {
        VkImageCreateInfo imageInfo{};
        imageInfo.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
        imageInfo.imageType = VK_IMAGE_TYPE_2D;
        imageInfo.extent.width = width;
        imageInfo.extent.height = height;
        imageInfo.extent.depth = 1;
        imageInfo.mipLevels = 1;
        imageInfo.arrayLayers = 1;
        imageInfo.format = format;
        imageInfo.tiling = tiling;
        imageInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        imageInfo.usage = usage;
        imageInfo.samples = VK_SAMPLE_COUNT_1_BIT;
        imageInfo.sharingMode = sharing_mode;
        if (queue_indices && queue_indices->size() > 1) {
            imageInfo.pQueueFamilyIndices = queue_indices->data();
            imageInfo.queueFamilyIndexCount = queue_indices->size();
        } else {
            imageInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE; // concurrent needs two or more families
        }

        VmaAllocationCreateInfo alloc_info{};
        alloc_info.usage = VMA_MEMORY_USAGE_GPU_ONLY;

        vmaCreateImage(allocator, &imageInfo, &alloc_info, &image, &allocation, nullptr);
    }



    VkInstance vulkan_device::instance() { return m_instance; }
    VkDevice vulkan_device::device() { return m_device; }
    VkPhysicalDevice vulkan_device::physical_device() { return m_physical_device; }
    VmaAllocator vulkan_device::allocator() { return m_allocator; }
    VkQueueFamilyIndices& vulkan_device::family() { return m_families; }
    std::shared_ptr<VkFencePool> vulkan_device::f_pool() { return m_fence_pool; }
    std::shared_ptr<VkSemaphorePool> vulkan_device::s_pool() { return m_semaphore_pool; }
    std::shared_ptr<command_queue> vulkan_device::graphics_queue() { return m_graphics_queue; }
    std::shared_ptr<command_buffer_pool<SINGLE_BUFFER>> vulkan_device::command_pool() { return m_command_pool; }
    std::shared_ptr<command_queue> vulkan_device::transfer_queue() { return m_transfer_queue; }
    std::vector<uint32_t> vulkan_device::buffer_queue_indices() {
        std::vector<uint32_t> indices;
        if (m_families.compute > -1) {
            indices.push_back(m_families.compute);
        }
        if (m_families.graphics > -1) {
            indices.push_back(m_families.graphics);
        }
        if (m_families.transfer > -1) {
            indices.push_back(m_families.transfer);
        }
        if (m_families.present > -1) {
            indices.push_back(m_families.present);
        }
        std::sort(indices.begin(), indices.end());
        indices.erase(std::unique(indices.begin(), indices.end()), indices.end());
        return indices;
    }

}