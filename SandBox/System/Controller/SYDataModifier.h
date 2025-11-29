#pragma once
#include "../../../Backend/Common.h"
#include "../../../Backend/Scene/SNSystemBase.h"
#include "../../../Backend/Scene/SNImpl.h"
#include "../../../Backend/Log/LGImpl.h"
#include "../../SBTimeMgr.h"
#include "../../../Backend/Scene/SNType.h"
#include "../../SBComponentType.h"

namespace SandBox {
    class SYDataModifier: public Scene::SNSystemBase {
        private:
            /*  Naming hierarchy
             *  +---------------------------------------------------------------------------+
             *  | Modifier tree info                                                        |
             *  +---------------------------------------------------------------------------+
             *  |   +-------------------------------------------------------------------+   |
             *  |   | Modifier tree                                                     |   |
             *  |   +-------------------------------------------------------------------+   |
             *  |   |   +-------+           +-----------------------+                   |   |
             *  |   |   |  S,0  |---------->|  D,0                  |----------> ...    |   |
             *  |   |   +-------+           +-----------------------+                   |   |
             *  |   |   root                |   +---------------+   |                   |   |
             *  |   |                       |   | Modifier info |   |                   |   |
             *  |   |       :               |   +---------------+   |                   |   |
             *  |   |       :               |   entity              |                   |   |
             *  |   |       :               +-----------------------+                   |   |
             *  |   |                       node                                        |   |
             *  |   |   +-------+                                                       |   |
             *  |   |   |  S,n  |----------> ...                                        |   |
             *  |   |   +-------+                                                       |   |
             *  |   |   root                                                            |   |
             *  |   +-------------------------------------------------------------------+   |
             *  +---------------------------------------------------------------------------+
            */
            struct ModifierTreeInfo {
                struct Node {
                    Scene::Entity entity;
                    Node* parent;
                    std::vector <Node*> children;
                };

                std::unordered_map <Scene::Entity, Node*> entityToRootMap;
                std::unordered_map <Scene::Entity, Node*> entityToNodeMap;
            };

            struct DataModifierInfo {
                struct Meta {
                    ModifierTreeInfo positionModifierTreeInfo;
                    ModifierTreeInfo orientationModifierTreeInfo;
                    ModifierTreeInfo scaleModifierTreeInfo;
                } meta;

                struct Resource {
                    Scene::SNImpl* sceneObj;
                    Log::LGImpl* logObj;
                    SBTimeMgr* timeMgrObj;
                } resource;
            } m_dataModifierInfo;

            void addModifierTreeNode (ModifierTreeInfo* modifierTreeInfo,
                                      const Scene::Entity srcEntity,
                                      const Scene::Entity dstEntity) {

                auto& entityToRootMap = modifierTreeInfo->entityToRootMap;
                auto& entityToNodeMap = modifierTreeInfo->entityToNodeMap;

                if (entityToNodeMap.find (srcEntity) == entityToNodeMap.end()) {
                    /* CASE 0:  New src node (S,0), new dst node (D,0)
                     *          +-------+(*)        +-------+(*)
                     *          |  S,0  |---------->|  D,0  |
                     *          +-------+           +-------+
                     *          root                node
                    */
                    if (entityToNodeMap.find (dstEntity) == entityToNodeMap.end()) {
                        auto srcNode               = new ModifierTreeInfo::Node;
                        auto dstNode               = new ModifierTreeInfo::Node;

                        srcNode->entity            = srcEntity;
                        srcNode->parent            = nullptr;
                        srcNode->children.push_back (dstNode);
                        dstNode->entity            = dstEntity;
                        dstNode->parent            = srcNode;

                        entityToRootMap[srcEntity] = srcNode;

                        entityToNodeMap[srcEntity] = srcNode;
                        entityToNodeMap[dstEntity] = dstNode;
                    }
                    /* CASE 1:  New src node (S,0), dst node (S,1) exists as a root
                     *          +-------+
                     *          |  S,1  |----------> ...
                     *          +-------+
                     *          root
                     *
                     *          Remove (S,1) as root and add it as a child to (S,0)
                     *          +-------+(*)        +-------+
                     *          |  S,0  |---------->|  S,1  |----------> ...
                     *          +-------+           +-------+
                     *          root                node
                    */
                    else {
                        auto srcNode               = new ModifierTreeInfo::Node;
                        auto dstNode               = entityToNodeMap[dstEntity];

                        srcNode->entity            = srcEntity;
                        srcNode->parent            = nullptr;
                        srcNode->children.push_back (dstNode);
                        dstNode->parent            = srcNode;

                        entityToRootMap.erase (dstEntity);
                        entityToRootMap[srcEntity] = srcNode;

                        entityToNodeMap[srcEntity] = srcNode;
                    }
                }
                else {
                    if (entityToRootMap.find (srcEntity) == entityToRootMap.end()) {
                        /* CASE 2:  Src node (S,0) exists as a child, new dst node (D,1)
                         *                              +-------+           +-------+
                         *               ... ---------->|  S,0  |---------->|  D,0  |----------> ...
                         *                              +---+---+           +-------+
                         *                              node|               node
                         *                                  |               +-------+(*)
                         *                                  +-------------->|  D,1  |
                         *                                                  +-------+
                         *                                                  node
                        */
                        if (entityToNodeMap.find (dstEntity) == entityToNodeMap.end()) {
                            auto srcNode               = entityToNodeMap[srcEntity];
                            auto dstNode               = new ModifierTreeInfo::Node;

                            srcNode->children.push_back (dstNode);
                            dstNode->entity            = dstEntity;
                            dstNode->parent            = srcNode;

                            entityToNodeMap[dstEntity] = dstNode;
                        }
                        /* CASE 3:  Src node (S,0) exists as a child, dst node (S,1) exists as a root
                         *                              +-------+           +-------+
                         *               ... ---------->|  S,0  |---------->|  D,0  |----------> ...
                         *                              +-------+           +-------+
                         *                              node                node
                         *          +-------+
                         *          |  S,1  |----------> ...
                         *          +-------+
                         *          root
                         *
                         *          Remove (S,1) as root and add it as a child to (S,0)
                         *                              +-------+           +-------+
                         *               ... ---------->|  S,0  |---------->|  D,0  |----------> ...
                         *                              +---+---+           +-------+
                         *                              node|               node
                         *                                  |               +-------+
                         *                                  +-------------->|  S,1  |----------> ...
                         *                                                  +-------+
                         *                                                  node
                        */
                        else {
                            auto srcNode    = entityToNodeMap[srcEntity];
                            auto dstNode    = entityToNodeMap[dstEntity];

                            srcNode->children.push_back (dstNode);
                            dstNode->parent = srcNode;

                            entityToRootMap.erase (dstEntity);
                        }
                    }
                    else {
                        /* CASE 4:  Src node (S,0) exists as a root, new dst node (D,0)
                         *          +-------+
                         *          |  S,0  |----------> ...
                         *          +---+---+
                         *          root|
                         *              |               +-------+(*)
                         *              +-------------->|  D,0  |
                         *                              +-------+
                         *                              node
                        */
                        if (entityToNodeMap.find (dstEntity) == entityToNodeMap.end()) {
                            auto srcNode               = entityToNodeMap[srcEntity];
                            auto dstNode               = new ModifierTreeInfo::Node;

                            srcNode->children.push_back (dstNode);
                            dstNode->entity            = dstEntity;
                            dstNode->parent            = srcNode;

                            entityToNodeMap[dstEntity] = dstNode;
                        }
                        /* CASE 5:  Src node (S,0) exists as a root, dst node (S,1) exists as a root
                         *          +-------+
                         *          |  S,0  |----------> ...
                         *          +-------+
                         *          root
                         *          +-------+
                         *          |  S,1  |----------> ...
                         *          +-------+
                         *          root
                         *
                         *          Remove (S,1) as root and add it as a child to (S,0)
                         *          +-------+
                         *          |  S,0  |----------> ...
                         *          +---+---+
                         *          root|
                         *              |               +-------+
                         *              +-------------->|  S,1  |----------> ...
                         *                              +-------+
                         *                              node
                        */
                        else {
                            auto srcNode    = entityToNodeMap[srcEntity];
                            auto dstNode    = entityToNodeMap[dstEntity];

                            srcNode->children.push_back (dstNode);
                            dstNode->parent = srcNode;

                            entityToRootMap.erase (dstEntity);
                        }
                    }
                }
            }

            void destroyModifierTreeNodes (void) {
                auto& meta = m_dataModifierInfo.meta;
                for (auto const& [entity, node]: meta.scaleModifierTreeInfo.entityToNodeMap)
                    delete node;
                for (auto const& [entity, node]: meta.orientationModifierTreeInfo.entityToNodeMap)
                    delete node;
                for (auto const& [entity, node]: meta.positionModifierTreeInfo.entityToNodeMap)
                    delete node;

                meta.positionModifierTreeInfo.entityToRootMap.clear();
                meta.positionModifierTreeInfo.entityToNodeMap.clear();

                meta.orientationModifierTreeInfo.entityToRootMap.clear();
                meta.orientationModifierTreeInfo.entityToNodeMap.clear();

                meta.scaleModifierTreeInfo.entityToRootMap.clear();
                meta.scaleModifierTreeInfo.entityToNodeMap.clear();
            }

            void displayModifierTree (const ModifierTreeInfo::Node* root, const uint32_t treeDepth = 0) {
                if (root == nullptr)
                    return;

                auto& logObj = m_dataModifierInfo.resource.logObj;
                /* Tree intendation */
                for (uint32_t i = 0; i < treeDepth; i++)    LOG_LITE_INFO (logObj) << "\t";
                if (treeDepth == 0)                         LOG_LITE_INFO (logObj) << "\t";
                else                                        LOG_LITE_INFO (logObj) << "| - - - - > ";

                LOG_LITE_INFO (logObj) << root->entity
                                       << std::endl;

                for (auto const& child: root->children)
                    displayModifierTree (child, treeDepth + 1);
            }

            void positionModifierTreeUpdate (const ModifierTreeInfo::Node* root) {
                if (root == nullptr)
                    return;

                if (root->parent != nullptr) {
                    auto& resource             = m_dataModifierInfo.resource;
                    auto& sceneObj             = resource.sceneObj;
                    auto srcEntity             = root->parent->entity;
                    auto dstEntity             = root->entity;
                    auto modifiersComponent    = sceneObj->getComponent <ModifiersComponent> (dstEntity);
                    auto& positionModifierInfo = modifiersComponent->m_positionModifierInfo;
                    float elapsedTime          = resource.timeMgrObj->getElapsedTime ("FRAME_RENDER");

                    switch (positionModifierInfo.m_modifierType) {
                        case MODIFIER_TYPE_COPY:
                        {
                            auto srcTransformComponent        = sceneObj->getComponent <TransformComponent> (srcEntity);
                            auto dstTransformComponent        = sceneObj->getComponent <TransformComponent> (dstEntity);
                            glm::vec3 offset                  = positionModifierInfo.getDeltaY (elapsedTime);
                            dstTransformComponent->m_position = srcTransformComponent->m_position + offset;
                            break;
                        }
                        default:
                            break;
                    }
                }
                for (auto const& child: root->children)
                    positionModifierTreeUpdate (child);
            }

            void orientationModifierTreeUpdate (const ModifierTreeInfo::Node* root,
                                                const Scene::Entity activeCameraEntity) {
                if (root == nullptr)
                    return;

                if (root->parent != nullptr) {
                    auto& resource                = m_dataModifierInfo.resource;
                    auto& sceneObj                = resource.sceneObj;
                    auto dstEntity                = root->entity;
                    auto modifiersComponent       = sceneObj->getComponent <ModifiersComponent> (dstEntity);
                    auto& orientationModifierInfo = modifiersComponent->m_orientationModifierInfo;
                    float deltaTime               = resource.timeMgrObj->getDeltaTime ("FRAME_RENDER");

                    switch (orientationModifierInfo.m_modifierType) {
                        case MODIFIER_TYPE_LINEAR:
                        {
                            auto dstTransformComponent      = sceneObj->getComponent <TransformComponent> (dstEntity);

                            dstTransformComponent->addYaw   (orientationModifierInfo.m_verticalShift.y * deltaTime);
                            dstTransformComponent->addPitch (orientationModifierInfo.m_verticalShift.x * deltaTime);
                            dstTransformComponent->addRoll  (orientationModifierInfo.m_verticalShift.z * deltaTime);
                            break;
                        }
                        case MODIFIER_TYPE_BILL_BOARD:
                        {
                            /* Update modifier info since bill boarding is always associated with the active camera */
                            auto srcEntity                  = activeCameraEntity;
                            auto metaComponent              = sceneObj->getComponent <MetaComponent>      (srcEntity);
                            orientationModifierInfo.m_srcId = metaComponent->m_id;

                            auto srcTransformComponent      = sceneObj->getComponent <TransformComponent> (srcEntity);
                            auto dstTransformComponent      = sceneObj->getComponent <TransformComponent> (dstEntity);

                            dstTransformComponent->lookAt (srcTransformComponent->m_position -
                                                           dstTransformComponent->m_position);
                            break;
                        }
                        default:
                            break;
                    }
                }
                for (auto const& child: root->children)
                    orientationModifierTreeUpdate (child, activeCameraEntity);
            }

            void scaleModifierTreeUpdate (const ModifierTreeInfo::Node* root, const float aspectRatio) {
                if (root == nullptr)
                    return;

                if (root->parent != nullptr) {
                    auto& resource          = m_dataModifierInfo.resource;
                    auto& sceneObj          = resource.sceneObj;
                    auto srcEntity          = root->parent->entity;
                    auto dstEntity          = root->entity;
                    auto modifiersComponent = sceneObj->getComponent <ModifiersComponent> (dstEntity);
                    auto& scaleModifierInfo = modifiersComponent->m_scaleModifierInfo;
                    float elapsedTime       = resource.timeMgrObj->getElapsedTime ("FRAME_RENDER");

                    switch (scaleModifierInfo.m_modifierType) {
                        case MODIFIER_TYPE_COPY:
                        {
                            auto srcTransformComponent     = sceneObj->getComponent <TransformComponent> (srcEntity);
                            auto dstTransformComponent     = sceneObj->getComponent <TransformComponent> (dstEntity);
                            glm::vec3 offset               = scaleModifierInfo.getDeltaY (elapsedTime);
                            dstTransformComponent->m_scale = srcTransformComponent->m_scale + offset;
                            break;
                        }
                        case MODIFIER_TYPE_LIGHT_FRUSTUM:
                        {
                            auto srcLightComponent         = sceneObj->getComponent <LightComponent>     (srcEntity);
                            auto dstTransformComponent     = sceneObj->getComponent <TransformComponent> (dstEntity);
                            auto& farPlane                 = srcLightComponent->m_farPlane;
                            auto& orthoScale               = srcLightComponent->m_orthoScale;
                            auto& scale                    = dstTransformComponent->m_scale;

                            switch (srcLightComponent->m_lightType) {
                                case LIGHT_TYPE_SUN:
                                    scale                  = {orthoScale, orthoScale, farPlane};
                                    break;
                                case LIGHT_TYPE_SPOT:
                                {
                                    float tangent          = glm::tan (glm::acos (srcLightComponent->m_outerRadius));
                                    scale                  = {farPlane * tangent, farPlane * tangent, farPlane};
                                    break;
                                }
                                case LIGHT_TYPE_POINT:
                                    scale                  = glm::vec3 (farPlane);
                                    break;
                            }
                            break;
                        }
                        case MODIFIER_TYPE_CAMERA_FRUSTUM:
                        {
                            auto srcCameraComponent        = sceneObj->getComponent <CameraComponent>    (srcEntity);
                            auto dstTransformComponent     = sceneObj->getComponent <TransformComponent> (dstEntity);
                            auto& farPlane                 = srcCameraComponent->m_farPlane;
                            auto& orthoScale               = srcCameraComponent->m_orthoScale;
                            auto& scale                    = dstTransformComponent->m_scale;

                            switch (srcCameraComponent->m_projectionType) {
                                case PROJECTION_TYPE_PERSPECTIVE:
                                {
                                    float tangent          = glm::tan (srcCameraComponent->m_fov / 2.0f);
                                    scale                  = {farPlane * tangent * aspectRatio,
                                                              farPlane * tangent,
                                                              farPlane};
                                    break;
                                }
                                case PROJECTION_TYPE_ORTHOGRAPHIC:
                                    scale                  = {orthoScale, orthoScale, farPlane};
                                    break;
                            }
                            break;
                        }
                        default:
                            break;
                    }
                }
                for (auto const& child: root->children)
                    scaleModifierTreeUpdate (child, aspectRatio);
            }

        public:
            SYDataModifier (void) {
                m_dataModifierInfo = {};

                auto& logObj = m_dataModifierInfo.resource.logObj;
                logObj       = new Log::LGImpl();
                logObj->initLogInfo     ("Build/Log/SandBox",     __FILE__);
                logObj->updateLogConfig (Log::LEVEL_TYPE_INFO,    Log::SINK_TYPE_FILE);
                logObj->updateLogConfig (Log::LEVEL_TYPE_WARNING, Log::SINK_TYPE_CONSOLE | Log::SINK_TYPE_FILE);
                logObj->updateLogConfig (Log::LEVEL_TYPE_ERROR,   Log::SINK_TYPE_CONSOLE | Log::SINK_TYPE_FILE);
            }

            void initDataModifierInfo (Scene::SNImpl* sceneObj, SBTimeMgr* timeMgrObj) {
                auto& meta                       = m_dataModifierInfo.meta;
                auto& resource                   = m_dataModifierInfo.resource;

                meta.positionModifierTreeInfo    = {};
                meta.orientationModifierTreeInfo = {};
                meta.scaleModifierTreeInfo       = {};

                if (sceneObj == nullptr || timeMgrObj == nullptr) {
                    LOG_ERROR (resource.logObj) << NULL_DEPOBJ_MSG
                                                << std::endl;
                    throw std::runtime_error (NULL_DEPOBJ_MSG);
                }
                resource.sceneObj                = sceneObj;
                resource.timeMgrObj              = timeMgrObj;
            }

            void update (const std::unordered_map <std::string, Scene::Entity> idToEntityMap) {
                auto& meta = m_dataModifierInfo.meta;
                /* Clear previous saved data */
                destroyModifierTreeNodes();

                /* Create modifier trees */
                for (auto const& entity: m_entities) {
                    auto modifiersComponent       = m_dataModifierInfo.resource.sceneObj->getComponent
                                                    <ModifiersComponent> (entity);
                    auto& positionModifierInfo    = modifiersComponent->m_positionModifierInfo;
                    auto& orientationModifierInfo = modifiersComponent->m_orientationModifierInfo;
                    auto& scaleModifierInfo       = modifiersComponent->m_scaleModifierInfo;

                    switch (positionModifierInfo.m_modifierType) {
                        case MODIFIER_TYPE_NONE:
                            break;
                        default:
                        {
                            auto it  = idToEntityMap.find (positionModifierInfo.m_srcId);
                            if  (it == idToEntityMap.end()) break;

                            addModifierTreeNode (&meta.positionModifierTreeInfo,
                                                 it->second,
                                                 entity);
                            break;
                        }
                    }
                    switch (orientationModifierInfo.m_modifierType) {
                        case MODIFIER_TYPE_NONE:
                            break;
                        default:
                        {
                            auto it  = idToEntityMap.find (orientationModifierInfo.m_srcId);
                            if  (it == idToEntityMap.end()) break;

                            addModifierTreeNode (&meta.orientationModifierTreeInfo,
                                                 it->second,
                                                 entity);
                            break;
                        }
                    }
                    switch (scaleModifierInfo.m_modifierType) {
                        case MODIFIER_TYPE_NONE:
                            break;
                        default:
                        {
                            auto it  = idToEntityMap.find (scaleModifierInfo.m_srcId);
                            if  (it == idToEntityMap.end()) break;

                            addModifierTreeNode (&meta.scaleModifierTreeInfo,
                                                 it->second,
                                                 entity);
                            break;
                        }
                    }
                }
            }

            void update (const Scene::Entity activeCameraEntity, const float aspectRatio) {
                auto& meta = m_dataModifierInfo.meta;
                for (auto const& [entity, root]: meta.positionModifierTreeInfo.entityToRootMap)
                    positionModifierTreeUpdate    (root);

                for (auto const& [entity, root]: meta.orientationModifierTreeInfo.entityToRootMap)
                    orientationModifierTreeUpdate (root, activeCameraEntity);

                for (auto const& [entity, root]: meta.scaleModifierTreeInfo.entityToRootMap)
                    scaleModifierTreeUpdate       (root, aspectRatio);
            }

            void generateReport (void) {
                auto& meta   = m_dataModifierInfo.meta;
                auto& logObj = m_dataModifierInfo.resource.logObj;

                LOG_LITE_INFO (logObj) << "POSITION"    << std::endl;
                LOG_LITE_INFO (logObj) << "["           << std::endl;
                for (auto const& [entity, root]: meta.positionModifierTreeInfo.entityToRootMap) {
                    displayModifierTree (root);
                    LOG_LITE_INFO (logObj)              << std::endl;
                }
                LOG_LITE_INFO (logObj) << "]"           << std::endl;

                LOG_LITE_INFO (logObj) << "ORIENTATION" << std::endl;
                LOG_LITE_INFO (logObj) << "["           << std::endl;
                for (auto const& [entity, root]: meta.orientationModifierTreeInfo.entityToRootMap) {
                    displayModifierTree (root);
                    LOG_LITE_INFO (logObj)              << std::endl;
                }
                LOG_LITE_INFO (logObj) << "]"           << std::endl;

                LOG_LITE_INFO (logObj) << "SCALE"       << std::endl;
                LOG_LITE_INFO (logObj) << "["           << std::endl;
                for (auto const& [entity, root]: meta.scaleModifierTreeInfo.entityToRootMap) {
                    displayModifierTree (root);
                    LOG_LITE_INFO (logObj)              << std::endl;
                }
                LOG_LITE_INFO (logObj) << "]"           << std::endl;
            }

            ~SYDataModifier (void) {
                destroyModifierTreeNodes();
                delete m_dataModifierInfo.resource.logObj;
            }
    };
}   // namespace SandBox