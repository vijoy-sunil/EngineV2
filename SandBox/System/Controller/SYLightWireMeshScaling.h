#pragma once
#include "../../../Backend/Common.h"
#include "../../../Backend/Scene/SNSystemBase.h"
#include "../../../Backend/Scene/SNImpl.h"
#include "../../../Backend/Log/LGImpl.h"
#include "../../SBComponentType.h"

namespace SandBox {
    class SYLightWireMeshScaling: public Scene::SNSystemBase {
        private:
            struct LightWireMeshScalingInfo {
                struct Resource {
                    Scene::SNImpl* sceneObj;
                    Log::LGImpl* logObj;
                } resource;
            } m_lightWireMeshScalingInfo;

        public:
            SYLightWireMeshScaling (void) {
                m_lightWireMeshScalingInfo = {};

                auto& logObj = m_lightWireMeshScalingInfo.resource.logObj;
                logObj       = new Log::LGImpl();
                logObj->initLogInfo     ("Build/Log/SandBox",     __FILE__);
                logObj->updateLogConfig (Log::LEVEL_TYPE_INFO,    Log::SINK_TYPE_FILE);
                logObj->updateLogConfig (Log::LEVEL_TYPE_WARNING, Log::SINK_TYPE_CONSOLE | Log::SINK_TYPE_FILE);
                logObj->updateLogConfig (Log::LEVEL_TYPE_ERROR,   Log::SINK_TYPE_CONSOLE | Log::SINK_TYPE_FILE);
            }

            void initLightWireMeshScalingInfo (Scene::SNImpl* sceneObj) {
                auto& resource    = m_lightWireMeshScalingInfo.resource;
                if (sceneObj == nullptr) {
                    LOG_ERROR (resource.logObj) << NULL_DEPOBJ_MSG
                                                << std::endl;
                    throw std::runtime_error (NULL_DEPOBJ_MSG);
                }
                resource.sceneObj = sceneObj;
            }

            void update (void) {
                auto& sceneObj              = m_lightWireMeshScalingInfo.resource.sceneObj;
                for (auto const& entity: m_entities) {
                    auto lightComponent     = sceneObj->getComponent <LightComponent>     (entity);
                    auto transformComponent = sceneObj->getComponent <TransformComponent> (entity);
                    auto& farPlane          = lightComponent->m_farPlane;
                    auto& orthoScale        = lightComponent->m_orthoScale;
                    auto& scale             = transformComponent->m_scale;
                    /* Manually adjust the scale */
                    if (transformComponent->m_autoScaleDisabled)
                        continue;

                    switch (lightComponent->m_lightType) {
                        case LIGHT_TYPE_SUN:
                            scale           = {orthoScale, orthoScale, farPlane};
                            break;
                        case LIGHT_TYPE_SPOT:
                        {
                            float tangent   = glm::tan (glm::acos (lightComponent->m_outerRadius));
                            scale           = {farPlane * tangent, farPlane * tangent, farPlane};
                            break;
                        }
                        case LIGHT_TYPE_POINT:
                            scale           = glm::vec3 (farPlane);
                            break;
                    }
                }
            }

            ~SYLightWireMeshScaling (void) {
                delete m_lightWireMeshScalingInfo.resource.logObj;
            }
    };
}   // namespace SandBox