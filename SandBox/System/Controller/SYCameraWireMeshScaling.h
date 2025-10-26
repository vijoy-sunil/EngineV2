#pragma once
#include "../../../Backend/Common.h"
#include "../../../Backend/Scene/SNSystemBase.h"
#include "../../../Backend/Scene/SNImpl.h"
#include "../../../Backend/Log/LGImpl.h"
#include "../../SBComponentType.h"

namespace SandBox {
    class SYCameraWireMeshScaling: public Scene::SNSystemBase {
        private:
            struct CameraWireMeshScalingInfo {
                struct Resource {
                    Scene::SNImpl* sceneObj;
                    Log::LGImpl* logObj;
                } resource;
            } m_cameraWireMeshScalingInfo;

        public:
            SYCameraWireMeshScaling (void) {
                m_cameraWireMeshScalingInfo = {};

                auto& logObj = m_cameraWireMeshScalingInfo.resource.logObj;
                logObj       = new Log::LGImpl();
                logObj->initLogInfo     ("Build/Log/SandBox",     __FILE__);
                logObj->updateLogConfig (Log::LEVEL_TYPE_INFO,    Log::SINK_TYPE_FILE);
                logObj->updateLogConfig (Log::LEVEL_TYPE_WARNING, Log::SINK_TYPE_CONSOLE | Log::SINK_TYPE_FILE);
                logObj->updateLogConfig (Log::LEVEL_TYPE_ERROR,   Log::SINK_TYPE_CONSOLE | Log::SINK_TYPE_FILE);
            }

            void initCameraWireMeshScalingInfo (Scene::SNImpl* sceneObj) {
                auto& resource    = m_cameraWireMeshScalingInfo.resource;
                if (sceneObj == nullptr) {
                    LOG_ERROR (resource.logObj) << NULL_DEPOBJ_MSG
                                                << std::endl;
                    throw std::runtime_error (NULL_DEPOBJ_MSG);
                }
                resource.sceneObj = sceneObj;
            }

            void update (const float aspectRatio) {
                auto& sceneObj              = m_cameraWireMeshScalingInfo.resource.sceneObj;
                for (auto const& entity: m_entities) {
                    auto cameraComponent    = sceneObj->getComponent <CameraComponent>    (entity);
                    auto transformComponent = sceneObj->getComponent <TransformComponent> (entity);
                    auto& farPlane          = cameraComponent->m_farPlane;
                    auto& orthoScale        = cameraComponent->m_orthoScale;
                    auto& scale             = transformComponent->m_scale;
                    /* Manually adjust the scale */
                    if (transformComponent->m_autoScaleDisabled)
                        continue;

                    switch (cameraComponent->m_projectionType) {
                        case PROJECTION_TYPE_PERSPECTIVE:
                        {
                            float tangent   = glm::tan (cameraComponent->m_fov / 2.0f);
                            scale           = {farPlane * tangent * aspectRatio, farPlane * tangent, farPlane};
                            break;
                        }
                        case PROJECTION_TYPE_ORTHOGRAPHIC:
                            scale           = {orthoScale, orthoScale, farPlane};
                            break;
                    }
                }
            }

            ~SYCameraWireMeshScaling (void) {
                delete m_cameraWireMeshScalingInfo.resource.logObj;
            }
    };
}   // namespace SandBox