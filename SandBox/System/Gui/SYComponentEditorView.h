#pragma once
#include "../../../Backend/Common.h"
#include "../../../Backend/Scene/SNSystemBase.h"
#include "../../../Backend/Scene/SNImpl.h"
#include "../../../Backend/Collection/CNImpl.h"
#include "../../../Backend/Log/LGImpl.h"
#include "../../../Backend/Renderer/VKImage.h"
#include "../../../Backend/Renderer/VKSampler.h"
#include "../../../Backend/Renderer/VKGui.h"
#include "../../../Backend/Scene/SNType.h"
#include "SYGuiHelper.h"
#include "../../SBComponentType.h"

namespace SandBox {
    class SYComponentEditorView: public Scene::SNSystemBase {
        private:
            struct ComponentEditorViewInfo {
                struct Meta {
                    uint32_t selectedModifierInfoIdx;
                    uint32_t selectedActionIdx;
                    std::vector <uint32_t> actionIndices;
                    ImTextureID textureId;
                } meta;

                struct Flag {
                    ImGuiColorEditFlags colorEditFlags;
                } flag;

                struct Resource {
                    Scene::SNImpl* sceneObj;
                    Log::LGImpl* logObj;
                } resource;
            } m_componentEditorViewInfo;

            void createModifierInfoFields (ModifiersComponent::ModifierInfo* modifierInfo) {
                auto& srcId              = modifierInfo->m_srcId;
                std::string modifierType = std::string (getModifierTypeString (modifierInfo->m_modifierType));
                auto& amplitude          = modifierInfo->m_amplitude;
                auto& frequency          = modifierInfo->m_frequency;
                auto& phaseShift         = modifierInfo->m_phaseShift;
                auto& verticalShift      = modifierInfo->m_verticalShift;

                ImGui::SeparatorText ("General");
                createTextField      (srcId,             "Src id");
                ImGui::BeginDisabled (true);
                createTextField      (modifierType,      "Modifier type");
                ImGui::EndDisabled();

                ImGui::SeparatorText ("Amplitude");      createFloat3Fields (0, amplitude);
                ImGui::SeparatorText ("Frequency");      createFloat3Fields (1, frequency);
                ImGui::SeparatorText ("Phase shift");    createFloat3Fields (2, phaseShift);
                ImGui::SeparatorText ("Vertical shift"); createFloat3Fields (3, verticalShift);
            }

        public:
            SYComponentEditorView (void) {
                m_componentEditorViewInfo = {};

                auto& logObj = m_componentEditorViewInfo.resource.logObj;
                logObj       = new Log::LGImpl();
                logObj->initLogInfo     ("Build/Log/SandBox",     __FILE__);
                logObj->updateLogConfig (Log::LEVEL_TYPE_INFO,    Log::SINK_TYPE_FILE);
                logObj->updateLogConfig (Log::LEVEL_TYPE_WARNING, Log::SINK_TYPE_CONSOLE | Log::SINK_TYPE_FILE);
                logObj->updateLogConfig (Log::LEVEL_TYPE_ERROR,   Log::SINK_TYPE_CONSOLE | Log::SINK_TYPE_FILE);
            }

            void initComponentEditorViewInfo (Scene::SNImpl* sceneObj, Collection::CNImpl* collectionObj) {
                auto& meta                                    = m_componentEditorViewInfo.meta;
                auto& resource                                = m_componentEditorViewInfo.resource;

                meta.selectedModifierInfoIdx                  = 0;
                meta.selectedActionIdx                        = UINT32_MAX;
                meta.actionIndices                            = {
                    0,  /* Add    */
                    1   /* Remove */
                };
                m_componentEditorViewInfo.flag.colorEditFlags = ImGuiColorEditFlags_NoBorder   |
                                                                ImGuiColorEditFlags_AlphaBar   |
                                                                ImGuiColorEditFlags_DisplayRGB |
                                                                ImGuiColorEditFlags_Float      |
                                                                ImGuiColorEditFlags_InputRGB;

                if (sceneObj == nullptr || collectionObj == nullptr) {
                    LOG_ERROR (resource.logObj) << NULL_DEPOBJ_MSG
                                                << std::endl;
                    throw std::runtime_error (NULL_DEPOBJ_MSG);
                }
                resource.sceneObj                             = sceneObj;
                auto imageObj                                 =
                    collectionObj->getCollectionTypeInstance <Renderer::VKImage>   ("G_DEFAULT_TEXTURE_2");
                auto samplerObj                               =
                    collectionObj->getCollectionTypeInstance <Renderer::VKSampler> ("F_LIGHT_GBUFFER");
                auto guiObj                                   =
                    collectionObj->getCollectionTypeInstance <Renderer::VKGui>     ("DRAW_OPS");
                meta.textureId                                = guiObj->addTexture (
                    *imageObj->getImageView(),
                    *samplerObj->getSampler(),
                    VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL
                );
            }

            void update (const Scene::Entity selectedEntity,
                         Scene::Entity& activeCameraEntity,
                         Scene::ComponentType& selectedComponentType) {

                createTabView (ICON_FA_PEN " Component editor",
                    [this, selectedEntity, &selectedComponentType](void) {
                        auto& meta = m_componentEditorViewInfo.meta;
                        for (auto const& [type, info]: g_componentTypeToLabelInfoMap) {
                            bool buttonSelected  = selectedComponentType == type;
                            auto entitySignature = m_componentEditorViewInfo.resource.sceneObj->getEntitySignature (
                                selectedEntity
                            );
                            if (!entitySignature[type])
                                continue;

                            ImGui::TableNextRow (ImGuiTableRowFlags_None);
                            ImGui::TableNextColumn();

                            if (createTabButton (type, info, buttonSelected))
                                selectedComponentType = type;
                        }
                        for (auto const& idx: meta.actionIndices) {
                            ImGui::TableNextRow (ImGuiTableRowFlags_None);
                            ImGui::TableNextColumn();

                            if (createTabButton (idx, g_actionIdxToLabelInfoMap[idx], false))
                                meta.selectedActionIdx = idx;
                        }
                    },
                    [this, selectedEntity, &activeCameraEntity, selectedComponentType](void) {
                        auto& meta           = m_componentEditorViewInfo.meta;
                        auto& colorEditFlags = m_componentEditorViewInfo.flag.colorEditFlags;
                        auto& sceneObj       = m_componentEditorViewInfo.resource.sceneObj;

                        switch (selectedComponentType) {
                            case 0:
                            {   /* Meta component type */
                                auto metaComponent  = sceneObj->getComponent <MetaComponent> (selectedEntity);
                                auto& id            = metaComponent->m_id;
                                std::string tagType = std::string (getTagTypeString (metaComponent->m_tagType));

                                ImGui::SeparatorText ("General");
                                createTextField      (id,      "Id");
                                ImGui::BeginDisabled (true);
                                createTextField      (tagType, "Tag type");
                                ImGui::EndDisabled();
                                break;
                            }
                            case 1:
                            {   /* Mesh component type */
                                auto meshComponent   = sceneObj->getComponent <MeshComponent> (selectedEntity);
                                std::string loadType = std::string (getLoadTypeString (meshComponent->m_loadType));
                                auto& modelFilePath  = meshComponent->m_modelFilePath;
                                auto& mtlFileDirPath = meshComponent->m_mtlFileDirPath;
                                auto& imageFilePath  = meshComponent->m_imageFilePath;

                                ImGui::SeparatorText ("General");
                                ImGui::BeginDisabled (true);
                                createTextField      (loadType,       "Load type");
                                ImGui::EndDisabled();

                                ImGui::SeparatorText ("Path");
                                ImGui::BeginDisabled (true);
                                createTextField      (modelFilePath,  "Model file");
                                createTextField      (mtlFileDirPath, "Mtl file dir");
                                createTextField      (imageFilePath,  "Image file");
                                ImGui::EndDisabled();
                                break;
                            }
                            case 2:
                            {   /* Light component type */
                                auto lightComponent   = sceneObj->getComponent <LightComponent> (selectedEntity);
                                std::string lightType = std::string (getLightTypeString (lightComponent->m_lightType));
                                auto& ambient         = lightComponent->m_ambient;
                                auto& diffuse         = lightComponent->m_diffuse;
                                auto& specular        = lightComponent->m_specular;
                                auto& constant        = lightComponent->m_constant;
                                auto& linear          = lightComponent->m_linear;
                                auto& quadratic       = lightComponent->m_quadratic;
                                auto& innerRadius     = lightComponent->m_innerRadius;
                                auto& outerRadius     = lightComponent->m_outerRadius;
                                auto& nearPlane       = lightComponent->m_nearPlane;
                                auto& farPlane        = lightComponent->m_farPlane;
                                auto& orthoScale      = lightComponent->m_orthoScale;

                                float innerRadiusDeg  = glm::degrees (glm::acos (innerRadius));
                                float outerRadiusDeg  = glm::degrees (glm::acos (outerRadius));

                                ImGui::SeparatorText ("General");
                                ImGui::BeginDisabled (true);
                                createTextField      (lightType,      "Light type");
                                ImGui::EndDisabled();

                                ImGui::SeparatorText ("Color");
                                ImGui::ColorEdit3    ("Ambient",      glm::value_ptr (ambient),  colorEditFlags);
                                ImGui::ColorEdit3    ("Diffuse",      glm::value_ptr (diffuse),  colorEditFlags);
                                ImGui::ColorEdit3    ("Specular",     glm::value_ptr (specular), colorEditFlags);

                                ImGui::SeparatorText ("Attenuation");
                                createFloatField     (constant,       "Constant");
                                createFloatField     (linear,         "Linear");
                                createFloatField     (quadratic,      "Quadratic");

                                ImGui::SeparatorText ("Radius");
                                ImGui::BeginDisabled (lightType !=    "LIGHT_TYPE_SPOT");
                                createFloatField     (innerRadiusDeg, "Inner");
                                createFloatField     (outerRadiusDeg, "Outer");
                                ImGui::EndDisabled();

                                ImGui::SeparatorText ("Frustum");
                                createFloatField     (nearPlane,      "Near plane");
                                createFloatField     (farPlane,       "Far plane");
                                createFloatField     (orthoScale,     "Ortho scale");

                                innerRadius = glm::cos (glm::radians (innerRadiusDeg));
                                outerRadius = glm::cos (glm::radians (outerRadiusDeg));
                                break;
                            }
                            case 3:
                            {   /* Camera component type */
                                auto cameraComponent       = sceneObj->getComponent <CameraComponent> (selectedEntity);
                                std::string projectionType = std::string (getProjectionTypeString (
                                    cameraComponent->m_projectionType
                                ));
                                auto& fov                  = cameraComponent->m_fov;
                                auto& nearPlane            = cameraComponent->m_nearPlane;
                                auto& farPlane             = cameraComponent->m_farPlane;
                                auto& orthoScale           = cameraComponent->m_orthoScale;

                                float fovDeg               = glm::degrees (fov);
                                bool checkBoxSelected      = selectedEntity == activeCameraEntity;

                                ImGui::Checkbox      ("Active",       &checkBoxSelected);

                                ImGui::SeparatorText ("General");
                                ImGui::BeginDisabled (true);
                                createTextField      (projectionType, "Projection type");
                                ImGui::EndDisabled();

                                ImGui::SeparatorText ("Frustum");
                                createFloatField     (fovDeg,         "Fov");
                                createFloatField     (nearPlane,      "Near plane");
                                createFloatField     (farPlane,       "Far plane");
                                createFloatField     (orthoScale,     "Ortho scale");

                                fov = glm::radians (fovDeg);
                                if (checkBoxSelected)
                                    activeCameraEntity = selectedEntity;
                                break;
                            }
                            case 4:
                            {   /* Transform component type */
                                auto transformComponent   = sceneObj->getComponent <TransformComponent> (selectedEntity);
                                auto& position            = transformComponent->m_position;
                                auto& orientation         = transformComponent->m_orientation;
                                auto& scale               = transformComponent->m_scale;

                                glm::vec3 initialRotation = glm::degrees (glm::eulerAngles (orientation));
                                glm::vec3 finalRotation   = initialRotation;
                                glm::vec3 deltaRotation   = glm::vec3 (0.0f);

                                ImGui::SeparatorText ("Position"); createFloat3Fields (0, position);
                                ImGui::SeparatorText ("Rotation"); createFloat3Fields (1, finalRotation);
                                ImGui::SeparatorText ("Scale");    createFloat3Fields (2, scale);

                                /* Compute delta */
                                deltaRotation = glm::radians       (finalRotation - initialRotation);
                                if (deltaRotation.y != 0.0f)       transformComponent->addYaw   (deltaRotation.y);
                                if (deltaRotation.x != 0.0f)       transformComponent->addPitch (deltaRotation.x);
                                if (deltaRotation.z != 0.0f)       transformComponent->addRoll  (deltaRotation.z);
                                break;
                            }
                            case 5:
                            {   /* Texture idx offsets component type */
                                auto textureIdxOffsetsComponent = sceneObj->getComponent
                                                                  <TextureIdxOffsetsComponent> (selectedEntity);
                                auto& offsets                   = textureIdxOffsetsComponent->m_offsets;

                                ImGui::SeparatorText ("Offsets");
                                createIntField       (offsets[0], "Diffuse");
                                createIntField       (offsets[1], "Specular");
                                createIntField       (offsets[2], "Emission");
                                break;
                            }
                            case 6:
                            {   /* Color component type */
                                auto colorComponent = sceneObj->getComponent <ColorComponent> (selectedEntity);
                                auto& color         = colorComponent->m_color;

                                ImGui::SeparatorText ("Color");
                                ImGui::ColorPicker4  ("Color", glm::value_ptr (color), colorEditFlags);
                                break;
                            }
                            case 7:
                            {   /* Modifiers component type */
                                auto modifiersComponent       = sceneObj->getComponent
                                                                <ModifiersComponent> (selectedEntity);
                                auto& positionModifierInfo    = modifiersComponent->m_positionModifierInfo;
                                auto& orientationModifierInfo = modifiersComponent->m_orientationModifierInfo;
                                auto& scaleModifierInfo       = modifiersComponent->m_scaleModifierInfo;

                                createCombo (meta.selectedModifierInfoIdx,
                                             {"POSITION", "ORIENTATION", "SCALE"},
                                             "Modifier info");

                                switch (meta.selectedModifierInfoIdx) {
                                    case 0: /* Position */
                                        createModifierInfoFields (&positionModifierInfo);
                                        break;
                                    case 1: /* Orientation */
                                        createModifierInfoFields (&orientationModifierInfo);
                                        break;
                                    case 2: /* Scale */
                                        createModifierInfoFields (&scaleModifierInfo);
                                        break;
                                }
                                break;
                            }
                            case 8:
                            {   /* Render component type */
                                auto renderComponent   = sceneObj->getComponent <RenderComponent> (selectedEntity);
                                auto& firstIndexIdx    = renderComponent->m_firstIndexIdx;
                                auto& indicesCount     = renderComponent->m_indicesCount;
                                auto& vertexOffset     = renderComponent->m_vertexOffset;
                                auto& firstInstanceIdx = renderComponent->m_firstInstanceIdx;
                                auto& instancesCount   = renderComponent->m_instancesCount;

                                ImGui::SeparatorText ("General");
                                ImGui::BeginDisabled (true);
                                createIntField       (reinterpret_cast <int&> (firstIndexIdx),    "First index idx");
                                createIntField       (reinterpret_cast <int&> (indicesCount),     "Indices count");
                                createIntField       (vertexOffset,                               "Vertex offset");
                                createIntField       (reinterpret_cast <int&> (firstInstanceIdx), "First instance idx");
                                createIntField       (reinterpret_cast <int&> (instancesCount),   "Instances count");
                                ImGui::EndDisabled();
                                break;
                            }
                            case 9:
                                /* Std no alpha tag component type */
                            case 10:
                                /* Wire tag component type */
                            case 11:
                                /* Sky box tag component type */
                            case 12:
                            {   /* Std alpha tag component type */
                                createThumbnail (meta.textureId, "No info");
                                break;
                            }
                        }
                    }
                );
            }

            ~SYComponentEditorView (void) {
                delete m_componentEditorViewInfo.resource.logObj;
            }
    };
}   // namespace SandBox