//
// Created by Craig Scott on 11/27/20.
//


#include "umbra-visualization/vulkan/vulkan_device.h"
#include "umbra-visualization/vulkan/vulkan_types.h"
#include <vector>
#include <set>
#include <iostream>
#ifdef __APPLE__
//TO-DO: Fix me
#define VK_USE_PLATFORM_IOS_MVK
#include <vulkan/vulkan_ios.h>
#endif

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

        if(m_render_graph){
            m_render_graph->reset();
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
            m_command_pool = std::make_shared<command_buffer_pool>(&m_device, m_families.graphics);
            result = create_allocator(&m_instance, &m_device, &m_physical_device, &m_allocator);
            m_render_graph = std::make_shared<vulkan_render_graph>(&m_device, &m_allocator, m_command_pool);
            m_fence_pool = std::make_shared<fence_pool>(&m_device);
            m_semaphore_pool = std::make_shared<semaphore_pool>(&m_device);
            m_frame_pool = std::make_shared<vulkan_ring_frame_pool<buffer_type::TRIPLE_BUFFER>>(m_fence_pool,m_semaphore_pool);
            const int width = 800;
            const int height = 600;
            //Create rendergraph
            auto attachment = vulkan_framebuffer_attachment::create(attachment_type::COLOR,
                    buffer_type::SINGLE_BUFFER,
                    width,
                    height,
                    1,
                    VK_SAMPLE_COUNT_1_BIT,
                    VK_FORMAT_R8G8B8A8_UNORM,
                    VK_IMAGE_TILING_OPTIMAL,
                    VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT,
                    VMA_MEMORY_USAGE_GPU_ONLY,
                    VK_IMAGE_ASPECT_COLOR_BIT,
                    &m_device,
                    &m_allocator,
                    m_render_graph);
            std::vector<vulkan_framebuffer_attachment> attachments;
            attachments.push_back(attachment);
            auto pass = vulkan_render_pass::create(attachments, buffer_type::SINGLE_BUFFER, &m_device, m_render_graph);

            auto commands = m_render_graph->generate_render_graph_commands();
            auto frame = m_frame_pool->acquire_next_frame();
            m_graphics_queue->enqueue(commands);
            m_graphics_queue->execute(frame);


        }
        m_initialized = true;
        return UMBRA_RESULT::UMBRA_SUCCESS;
    }

    UMBRA_RESULT vulkan_device::deinit() {

    }

    UMBRA_RESULT vulkan_device::create_instance(VkInstance *instance, VkDebugUtilsMessengerEXT* messenger) {
        VkApplicationInfo application_info;
        application_info.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
        application_info.applicationVersion = VK_MAKE_VERSION(0, 0, 1);
        application_info.pEngineName = "Umbra Visualization";
        application_info.engineVersion = VK_MAKE_VERSION(0, 0, 1);
        application_info.apiVersion = VK_API_VERSION_1_2;
        application_info.pApplicationName = "Visualization Module";
        application_info.pNext = nullptr;

        std::vector<const char *> instanceExtensions = {VK_KHR_SURFACE_EXTENSION_NAME};

        // Enable surface extensions depending on os
#if defined(_WIN32)
        instanceExtensions.push_back(VK_KHR_WIN32_SURFACE_EXTENSION_NAME);
#elif defined(VK_USE_PLATFORM_ANDROID_KHR)
        instanceExtensions.push_back(VK_KHR_ANDROID_SURFACE_EXTENSION_NAME);
#elif defined(_DIRECT2DISPLAY)
        instanceExtensions.push_back(VK_KHR_DISPLAY_EXTENSION_NAME);
#elif defined(VK_USE_PLATFORM_DIRECTFB_EXT)
        instanceExtensions.push_back(VK_EXT_DIRECTFB_SURFACE_EXTENSION_NAME);
#elif defined(VK_USE_PLATFORM_WAYLAND_KHR)
        instanceExtensions.push_back(VK_KHR_WAYLAND_SURFACE_EXTENSION_NAME);
#elif defined(VK_USE_PLATFORM_XCB_KHR)
        instanceExtensions.push_back(VK_KHR_XCB_SURFACE_EXTENSION_NAME);
#elif defined(VK_USE_PLATFORM_IOS_MVK)
        instanceExtensions.push_back(VK_MVK_IOS_SURFACE_EXTENSION_NAME);
#elif defined(VK_USE_PLATFORM_MACOS_MVK)
        instanceExtensions.push_back(VK_MVK_MACOS_SURFACE_EXTENSION_NAME);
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
        // The VK_LAYER_KHRONOS_validation contains all current validation functionality.
        // Note that on Android this layer requires at least NDK r20
#ifdef _VULKAN_VALIDATION_ENABLE
        const char* validationLayerName = "VK_LAYER_KHRONOS_validation";
        const char* debugExt = VK_EXT_DEBUG_UTILS_EXTENSION_NAME;
        // Check if this layer is available at instance level
        uint32_t instanceLayerCount;
        vkEnumerateInstanceLayerProperties(&instanceLayerCount, nullptr);
        std::vector<VkLayerProperties> instanceLayerProperties(instanceLayerCount);
        vkEnumerateInstanceLayerProperties(&instanceLayerCount, instanceLayerProperties.data());
        bool validationLayerPresent = false;
        for (VkLayerProperties layer : instanceLayerProperties) {
            if (strcmp(layer.layerName, validationLayerName) == 0) {
                validationLayerPresent = true;
                break;
            }
        }
        if (validationLayerPresent) {
            create_info.ppEnabledLayerNames = &validationLayerName;
            create_info.enabledLayerCount = 1;
            create_info.ppEnabledExtensionNames = &debugExt;
            create_info.enabledExtensionCount = 1;
            LOG(INFO) << "Using KHRONOS validation layer \n";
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
            "VK_KHR_portability_subset"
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

        VkPhysicalDeviceProperties device_properties;
        vkGetPhysicalDeviceProperties(*physical_device, &device_properties);

        uint32_t queue_family_count{0};
        VkQueueFlags graphics_flag{VK_QUEUE_GRAPHICS_BIT};
        VkQueueFlags compute_flag{VK_QUEUE_COMPUTE_BIT};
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
                if (queue_family.queueFlags & graphics_flag != 0) {
                    indices->graphics = index;
                    indices->present = index;
                } else if (queue_family.queueFlags & compute_flag != 0) {
                    indices->compute = index;
                }
            }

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
                        enabled_extensions.data()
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
        info.vulkanApiVersion = VK_API_VERSION_1_2;
        info.physicalDevice = *physical_device;
        info.device = *device;
        info.instance = *instance;

        if(!VK_CHECK_SUCCESS(vmaCreateAllocator(&info, allocator), "Unable to create Vulkan Memory Allocator"))
            return UMBRA_RESULT::UMBRA_FAIL;

        return UMBRA_RESULT::UMBRA_SUCCESS;
    }

}