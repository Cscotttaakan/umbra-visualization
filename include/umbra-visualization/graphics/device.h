//
// Created by Craig Scott on 11/26/20.
//

#ifndef UMBRA_VISUALIZATION_DEVICE_H
#define UMBRA_VISUALIZATION_DEVICE_H

#include "core/umbra_types.h"

/*
 * Graphics API specific device settings
 * Debug settings
 * Enable/disable features (multithreading, compatibility, system information)
 * Graphics settings
 */

namespace umbra::graphics{

    class device{
    public:
        virtual ~device() {};
        virtual core::UMBRA_RESULT init() = 0;
        virtual core::UMBRA_RESULT deinit() = 0;
    };
}

#endif //UMBRA_VISUALIZATION_DEVICE_H
