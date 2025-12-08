#pragma once
#include "../../../Backend/Common.h"
#include "../../../Backend/Scene/SNSystemBase.h"
#include "../../../Backend/Scene/SNImpl.h"
#include "../../../Backend/Collection/CNImpl.h"
#include "../../../Backend/Log/LGImpl.h"
#include "../../../Backend/Renderer/VKWindow.h"
#include "../../../Backend/Renderer/VKImage.h"
#include "../../../Backend/Renderer/VKSampler.h"
#include "../../../Backend/Renderer/VKGui.h"
#include "../../SBTimeMgr.h"
#include "../../../Backend/Scene/SNType.h"
#include "../Controller/SYControllerHelper.h"
#include "../SYConfig.h"
#include "../../SBComponentType.h"
#include "../../SBRendererType.h"

namespace SandBox {
    class SYSceneView: public Scene::SNSystemBase {
        private:
            struct ScrollingBuffer {
                std::vector <ImVec2> m_buffer = {};
                /* Fps and plot history time will determine the max buffer size, 60fps * 10s = 600 frames */
                size_t m_maxSize              = 1000;
                size_t m_offset               = 0;
                float m_average               = 0.0f;

                void addPoint (const float x, const float y) {
                    if (m_buffer.size() < m_maxSize) {
                        m_buffer.push_back (ImVec2 (x, y));
                        m_average = ((m_average * (m_buffer.size() - 1)) + y) / m_buffer.size();
                    }
                    else {
                        float previousY    = m_buffer[m_offset].y;
                        m_buffer[m_offset] = ImVec2 (x, y);
                        m_offset           = (m_offset + 1) % m_maxSize;
                        m_average         += (y - previousY) / m_maxSize;
                    }
                }
            };

            struct SceneViewInfo {
                struct Meta {
                    float plotHistoryTime;
                    float minFpsPlotAxis;
                    float maxFpsPlotAxis;
                    ScrollingBuffer fpsBuffer;

                    ImGuizmo::OPERATION gizmoOperation;
                    glm::vec3 gizmoSnap;
                    ImTextureID textureId;
                } meta;

                struct State {
                    e_keyState gizmoOperationCycle;
                    e_keyState gizmoSnapToggle;
                    bool gizmoSnapDisabled;
                } state;

                struct Style {
                    float plotWindowAlpha;
                    ImVec2 sceneWindowPadding;
                    ImVec2 plotWindowPadding;
                    ImVec2 plotSize;
                } style;

                struct Flag {
                    ImGuiWindowFlags sceneWindowFlags;
                    ImGuiWindowFlags plotWindowFlags;
                    ImPlotFlags plotFlags;
                    ImPlotAxisFlags plotAxisFlags;
                } flag;

                struct Resource {
                    Scene::SNImpl* sceneObj;
                    Log::LGImpl* logObj;
                    Renderer::VKWindow* windowObj;
                    SBTimeMgr* timeMgrObj;
                } resource;
            } m_sceneViewInfo;

            void updateGizmoOperation (void) {
                auto& meta = m_sceneViewInfo.meta;
                auto& snap = g_systemConfig.gizmo.snap;

                if (meta.gizmoOperation      == ImGuizmo::OPERATION::TRANSLATE) {
                    meta.gizmoOperation       = ImGuizmo::OPERATION::ROTATE;
                    meta.gizmoSnap            = {snap.rotation, 0.0f, 0.0f};
                }
                else if (meta.gizmoOperation == ImGuizmo::OPERATION::ROTATE) {
                    meta.gizmoOperation       = ImGuizmo::OPERATION::SCALE;
                    meta.gizmoSnap            = {snap.scale, 0.0f, 0.0f};
                }
                else if (meta.gizmoOperation == ImGuizmo::OPERATION::SCALE) {
                    meta.gizmoOperation       = ImGuizmo::OPERATION::TRANSLATE;
                    meta.gizmoSnap            = glm::vec3 (snap.position);
                }
            }

            void setGizmoBindings (void) {
                auto& windowObj = m_sceneViewInfo.resource.windowObj;
                windowObj->setKeyEventBinding (GLFW_KEY_G,
                    [this](void) {
                        auto& gizmoOperationCycle = m_sceneViewInfo.state.gizmoOperationCycle;
                        if (gizmoOperationCycle  == KEY_STATE_LOCKED)
                            gizmoOperationCycle   = KEY_STATE_UNLOCKED;
                    },
                    [this](void) {
                        auto& gizmoOperationCycle = m_sceneViewInfo.state.gizmoOperationCycle;
                        if (gizmoOperationCycle  == KEY_STATE_UNLOCKED) {
                            gizmoOperationCycle   = KEY_STATE_LOCKED;
                            updateGizmoOperation();
                        }
                    }
                );
                windowObj->setKeyEventBinding (GLFW_KEY_LEFT_SHIFT,
                    [this](void) {
                        auto& state                 = m_sceneViewInfo.state;
                        if (state.gizmoSnapToggle  == KEY_STATE_LOCKED) {
                            state.gizmoSnapToggle   = KEY_STATE_UNLOCKED;
                            state.gizmoSnapDisabled = false;
                        }
                    },
                    [this](void) {
                        auto& state                 = m_sceneViewInfo.state;
                        if (state.gizmoSnapToggle  == KEY_STATE_UNLOCKED) {
                            state.gizmoSnapToggle   = KEY_STATE_LOCKED;
                            state.gizmoSnapDisabled = true;
                        }
                    }
                );
            }

        public:
            SYSceneView (void) {
                m_sceneViewInfo = {};

                auto& logObj = m_sceneViewInfo.resource.logObj;
                logObj       = new Log::LGImpl();
                logObj->initLogInfo     ("Build/Log/SandBox",     __FILE__);
                logObj->updateLogConfig (Log::LEVEL_TYPE_INFO,    Log::SINK_TYPE_FILE);
                logObj->updateLogConfig (Log::LEVEL_TYPE_WARNING, Log::SINK_TYPE_CONSOLE | Log::SINK_TYPE_FILE);
                logObj->updateLogConfig (Log::LEVEL_TYPE_ERROR,   Log::SINK_TYPE_CONSOLE | Log::SINK_TYPE_FILE);
            }

            void initSceneViewInfo (Scene::SNImpl* sceneObj,
                                    Collection::CNImpl* collectionObj,
                                    SBTimeMgr* timeMgrObj) {

                auto& meta                = m_sceneViewInfo.meta;
                auto& state               = m_sceneViewInfo.state;
                auto& style               = m_sceneViewInfo.style;
                auto& flag                = m_sceneViewInfo.flag;
                auto& resource            = m_sceneViewInfo.resource;

                meta.plotHistoryTime      = 10.0f;
                meta.minFpsPlotAxis       = 30.0f;
                meta.maxFpsPlotAxis       = 90.0f;
                meta.fpsBuffer            = {};
                meta.gizmoOperation       = ImGuizmo::OPERATION::TRANSLATE;
                meta.gizmoSnap            = glm::vec3 (g_systemConfig.gizmo.snap.position);

                state.gizmoOperationCycle = KEY_STATE_LOCKED;
                state.gizmoSnapToggle     = KEY_STATE_LOCKED;
                state.gizmoSnapDisabled   = true;

                style.plotWindowAlpha     = 0.5f;
                style.sceneWindowPadding  = ImVec2 (  0.0f,  0.0f);
                style.plotWindowPadding   = ImVec2 (  0.0f,  0.0f);
                style.plotSize            = ImVec2 (200.0f, 60.0f);

                flag.sceneWindowFlags     = ImGuiWindowFlags_NoScrollbar       |
                                            ImGuiWindowFlags_NoScrollWithMouse;
                flag.plotWindowFlags      = ImGuiWindowFlags_NoTitleBar        |
                                            ImGuiWindowFlags_NoResize          |
                                            ImGuiWindowFlags_NoMove            |
                                            ImGuiWindowFlags_NoScrollbar       |
                                            ImGuiWindowFlags_NoScrollWithMouse |
                                            ImGuiWindowFlags_NoCollapse        |
                                            ImGuiWindowFlags_NoMouseInputs     |
                                            ImGuiWindowFlags_NoNavInputs       |
                                            ImGuiWindowFlags_NoNavFocus        |
                                            ImGuiWindowFlags_NoDocking;
                flag.plotFlags            = ImPlotFlags_NoTitle                |
                                            ImPlotFlags_NoMouseText            |
                                            ImPlotFlags_NoInputs               |
                                            ImPlotFlags_NoMenus                |
                                            ImPlotFlags_NoBoxSelect            |
                                            ImPlotFlags_NoFrame;
                flag.plotAxisFlags        = ImPlotAxisFlags_NoLabel            |
                                            ImPlotAxisFlags_NoTickMarks        |
                                            ImPlotAxisFlags_NoTickLabels       |
                                            ImPlotAxisFlags_NoMenus            |
                                            ImPlotAxisFlags_NoSideSwitch       |
                                            ImPlotAxisFlags_NoHighlight        |
                                            ImPlotAxisFlags_LockMin            |
                                            ImPlotAxisFlags_LockMax;

                if (sceneObj == nullptr || collectionObj == nullptr || timeMgrObj == nullptr) {
                    LOG_ERROR (resource.logObj) << NULL_DEPOBJ_MSG
                                                << std::endl;
                    throw std::runtime_error (NULL_DEPOBJ_MSG);
                }
                resource.sceneObj         = sceneObj;
                resource.windowObj        = collectionObj->getCollectionTypeInstance <Renderer::VKWindow>  (
                    "CORE"
                );
                auto imageObj             = collectionObj->getCollectionTypeInstance <Renderer::VKImage>   (
                    "F_LIGHT_COLOR"
                );
                auto samplerObj           = collectionObj->getCollectionTypeInstance <Renderer::VKSampler> (
                    "F_LIGHT_GBUFFER"
                );
                auto guiObj               = collectionObj->getCollectionTypeInstance <Renderer::VKGui>     (
                    "DRAW_OPS"
                );
                meta.textureId            = guiObj->addTexture (
                    *imageObj->getImageView(),
                    *samplerObj->getSampler(),
                    VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL
                );
                resource.timeMgrObj       = timeMgrObj;
                setGizmoBindings();
            }

            void update (const Scene::Entity selectedEntity,
                         const Scene::Entity activeCameraEntity,
                         const VkExtent2D extent,
                         const float devicePixelRatio,
                         const ActiveCameraPC activeCamera) {

                auto& meta                 = m_sceneViewInfo.meta;
                auto& style                = m_sceneViewInfo.style;
                auto& flag                 = m_sceneViewInfo.flag;
                auto& resource             = m_sceneViewInfo.resource;

                auto cameraComponent       = resource.sceneObj->getComponent <CameraComponent>    (activeCameraEntity);
                auto transformComponent    = resource.sceneObj->getComponent <TransformComponent> (selectedEntity);
                glm::mat4 projectionMatrix = activeCamera.projectionMatrix;
                glm::mat4 modelMatrix      = transformComponent->createModelMatrix();
                /* Note that, when integrating imguizmo with a vulkan renderer, the key step is to ensure the projection
                 * matrix provided to imguizmo aligns with its expected opengl-like NDC y-axis convention, even if the
                 * underlying rendering uses vulkan's inverted y-axis
                */
                projectionMatrix[1][1]    *= -1.0f;

                /* Add (x,y) point to buffer */
                float deltaTime            = resource.timeMgrObj->getDeltaTime   ("FRAME_RENDER");
                float elapsedTime          = resource.timeMgrObj->getElapsedTime ("FRAME_RENDER");
                float fps                  = deltaTime == 0.0f ? 0.0f: (1.0f / deltaTime);
                meta.fpsBuffer.addPoint (elapsedTime, fps);

                /* Construct legend label */
                char label[11];
                std::snprintf (label, sizeof (label), "FPS: %0.2f", meta.fpsBuffer.m_average);

                /* Set plot window position */
                float titleBarHeight       = ImGui::GetTextLineHeight() + (2.0f * ImGui::GetStyle().FramePadding.y);
                ImVec2 plotWindowPosition  = ImVec2 (ImGui::GetStyle().WindowPadding.x,
                                                     ImGui::GetStyle().WindowPadding.y + titleBarHeight);

                auto gizmoMode             = g_systemConfig.gizmo.localModeDisabled  ?
                                             ImGuizmo::MODE::WORLD: ImGuizmo::MODE::LOCAL;
                float* gizmoSnap           = m_sceneViewInfo.state.gizmoSnapDisabled ?
                                             nullptr:               glm::value_ptr (meta.gizmoSnap);

                ImGui::PushStyleVar (ImGuiStyleVar_WindowPadding, style.sceneWindowPadding);
                if (ImGui::Begin    (ICON_FA_EYE " Scene", nullptr, flag.sceneWindowFlags)) {
                    /* Compute image size */
                    ImVec2 imageSize       = ImVec2 (extent.width / devicePixelRatio, extent.height / devicePixelRatio);
                    ImGui::Image                    (meta.textureId, imageSize);

                    ImGui::SetNextWindowPos         (plotWindowPosition);
                    ImGui::SetNextWindowBgAlpha     (style.plotWindowAlpha);

                    ImGui::PushStyleVar             (ImGuiStyleVar_WindowPadding, style.plotWindowPadding);
                    if (ImGui::Begin                ("Plot", nullptr, flag.plotWindowFlags)) {
                        if (ImPlot::BeginPlot       ("FPS", style.plotSize, flag.plotFlags)) {

                            ImPlot::SetupAxes       (nullptr, nullptr, flag.plotAxisFlags, flag.plotAxisFlags);
                            ImPlot::SetupAxisLimits (ImAxis_X1,
                                                     static_cast <double> (elapsedTime - meta.plotHistoryTime),
                                                     static_cast <double> (elapsedTime),
                                                     ImGuiCond_Always);
                            ImPlot::SetupAxisLimits (ImAxis_Y1,
                                                     static_cast <double> (meta.minFpsPlotAxis),
                                                     static_cast <double> (meta.maxFpsPlotAxis),
                                                     ImGuiCond_Always);

                            ImPlot::PlotShaded      (label,
                                                     &meta.fpsBuffer.m_buffer[0].x,
                                                     &meta.fpsBuffer.m_buffer[0].y,
                                                     static_cast <int> (meta.fpsBuffer.m_buffer.size()),
                                                     -INFINITY,
                                                     ImPlotShadedFlags_None,
                                                     static_cast <int> (meta.fpsBuffer.m_offset),
                                                     static_cast <int> (2 * sizeof (float)));
                            ImPlot::EndPlot();
                        }
                    }
                    ImGui::PopStyleVar();
                    ImGui::End();

                    ImGuizmo::Enable                (selectedEntity != activeCameraEntity);
                    ImGuizmo::SetOrthographic       (cameraComponent->m_projectionType == PROJECTION_TYPE_ORTHOGRAPHIC);
                    ImGuizmo::SetDrawlist();
                    ImGuizmo::SetRect               (ImGui::GetWindowPos().x,
                                                     ImGui::GetWindowPos().y,
                                                     ImGui::GetWindowWidth(),
                                                     ImGui::GetWindowHeight());
                    ImGuizmo::Manipulate            (glm::value_ptr (activeCamera.viewMatrix),
                                                     glm::value_ptr (projectionMatrix),
                                                     meta.gizmoOperation,
                                                     gizmoMode,
                                                     glm::value_ptr (modelMatrix),
                                                     nullptr,
                                                     gizmoSnap);
                    if (ImGuizmo::IsUsing())
                        transformComponent->decomposeModelMatrix (modelMatrix);
                }
                ImGui::PopStyleVar();
                ImGui::End();
            }

            ~SYSceneView (void) {
                delete m_sceneViewInfo.resource.logObj;
            }
    };
}   // namespace SandBox