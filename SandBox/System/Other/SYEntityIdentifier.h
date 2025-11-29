#pragma once
#include "../../../Backend/Common.h"
#include "../../../Backend/Scene/SNSystemBase.h"
#include "../../../Backend/Scene/SNImpl.h"
#include "../../../Backend/Log/LGImpl.h"
#include "../../../Backend/Scene/SNType.h"
#include "../../SBComponentType.h"

namespace SandBox {
    class SYEntityIdentifier: public Scene::SNSystemBase {
        private:
            struct EntityIdentifierInfo {
                struct Meta {
                    std::unordered_map <std::string, Scene::Entity> idToEntityMap;
                } meta;

                struct Resource {
                    Scene::SNImpl* sceneObj;
                    Log::LGImpl* logObj;
                } resource;
            } m_entityIdentifierInfo;

        public:
            SYEntityIdentifier (void) {
                m_entityIdentifierInfo = {};

                auto& logObj = m_entityIdentifierInfo.resource.logObj;
                logObj       = new Log::LGImpl();
                logObj->initLogInfo     ("Build/Log/SandBox",     __FILE__);
                logObj->updateLogConfig (Log::LEVEL_TYPE_INFO,    Log::SINK_TYPE_FILE);
                logObj->updateLogConfig (Log::LEVEL_TYPE_WARNING, Log::SINK_TYPE_CONSOLE | Log::SINK_TYPE_FILE);
                logObj->updateLogConfig (Log::LEVEL_TYPE_ERROR,   Log::SINK_TYPE_CONSOLE | Log::SINK_TYPE_FILE);
            }

            void initEntityIdentifierInfo (Scene::SNImpl* sceneObj) {
                auto& resource                            = m_entityIdentifierInfo.resource;
                m_entityIdentifierInfo.meta.idToEntityMap = {};

                if (sceneObj == nullptr) {
                    LOG_ERROR (resource.logObj) << NULL_DEPOBJ_MSG
                                                << std::endl;
                    throw std::runtime_error (NULL_DEPOBJ_MSG);
                }
                resource.sceneObj                         = sceneObj;
            }

            std::unordered_map <std::string, Scene::Entity>& getIdToEntityMap (void) {
                return m_entityIdentifierInfo.meta.idToEntityMap;
            }

            void update (void) {
                auto& idToEntityMap = m_entityIdentifierInfo.meta.idToEntityMap;
                auto& resource      = m_entityIdentifierInfo.resource;
                /* Clear previous saved data */
                idToEntityMap.clear();

                for (auto const& entity: m_entities) {
                    auto metaComponent = resource.sceneObj->getComponent <MetaComponent> (entity);
                    auto& id           = metaComponent->m_id;

                    if (idToEntityMap.find (id) != idToEntityMap.end())
                        LOG_WARNING (resource.logObj) << "Id already exists"
                                                      << " "
                                                      << "[" << id << "]"
                                                      << std::endl;
                    /* Overwrite existing entry if the id already exists */
                    idToEntityMap.insert ({id, entity});
                }
            }

            void generateReport (void) {
                auto& logObj = m_entityIdentifierInfo.resource.logObj;

                LOG_LITE_INFO (logObj)     << "{"  << std::endl;
                for (auto const& [id, entity]: m_entityIdentifierInfo.meta.idToEntityMap)
                    LOG_LITE_INFO (logObj) << "\t" << ALIGN_AND_PAD_M << id     << ", "
                                                   << ALIGN_AND_PAD_S << entity << std::endl;
                LOG_LITE_INFO (logObj)     << "}"  << std::endl;
            }

            ~SYEntityIdentifier (void) {
                delete m_entityIdentifierInfo.resource.logObj;
            }
    };
}   // namespace SandBox