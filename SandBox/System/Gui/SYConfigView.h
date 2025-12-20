#pragma once
#include "../../../Backend/Common.h"
#include "../../../Backend/Scene/SNSystemBase.h"
#include "../../../Backend/Collection/CNImpl.h"
#include "../../../Backend/Log/LGImpl.h"
#include "../../../Backend/Renderer/VKImage.h"
#include "../../../Backend/Renderer/VKSampler.h"
#include "../../../Backend/Renderer/VKGui.h"
#include "../../SBTexturePool.h"
#include "SYGuiHelper.h"
#include "../SYConfig.h"

namespace SandBox {
    class SYConfigView: public Scene::SNSystemBase {
        private:
            struct ConfigViewInfo {
                struct Meta {
                    /* Note that, we are using `int` for texture idx for ImGui::InputInt compatibility */
                    int selectedTextureIdx;
                    uint32_t selectedConfigIdx;
                    std::map <uint32_t, LabelInfo> configIdxToLabelInfoMap;
                    std::vector <ImTextureID> textureIds;
                } meta;

                struct Resource {
                    Log::LGImpl* logObj;
                    SBTexturePool* texturePoolObj;
                } resource;
            } m_configViewInfo;

        public:
            SYConfigView (void) {
                m_configViewInfo = {};

                auto& logObj = m_configViewInfo.resource.logObj;
                logObj       = new Log::LGImpl();
                logObj->initLogInfo     ("Build/Log/SandBox",     __FILE__);
                logObj->updateLogConfig (Log::LEVEL_TYPE_INFO,    Log::SINK_TYPE_FILE);
                logObj->updateLogConfig (Log::LEVEL_TYPE_WARNING, Log::SINK_TYPE_CONSOLE | Log::SINK_TYPE_FILE);
                logObj->updateLogConfig (Log::LEVEL_TYPE_ERROR,   Log::SINK_TYPE_CONSOLE | Log::SINK_TYPE_FILE);
            }

            void initConfigViewInfo (Collection::CNImpl* collectionObj, SBTexturePool* texturePoolObj) {
                auto& meta                   = m_configViewInfo.meta;
                auto& resource               = m_configViewInfo.resource;

                meta.selectedTextureIdx      = 0;
                meta.selectedConfigIdx       = 0;
                meta.configIdxToLabelInfoMap = {
                    {0, {"Texture pool", ICON_FA_IMAGES,    ImVec4()}},
                    {1, {"Shadow",       ICON_FA_CLOUD_SUN, ImVec4()}},
                    {2, {"Camera",       ICON_FA_CAMERA,    ImVec4()}},
                    {3, {"Gizmo",        ICON_FA_ROBOT,     ImVec4()}}
                };

                if (collectionObj == nullptr || texturePoolObj == nullptr) {
                    LOG_ERROR (resource.logObj) << NULL_DEPOBJ_MSG
                                                << std::endl;
                    throw std::runtime_error (NULL_DEPOBJ_MSG);
                }
                resource.texturePoolObj      = texturePoolObj;
                auto samplerObj              = collectionObj->getCollectionTypeInstance <Renderer::VKSampler> (
                    "F_LIGHT_GBUFFER"
                );
                auto guiObj                  = collectionObj->getCollectionTypeInstance <Renderer::VKGui>     (
                    "DRAW_OPS"
                );
                auto texturePool             = resource.texturePoolObj->getTexturePool();

                for (auto const& [idx, info]: texturePool) {
                    auto imageObj            = collectionObj->getCollectionTypeInstance <Renderer::VKImage>   (
                        "G_DEFAULT_TEXTURE_" + std::to_string (idx)
                    );
                    meta.textureIds.push_back (
                        guiObj->addTexture (*imageObj->getImageView(),
                                            *samplerObj->getSampler(),
                                            VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL)
                    );
                }
            }

            void update (void) {
                createTabView (ICON_FA_GEAR " Config",
                    [this](void) {
                        auto& meta = m_configViewInfo.meta;
                        for (auto const& [idx, info]: meta.configIdxToLabelInfoMap) {
                            bool buttonSelected = meta.selectedConfigIdx == idx;

                            ImGui::TableNextRow (ImGuiTableRowFlags_None);
                            ImGui::TableNextColumn();

                            if (createTabButton (idx, info, buttonSelected))
                                meta.selectedConfigIdx = idx;
                        }
                    },
                    [this](void) {
                        auto& meta       = m_configViewInfo.meta;
                        auto texturePool = m_configViewInfo.resource.texturePoolObj->getTexturePool();

                        switch (meta.selectedConfigIdx) {
                            case 0:
                            {   /* Texture pool */
                                createIntField (meta.selectedTextureIdx, "Texture idx");

                                meta.selectedTextureIdx = std::clamp (
                                    meta.selectedTextureIdx,
                                    0,
                                    static_cast <int> (texturePool.size()) - 1
                                );
                                int width         = texturePool[meta.selectedTextureIdx].width;
                                int height        = texturePool[meta.selectedTextureIdx].height;
                                int channelsCount = texturePool[meta.selectedTextureIdx].channelsCount;

                                ImGui::SeparatorText ("Info");
                                ImGui::BeginDisabled (true);
                                createIntField       (width,         "Width");
                                createIntField       (height,        "Height");
                                createIntField       (channelsCount, "Channels count");
                                ImGui::EndDisabled();

                                ImGui::SeparatorText ("Preview");
                                createThumbnail      (meta.textureIds[meta.selectedTextureIdx]);
                                break;
                            }
                            case 1:
                            {   /* Shadow */
                                auto& shadow = g_systemConfig.shadow;
                                ImGui::SeparatorText ("Shadow factor");
                                ImGui::PushID        (0);
                                createFloatField     (shadow.minShadowFactor,         "Min");
                                ImGui::PopID();

                                ImGui::SeparatorText ("Dpeth bias (Other)");
                                createFloatField     (shadow.depthBiasConstantFactor, "Constant");
                                createFloatField     (shadow.depthBiasSlopeFactor,    "Slope");

                                ImGui::SeparatorText ("Dpeth bias (Point)");
                                ImGui::PushID        (1);
                                createFloatField     (shadow.minDepthBias,            "Min");
                                createFloatField     (shadow.maxDepthBias,            "Max");
                                ImGui::PopID();
                                break;
                            }
                            case 2:
                            {   /* Camera */
                                auto& fineSensitivity   = g_systemConfig.camera.fineSensitivity;
                                auto& coarseSensitivity = g_systemConfig.camera.coarseSensitivity;

                                createHelpMarker     ("Cycle senstivity type to use the updated values");
                                ImGui::SeparatorText ("Fine sensitivity");
                                ImGui::PushID        (0);
                                createFloatField     (fineSensitivity.cursor,      "Cursor");
                                createFloatField     (fineSensitivity.scroll,      "Scroll");
                                createFloatField     (fineSensitivity.movement,    "Movement");
                                createFloatField     (fineSensitivity.fov,         "Fov");
                                createFloatField     (fineSensitivity.deltaDamp,   "Delta damp");
                                ImGui::PopID();

                                ImGui::SeparatorText ("Coarse sensitivity");
                                ImGui::PushID        (1);
                                createFloatField     (coarseSensitivity.cursor,    "Cursor");
                                createFloatField     (coarseSensitivity.scroll,    "Scroll");
                                createFloatField     (coarseSensitivity.movement,  "Movement");
                                createFloatField     (coarseSensitivity.fov,       "Fov");
                                createFloatField     (coarseSensitivity.deltaDamp, "Delta damp");
                                ImGui::PopID();
                                break;
                            }
                            case 3:
                            {   /* Gizmo */
                                auto& gizmo = g_systemConfig.gizmo;
                                ImGui::Checkbox      ("World",             &gizmo.localModeDisabled);

                                ImGui::SeparatorText ("Snap");
                                createFloatField     (gizmo.snap.position, "Position");
                                createFloatField     (gizmo.snap.rotation, "Rotation");
                                createFloatField     (gizmo.snap.scale,    "Scale");
                                break;
                            }
                        }
                    }
                );
            }

            ~SYConfigView (void) {
                delete m_configViewInfo.resource.logObj;
            }
    };
}   // namespace SandBox