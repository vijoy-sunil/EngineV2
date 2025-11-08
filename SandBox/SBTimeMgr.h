#pragma once
#include "../Backend/Common.h"
#include "../Backend/Log/LGImpl.h"

namespace SandBox {
    class SBTimeMgr {
        private:
            struct ProfileInfo {
                std::chrono::high_resolution_clock::time_point beginTimePoint;
                std::chrono::high_resolution_clock::time_point endTimePoint;
                float deltaTime;
                float elapsedTime;
            };

            struct TimeMgrInfo {
                struct Meta {
                    std::unordered_map <const char*, ProfileInfo> profileIdToProfileInfoMap;
                } meta;

                struct Resource {
                    Log::LGImpl* logObj;
                } resource;
            } m_timeMgrInfo;

        public:
            SBTimeMgr (void) {
                m_timeMgrInfo = {};

                auto& logObj = m_timeMgrInfo.resource.logObj;
                logObj       = new Log::LGImpl();
                logObj->initLogInfo     ("Build/Log/SandBox",     __FILE__);
                logObj->updateLogConfig (Log::LEVEL_TYPE_INFO,    Log::SINK_TYPE_FILE);
                logObj->updateLogConfig (Log::LEVEL_TYPE_WARNING, Log::SINK_TYPE_CONSOLE | Log::SINK_TYPE_FILE);
                logObj->updateLogConfig (Log::LEVEL_TYPE_ERROR,   Log::SINK_TYPE_CONSOLE | Log::SINK_TYPE_FILE);
            }

            void initTimeMgrInfo (void) {
                m_timeMgrInfo.meta.profileIdToProfileInfoMap = {};
            }

            float getDeltaTime (const char* profileId) {
                auto& profileIdToProfileInfoMap = m_timeMgrInfo.meta.profileIdToProfileInfoMap;
                if (profileIdToProfileInfoMap.find (profileId) == profileIdToProfileInfoMap.end()) {
                    LOG_ERROR (m_timeMgrInfo.resource.logObj) << "Profile info does not exist"
                                                              << " "
                                                              << "[" << profileId << "]"
                                                              << std::endl;
                    throw std::runtime_error ("Profile info does not exist");
                }
                return profileIdToProfileInfoMap[profileId].deltaTime;
            }

            float getElapsedTime (const char* profileId) {
                auto& profileIdToProfileInfoMap = m_timeMgrInfo.meta.profileIdToProfileInfoMap;
                if (profileIdToProfileInfoMap.find (profileId) == profileIdToProfileInfoMap.end()) {
                    LOG_ERROR (m_timeMgrInfo.resource.logObj) << "Profile info does not exist"
                                                              << " "
                                                              << "[" << profileId << "]"
                                                              << std::endl;
                    throw std::runtime_error ("Profile info does not exist");
                }
                return profileIdToProfileInfoMap[profileId].elapsedTime;
            }

            void beginProfile (const char* profileId) {
                auto& profileIdToProfileInfoMap = m_timeMgrInfo.meta.profileIdToProfileInfoMap;
                if (profileIdToProfileInfoMap.find (profileId) == profileIdToProfileInfoMap.end())
                    profileIdToProfileInfoMap.insert ({profileId, {}});

                profileIdToProfileInfoMap[profileId].beginTimePoint = std::chrono::high_resolution_clock::now();
            }

            void endProfile (const char* profileId) {
                auto& profileIdToProfileInfoMap = m_timeMgrInfo.meta.profileIdToProfileInfoMap;
                if (profileIdToProfileInfoMap.find (profileId) == profileIdToProfileInfoMap.end()) {
                    LOG_ERROR (m_timeMgrInfo.resource.logObj) << "Profile info does not exist"
                                                              << " "
                                                              << "[" << profileId << "]"
                                                              << std::endl;
                    throw std::runtime_error ("Profile info does not exist");
                }

                profileIdToProfileInfoMap[profileId].endTimePoint = std::chrono::high_resolution_clock::now();
                profileIdToProfileInfoMap[profileId].deltaTime    =
                    std::chrono::duration <float, std::chrono::seconds::period> (
                        profileIdToProfileInfoMap[profileId].endTimePoint -
                        profileIdToProfileInfoMap[profileId].beginTimePoint
                    ).count();
                profileIdToProfileInfoMap[profileId].elapsedTime += profileIdToProfileInfoMap[profileId].deltaTime;
            }

            ~SBTimeMgr (void) {
                delete m_timeMgrInfo.resource.logObj;
            }
    };
}   // namespace SandBox