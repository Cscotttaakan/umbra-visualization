//
// Created by Craig Scott on 11/28/20.
//
#include <iostream>
#include <umbra-visualization/vulkan/vulkan_device.h>
using namespace umbra::core;
using namespace umbra::vulkan;
using namespace umbra::graphics;
int main(){

    logger::init();
    vulkan_device device;
    device.init();
    return 0;
}