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
                    const char* formatSpecifier;
                    float dragSpeed;
                    uint32_t selectedModifierInfoIdx;
                    ImTextureID textureId;
                } meta;

                struct Style {
                    float tabButtonRounding;
                    ImVec2 imageSize;
                    ImVec2 tabButtonSize;
                    ImVec2 childWindowSpacing;
                    ImVec2 comboSpacing;
                    ImVec4 tabButtonInactiveColor;
                    ImVec4 tabButtonActiveColor;
                } style;

                struct Flag {
                    ImGuiColorEditFlags colorEditFlags;
                } flag;

                struct Resource {
                    Scene::SNImpl* sceneObj;
                    Log::LGImpl* logObj;
                } resource;
            } m_componentEditorViewInfo;

            void createCombo (const char* primaryLabel,
                              const std::vector <const char*> labels,
                              uint32_t& selectedLabelIdx) {

                if (ImGui::BeginCombo   (primaryLabel, labels[selectedLabelIdx], ImGuiComboFlags_None)) {
                    ImGui::PushStyleVar (ImGuiStyleVar_ItemSpacing, m_componentEditorViewInfo.style.comboSpacing);

                    for (size_t i = 0; i < labels.size(); i++) {
                        bool labelSelected   = selectedLabelIdx == i;

                        if (ImGui::Selectable (labels[i], labelSelected, ImGuiSelectableFlags_None))
                            selectedLabelIdx = static_cast <uint32_t> (i);
                        if (labelSelected)
                            ImGui::SetItemDefaultFocus();
                    }
                    ImGui::PopStyleVar();
                    ImGui::EndCombo();
                }
            }

            void createModifierInfoFields (ModifiersComponent::ModifierInfo* modifierInfo) {
                auto& meta               = m_componentEditorViewInfo.meta;
                auto& srcId              = modifierInfo->m_srcId;
                std::string modifierType = std::string (getModifierTypeString (modifierInfo->m_modifierType));
                auto& amplitude          = modifierInfo->m_amplitude;
                auto& frequency          = modifierInfo->m_frequency;
                auto& phaseShift         = modifierInfo->m_phaseShift;
                auto& verticalShift      = modifierInfo->m_verticalShift;

                ImGui::SeparatorText ("General");
                ImGui::InputText     ("Src id",        &srcId,           ImGuiInputTextFlags_None);
                ImGui::BeginDisabled (true);
                ImGui::InputText     ("Modifier type", &modifierType,    ImGuiInputTextFlags_ReadOnly);
                ImGui::EndDisabled();

                ImGui::SeparatorText ("Amplitude");
                ImGui::PushID        (0);
                ImGui::DragFloat     ("X",             &amplitude.x,     meta.dragSpeed,
                                      0.0f,            FLT_MAX,          meta.formatSpecifier,
                                      ImGuiSliderFlags_AlwaysClamp);
                ImGui::DragFloat     ("Y",             &amplitude.y,     meta.dragSpeed,
                                      0.0f,            FLT_MAX,          meta.formatSpecifier,
                                      ImGuiSliderFlags_AlwaysClamp);
                ImGui::DragFloat     ("Z",             &amplitude.z,     meta.dragSpeed,
                                      0.0f,            FLT_MAX,          meta.formatSpecifier,
                                      ImGuiSliderFlags_AlwaysClamp);
                ImGui::PopID();

                ImGui::SeparatorText ("Frequency");
                ImGui::PushID        (1);
                ImGui::DragFloat     ("X" ,            &frequency.x,     meta.dragSpeed,
                                      0.0f,            FLT_MAX,          meta.formatSpecifier,
                                      ImGuiSliderFlags_AlwaysClamp);
                ImGui::DragFloat     ("Y",             &frequency.y,     meta.dragSpeed,
                                      0.0f,            FLT_MAX,          meta.formatSpecifier,
                                      ImGuiSliderFlags_AlwaysClamp);
                ImGui::DragFloat     ("Z",             &frequency.z,     meta.dragSpeed,
                                      0.0f,            FLT_MAX,          meta.formatSpecifier,
                                      ImGuiSliderFlags_AlwaysClamp);
                ImGui::PopID();

                ImGui::SeparatorText ("Phase shift");
                ImGui::PushID        (2);
                ImGui::DragFloat     ("X" ,            &phaseShift.x,    meta.dragSpeed,
                                      -FLT_MAX,        FLT_MAX,          meta.formatSpecifier,
                                      ImGuiSliderFlags_AlwaysClamp);
                ImGui::DragFloat     ("Y",             &phaseShift.y,    meta.dragSpeed,
                                      -FLT_MAX,        FLT_MAX,          meta.formatSpecifier,
                                      ImGuiSliderFlags_AlwaysClamp);
                ImGui::DragFloat     ("Z",             &phaseShift.z,    meta.dragSpeed,
                                      -FLT_MAX,        FLT_MAX,          meta.formatSpecifier,
                                      ImGuiSliderFlags_AlwaysClamp);
                ImGui::PopID();

                ImGui::SeparatorText ("Vertical shift");
                ImGui::PushID        (3);
                ImGui::DragFloat     ("X" ,            &verticalShift.x, meta.dragSpeed,
                                      -FLT_MAX,        FLT_MAX,          meta.formatSpecifier,
                                      ImGuiSliderFlags_AlwaysClamp);
                ImGui::DragFloat     ("Y",             &verticalShift.y, meta.dragSpeed,
                                      -FLT_MAX,        FLT_MAX,          meta.formatSpecifier,
                                      ImGuiSliderFlags_AlwaysClamp);
                ImGui::DragFloat     ("Z",             &verticalShift.z, meta.dragSpeed,
                                      -FLT_MAX,        FLT_MAX,          meta.formatSpecifier,
                                      ImGuiSliderFlags_AlwaysClamp);
                ImGui::PopID();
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

            void initComponentEditorViewInfo (Scene::SNImpl* sceneObj,
                                              Collection::CNImpl* collectionObj) {

                auto& meta                                    = m_componentEditorViewInfo.meta;
                auto& style                                   = m_componentEditorViewInfo.style;
                auto& resource                                = m_componentEditorViewInfo.resource;

                meta.formatSpecifier                          = "%0.4f";
                meta.dragSpeed                                = 0.1f;
                meta.selectedModifierInfoIdx                  = 0;

                style.tabButtonRounding                       = 0.0f;
                style.imageSize                               = ImVec2 (200.0f, 200.0f);
                style.tabButtonSize                           = ImVec2 ( 48.0f,  40.0f);
                style.childWindowSpacing                      = ImVec2 (  0.0f, ImGui::GetStyle().ItemSpacing.y);
                style.comboSpacing                            = ImGui::GetStyle().FramePadding * 2.0f;
                style.tabButtonInactiveColor                  = ImGui::GetStyle().Colors[ImGuiCol_WindowBg];
                style.tabButtonActiveColor                    = ImGui::GetStyle().Colors[ImGuiCol_ChildBg];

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

                auto& meta           = m_componentEditorViewInfo.meta;
                auto& style          = m_componentEditorViewInfo.style;
                auto& colorEditFlags = m_componentEditorViewInfo.flag.colorEditFlags;
                auto& sceneObj       = m_componentEditorViewInfo.resource.sceneObj;
                auto entitySignature = sceneObj->getEntitySignature (selectedEntity);

                /* Remove horizontal item spacing between left child and right child */
                ImGui::PushStyleVar       (ImGuiStyleVar_ItemSpacing, style.childWindowSpacing);
                if (ImGui::Begin          (ICON_FA_PEN " Component editor", nullptr, ImGuiWindowFlags_None)) {
                    if (ImGui::BeginChild ("##LeftChild",
                                           ImVec2 (style.tabButtonSize.x, 0.0f),
                                           ImGuiChildFlags_None,
                                           ImGuiWindowFlags_NoBackground)) {

                        if (ImGui::BeginTable ("##Table", 1, ImGuiTableFlags_None)) {
                            for (auto const& [type, info]: g_componentTypeToLabelInfoMap) {
                                bool buttonClicked  = false;
                                bool buttonSelected = selectedComponentType == type;
                                if (!entitySignature[type])
                                    continue;

                                ImGui::TableNextRow           (ImGuiTableRowFlags_None);
                                ImGui::TableNextColumn();

                                ImGui::PushID                 (type);
                                ImGui::PushStyleVar           (ImGuiStyleVar_FrameRounding, style.tabButtonRounding);
                                if (buttonSelected)
                                    ImGui::PushStyleColor     (ImGuiCol_Button,             style.tabButtonActiveColor);
                                else
                                    ImGui::PushStyleColor     (ImGuiCol_Button,             style.tabButtonInactiveColor);
                                ImGui::PushStyleColor         (ImGuiCol_ButtonHovered,      style.tabButtonActiveColor);
                                ImGui::PushStyleColor         (ImGuiCol_ButtonActive,       style.tabButtonActiveColor);

                                buttonClicked = ImGui::Button (info.icon,                   style.tabButtonSize);
                                ImGui::PopStyleColor          (3);
                                ImGui::PopStyleVar();
                                ImGui::PopID();
                                ImGui::SetItemTooltip         ("%s", info.label);

                                if (buttonClicked)
                                    selectedComponentType = type;
                            }
                            ImGui::EndTable();
                        }
                    }
                    ImGui::EndChild();
                    ImGui::SameLine();

                    if (ImGui::BeginChild ("##RightChild",
                                           ImVec2 (0.0f, 0.0f),
                                           ImGuiChildFlags_AlwaysUseWindowPadding,
                                           ImGuiWindowFlags_None)) {

                        switch (selectedComponentType) {
                            case 0:
                            {   /* Meta component type */
                                auto metaComponent  = sceneObj->getComponent <MetaComponent> (selectedEntity);
                                auto& id            = metaComponent->m_id;
                                std::string tagType = std::string (getTagTypeString (metaComponent->m_tagType));

                                ImGui::SeparatorText ("General");
                                ImGui::InputText     ("Id",       &id,      ImGuiInputTextFlags_None);
                                ImGui::BeginDisabled (true);
                                ImGui::InputText     ("Tag type", &tagType, ImGuiInputTextFlags_ReadOnly);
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
                                ImGui::InputText     ("Load type",    &loadType,       ImGuiInputTextFlags_ReadOnly);
                                ImGui::EndDisabled();

                                ImGui::SeparatorText ("Path");
                                ImGui::BeginDisabled (true);
                                ImGui::InputText     ("Model file",   &modelFilePath,  ImGuiInputTextFlags_ReadOnly);
                                ImGui::InputText     ("Mtl file dir", &mtlFileDirPath, ImGuiInputTextFlags_ReadOnly);
                                ImGui::InputText     ("Image file",   &imageFilePath,  ImGuiInputTextFlags_ReadOnly);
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
                                ImGui::InputText     ("Light type",  &lightType,      ImGuiInputTextFlags_ReadOnly);
                                ImGui::EndDisabled();

                                ImGui::SeparatorText ("Color");
                                ImGui::ColorEdit3    ("Ambient",     glm::value_ptr   (ambient),  colorEditFlags);
                                ImGui::ColorEdit3    ("Diffuse",     glm::value_ptr   (diffuse),  colorEditFlags);
                                ImGui::ColorEdit3    ("Specular",    glm::value_ptr   (specular), colorEditFlags);

                                ImGui::SeparatorText ("Attenuation");
                                ImGui::DragFloat     ("Constant",    &constant,       meta.dragSpeed,
                                                      1.0f,          FLT_MAX,         meta.formatSpecifier,
                                                      ImGuiSliderFlags_AlwaysClamp);
                                /* Finer drag speed */
                                ImGui::DragFloat     ("Linear",      &linear,         meta.dragSpeed / 1000.0f,
                                                      0.0f,          FLT_MAX,         meta.formatSpecifier,
                                                      ImGuiSliderFlags_AlwaysClamp);
                                ImGui::DragFloat     ("Quadratic",   &quadratic,      meta.dragSpeed / 1000.0f,
                                                      0.0f,          FLT_MAX,         meta.formatSpecifier,
                                                      ImGuiSliderFlags_AlwaysClamp);

                                ImGui::SeparatorText ("Radius");
                                ImGui::BeginDisabled (lightType !=   "LIGHT_TYPE_SPOT");
                                ImGui::DragFloat     ("Inner",       &innerRadiusDeg, meta.dragSpeed,
                                                      0.0f,          180.0f,          meta.formatSpecifier,
                                                      ImGuiSliderFlags_AlwaysClamp);
                                ImGui::DragFloat     ("Outer",       &outerRadiusDeg, meta.dragSpeed,
                                                      0.0f,          180.0f,          meta.formatSpecifier,
                                                      ImGuiSliderFlags_AlwaysClamp);
                                ImGui::EndDisabled();

                                ImGui::SeparatorText ("Frustum");
                                ImGui::DragFloat     ("Near plane",  &nearPlane,      meta.dragSpeed,
                                                      0.0f,          FLT_MAX,         meta.formatSpecifier,
                                                      ImGuiSliderFlags_AlwaysClamp);
                                ImGui::DragFloat     ("Far plane",   &farPlane,       meta.dragSpeed,
                                                      0.0f,          FLT_MAX,         meta.formatSpecifier,
                                                      ImGuiSliderFlags_AlwaysClamp);
                                ImGui::DragFloat     ("Ortho scale", &orthoScale,     meta.dragSpeed,
                                                      0.0f,          FLT_MAX,         meta.formatSpecifier,
                                                      ImGuiSliderFlags_AlwaysClamp);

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

                                ImGui::Checkbox      ("Active",          &checkBoxSelected);

                                ImGui::SeparatorText ("General");
                                ImGui::BeginDisabled (true);
                                ImGui::InputText     ("Projection type", &projectionType,
                                                      ImGuiInputTextFlags_ReadOnly);
                                ImGui::EndDisabled();

                                ImGui::SeparatorText ("Frustum");
                                ImGui::DragFloat     ("Fov",             &fovDeg,     meta.dragSpeed,
                                                      0.0f,              FLT_MAX,     meta.formatSpecifier,
                                                      ImGuiSliderFlags_AlwaysClamp);
                                ImGui::DragFloat     ("Near plane",      &nearPlane,  meta.dragSpeed,
                                                      0.0f,              FLT_MAX,     meta.formatSpecifier,
                                                      ImGuiSliderFlags_AlwaysClamp);
                                ImGui::DragFloat     ("Far plane",       &farPlane,   meta.dragSpeed,
                                                      0.0f,              FLT_MAX,     meta.formatSpecifier,
                                                      ImGuiSliderFlags_AlwaysClamp);
                                ImGui::DragFloat     ("Ortho scale",     &orthoScale, meta.dragSpeed,
                                                      0.0f,              FLT_MAX,     meta.formatSpecifier,
                                                      ImGuiSliderFlags_AlwaysClamp);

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

                                ImGui::SeparatorText ("Position");
                                ImGui::PushID        (0);
                                ImGui::DragFloat     ("X" ,     &position.x,      meta.dragSpeed,
                                                      -FLT_MAX, FLT_MAX,          meta.formatSpecifier,
                                                      ImGuiSliderFlags_AlwaysClamp);
                                ImGui::DragFloat     ("Y",      &position.y,      meta.dragSpeed,
                                                      -FLT_MAX, FLT_MAX,          meta.formatSpecifier,
                                                      ImGuiSliderFlags_AlwaysClamp);
                                ImGui::DragFloat     ("Z",      &position.z,      meta.dragSpeed,
                                                      -FLT_MAX, FLT_MAX,          meta.formatSpecifier,
                                                      ImGuiSliderFlags_AlwaysClamp);
                                ImGui::PopID();

                                ImGui::SeparatorText ("Rotation");
                                ImGui::DragFloat     ("Pitch",  &finalRotation.x, meta.dragSpeed,
                                                      -180.0f,  180.0f,           meta.formatSpecifier,
                                                      ImGuiSliderFlags_AlwaysClamp);
                                ImGui::DragFloat     ("Yaw",    &finalRotation.y, meta.dragSpeed,
                                                      -180.0f,  180.0f,           meta.formatSpecifier,
                                                      ImGuiSliderFlags_AlwaysClamp);
                                ImGui::DragFloat     ("Roll",   &finalRotation.z, meta.dragSpeed,
                                                      -180.0f,  180.0f,           meta.formatSpecifier,
                                                      ImGuiSliderFlags_AlwaysClamp);

                                ImGui::SeparatorText ("Scale");
                                ImGui::PushID        (1);
                                ImGui::DragFloat     ("X",      &scale.x,         meta.dragSpeed,
                                                      0.0f,     FLT_MAX,          meta.formatSpecifier,
                                                      ImGuiSliderFlags_AlwaysClamp);
                                ImGui::DragFloat     ("Y",      &scale.y,         meta.dragSpeed,
                                                      0.0f,     FLT_MAX,          meta.formatSpecifier,
                                                      ImGuiSliderFlags_AlwaysClamp);
                                ImGui::DragFloat     ("Z",      &scale.z,         meta.dragSpeed,
                                                      0.0f,     FLT_MAX,          meta.formatSpecifier,
                                                      ImGuiSliderFlags_AlwaysClamp);
                                ImGui::PopID();

                                /* Compute delta */
                                deltaRotation = glm::radians (finalRotation - initialRotation);

                                if (deltaRotation.y != 0.0f)    transformComponent->addYaw   (deltaRotation.y);
                                if (deltaRotation.x != 0.0f)    transformComponent->addPitch (deltaRotation.x);
                                if (deltaRotation.z != 0.0f)    transformComponent->addRoll  (deltaRotation.z);
                                break;
                            }
                            case 5:
                            {   /* Texture idx offsets component type */
                                auto textureIdxOffsetsComponent = sceneObj->getComponent
                                                                  <TextureIdxOffsetsComponent> (selectedEntity);
                                auto& offsets                   = textureIdxOffsetsComponent->m_offsets;

                                ImGui::SeparatorText ("Offsets");
                                ImGui::InputInt      ("Diffuse",  &offsets[0], 1, 2, ImGuiInputTextFlags_None);
                                ImGui::InputInt      ("Specular", &offsets[1], 1, 2, ImGuiInputTextFlags_None);
                                ImGui::InputInt      ("Emission", &offsets[2], 1, 2, ImGuiInputTextFlags_None);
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

                                createCombo ("Modifier info",
                                             {"POSITION", "ORIENTATION", "SCALE"},
                                             meta.selectedModifierInfoIdx);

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
                                ImGui::InputInt      ("First index idx",    reinterpret_cast <int*> (&firstIndexIdx),
                                                      0, 0,
                                                      ImGuiInputTextFlags_ReadOnly);
                                ImGui::InputInt      ("Indices count",      reinterpret_cast <int*> (&indicesCount),
                                                      0, 0,
                                                      ImGuiInputTextFlags_ReadOnly);
                                ImGui::InputInt      ("Vertex offset",      &vertexOffset,
                                                      0, 0,
                                                      ImGuiInputTextFlags_ReadOnly);
                                ImGui::InputInt      ("First instance idx", reinterpret_cast <int*> (&firstInstanceIdx),
                                                      0, 0,
                                                      ImGuiInputTextFlags_ReadOnly);
                                ImGui::InputInt      ("Instances count",    reinterpret_cast <int*> (&instancesCount),
                                                      0, 0,
                                                      ImGuiInputTextFlags_ReadOnly);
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
                                float windowContentWidth = ImGui::GetWindowContentRegionMax().x -
                                                           ImGui::GetWindowContentRegionMin().x;
                                const char* text         = "No info";
                                float textWidth          = ImGui::CalcTextSize (text).x;

                                /* Center align image and text */
                                ImGui::SetCursorPosX ((windowContentWidth - style.imageSize.x) * 0.5f);
                                ImGui::Image         (meta.textureId, style.imageSize);

                                ImGui::SetCursorPosX ((windowContentWidth - textWidth) * 0.5f);
                                ImGui::Text          ("%s", text);
                                break;
                            }
                        }
                    }
                    ImGui::EndChild();
                }
                ImGui::PopStyleVar();
                ImGui::End();
            }

            ~SYComponentEditorView (void) {
                delete m_componentEditorViewInfo.resource.logObj;
            }
    };
}   // namespace SandBox