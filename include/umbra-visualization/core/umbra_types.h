//
// Created by Craig Scott on 11/27/20.
//

#ifndef UMBRA_VISUALIZATION_UMBRA_TYPES_H
#define UMBRA_VISUALIZATION_UMBRA_TYPES_H

#include <aixlog/include/aixlog.hpp>
#include <vulkan/vulkan.h>
namespace umbra::core{
    enum class UMBRA_RESULT{
        UMBRA_SUCCESS,
        UMBRA_FAIL
    };

    class logger{
    public:
        static void init(){
            if(!m_initialized) {
                AixLog::Log::init({std::make_shared<AixLog::SinkCallback>(AixLog::Severity::trace,
                                                         [](const AixLog::Metadata &metadata,
                                                            const std::string &message) {
                                                            switch(metadata.severity){
                                                                case AixLog::Severity::warning:
                                                                    std::cout << COLOR(YELLOW);
                                                                    std::cout << "Callback:\n\tmsg:   " << message
                                                                              << "\n\tsever: "
                                                                              << AixLog::to_string(metadata.severity) << " ("
                                                                              << (int) metadata.severity << ") \n";
                                                                    if (metadata.timestamp)
                                                                        std::cout << "\ttime:  "
                                                                                  << metadata.timestamp.to_string() << "\n";
                                                                    if (metadata.function)
                                                                        std::cout << "\tfunc:  " << metadata.function.name
                                                                                  << "\n\tline:  " << metadata.function.line
                                                                                  << "\n\tfile:  " << metadata.function.file
                                                                                  << "\n";
                                                                    break;
                                                                case AixLog::Severity::error:
                                                                    std::cout << COLOR(RED);

                                                                    std::cout << "Callback:\n\tmsg:   " << message
                                                                              << "\n\tsever: "
                                                                              << AixLog::to_string(metadata.severity) << " ("
                                                                              << (int) metadata.severity << ") \n";
                                                                    if (metadata.timestamp)
                                                                        std::cout << "\ttime:  "
                                                                                  << metadata.timestamp.to_string() << "\n";
                                                                    if (metadata.function)
                                                                        std::cout << "\tfunc:  " << metadata.function.name
                                                                                  << "\n\tline:  " << metadata.function.line
                                                                                  << "\n\tfile:  " << metadata.function.file
                                                                                  << "\n";
                                                                    break;
                                                                case AixLog::Severity::graphics:
                                                                    std::cout << COLOR(BLUE);
                                                                    std::cout << "Callback:\n\tmsg:   " << message
                                                                              << "\n\tsever: "
                                                                              << AixLog::to_string(metadata.severity) << " ("
                                                                              << (int) metadata.severity << ") \n";
                                                                    if (metadata.timestamp)
                                                                        std::cout << "\ttime:  "
                                                                                  << metadata.timestamp.to_string() << "\n";
                                                                    if (metadata.function)
                                                                        std::cout << "\tfunc:  " << metadata.function.name
                                                                                  << "\n\tline:  " << metadata.function.line
                                                                                  << "\n\tfile:  " << metadata.function.file
                                                                                  << "\n";
                                                                    break;
                                                                case AixLog::Severity::info:
                                                                    std::cout << COLOR(NONE);
                                                                    std::cout << "Callback:\n\tmsg:   " << message << "\n";
                                                                    break;
                                                                default:
                                                                    std::cout << COLOR(NONE);
                                                                    break;
                                                            }
                                                         })
                                                        });
                m_initialized = true;
            }
            else
            LOG(INFO) << "Logger is already initialized!\n";
        }

        static bool m_initialized;
    };

    struct UmbraRange{
        uint32_t start_idx{0};
        uint32_t end_idx{0};
    };
}

#endif //UMBRA_VISUALIZATION_UMBRA_TYPES_H
