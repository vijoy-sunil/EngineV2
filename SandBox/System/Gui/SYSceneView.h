#pragma once
#include "../../../Backend/Common.h"
#include "../../../Backend/Scene/SNSystemBase.h"
#include "../../../Backend/Scene/SNImpl.h"
#include "../../../Backend/Collection/CNImpl.h"
#include "../../../Backend/Log/LGImpl.h"
#include "../../../Backend/Renderer/VKWindow.h"
#include "../../../Backend/Renderer/VKLogDevice.h"
#include "../../../Backend/Renderer/VKImage.h"
#include "../../../Backend/Renderer/VKSampler.h"
#include "../../../Backend/Renderer/VKFrameBuffer.h"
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
                    VkExtent2D sceneImageExtent;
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
                    bool firstFrameEvent;
                    bool sceneWindowResized;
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
                    /* Binding */
                    std::function <void (const VkExtent2D)> resizeBinding;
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

                meta.sceneImageExtent     = {};
                meta.plotHistoryTime      = 10.0f;
                meta.minFpsPlotAxis       = 30.0f;
                meta.maxFpsPlotAxis       = 90.0f;
                meta.fpsBuffer            = {};
                meta.gizmoOperation       = ImGuizmo::OPERATION::TRANSLATE;
                meta.gizmoSnap            = glm::vec3 (g_systemConfig.gizmo.snap.position);

                state.gizmoOperationCycle = KEY_STATE_LOCKED;
                state.gizmoSnapToggle     = KEY_STATE_LOCKED;
                state.firstFrameEvent     = true;
                state.sceneWindowResized  = false;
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
                                            ImGuiWindowFlags_NoSavedSettings   |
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
                /* Set resize binding */
                resource.resizeBinding    = [this, collectionObj](const VkExtent2D extent) {
                    auto& textureId       = m_sceneViewInfo.meta.textureId;
                    auto logDeviceObj     = collectionObj->getCollectionTypeInstance <Renderer::VKLogDevice>   (
                        "CORE"
                    );

                    vkDeviceWaitIdle (*logDeviceObj->getLogDevice());
                    /* Detach */
                    {   /* Texture id       [F_LIGHT_COLOR] */
                        auto guiObj       = collectionObj->getCollectionTypeInstance <Renderer::VKGui>         (
                            "DRAW_OPS"
                        );
                        guiObj->removeTexture (textureId);
                    }
                    {   /* Frame buffer     [F] */
                        auto bufferObj    = collectionObj->getCollectionTypeInstance <Renderer::VKFrameBuffer> (
                            "F"
                        );
                        bufferObj->onDetach();
                    }
                    {   /* Image            [F_LIGHT_COLOR] */
                        auto imageObj     = collectionObj->getCollectionTypeInstance <Renderer::VKImage>       (
                            "F_LIGHT_COLOR"
                        );
                        imageObj->onDetach();
                    }
                    {   /* Frame buffer     [G] */
                        auto bufferObj    = collectionObj->getCollectionTypeInstance <Renderer::VKFrameBuffer> (
                            "G"
                        );
                        bufferObj->onDetach();
                    }
                    {   /* Image            [G_DEFAULT_DEPTH] */
                        auto imageObj     = collectionObj->getCollectionTypeInstance <Renderer::VKImage>       (
                            "G_DEFAULT_DEPTH"
                        );
                        imageObj->onDetach();
                    }
                    {   /* Image            [G_DEFAULT_COLOR_2] */
                        auto imageObj     = collectionObj->getCollectionTypeInstance <Renderer::VKImage>       (
                            "G_DEFAULT_COLOR_2"
                        );
                        imageObj->onDetach();
                    }
                    {   /* Image            [G_DEFAULT_COLOR_1] */
                        auto imageObj     = collectionObj->getCollectionTypeInstance <Renderer::VKImage>       (
                            "G_DEFAULT_COLOR_1"
                        );
                        imageObj->onDetach();
                    }
                    {   /* Image            [G_DEFAULT_COLOR_0] */
                        auto imageObj     = collectionObj->getCollectionTypeInstance <Renderer::VKImage>       (
                            "G_DEFAULT_COLOR_0"
                        );
                        imageObj->onDetach();
                    }
                    {   /* Image            [G_DEFAULT_POSITION] */
                        auto imageObj     = collectionObj->getCollectionTypeInstance <Renderer::VKImage>       (
                            "G_DEFAULT_POSITION"
                        );
                        imageObj->onDetach();
                    }
                    {   /* Image            [G_DEFAULT_NORMAL] */
                        auto imageObj     = collectionObj->getCollectionTypeInstance <Renderer::VKImage>       (
                            "G_DEFAULT_NORMAL"
                        );
                        imageObj->onDetach();
                    }
                    /* Re-attach */
                    {   /* Image            [G_DEFAULT_NORMAL] */
                        auto imageObj     = collectionObj->getCollectionTypeInstance <Renderer::VKImage>       (
                            "G_DEFAULT_NORMAL"
                        );
                        imageObj->reAttach (extent);
                    }
                    {   /* Image            [G_DEFAULT_POSITION] */
                        auto imageObj     = collectionObj->getCollectionTypeInstance <Renderer::VKImage>       (
                            "G_DEFAULT_POSITION"
                        );
                        imageObj->reAttach (extent);
                    }
                    {   /* Image            [G_DEFAULT_COLOR_0] */
                        auto imageObj     = collectionObj->getCollectionTypeInstance <Renderer::VKImage>       (
                            "G_DEFAULT_COLOR_0"
                        );
                        imageObj->reAttach (extent);
                    }
                    {   /* Image            [G_DEFAULT_COLOR_1] */
                        auto imageObj     = collectionObj->getCollectionTypeInstance <Renderer::VKImage>       (
                            "G_DEFAULT_COLOR_1"
                        );
                        imageObj->reAttach (extent);
                    }
                    {   /* Image            [G_DEFAULT_COLOR_2] */
                        auto imageObj     = collectionObj->getCollectionTypeInstance <Renderer::VKImage>       (
                            "G_DEFAULT_COLOR_2"
                        );
                        imageObj->reAttach (extent);
                    }
                    {   /* Image            [G_DEFAULT_DEPTH] */
                        auto imageObj     = collectionObj->getCollectionTypeInstance <Renderer::VKImage>       (
                            "G_DEFAULT_DEPTH"
                        );
                        imageObj->reAttach (extent);
                    }
                    {   /* Frame buffer     [G] */
                        auto nmlImageObj  = collectionObj->getCollectionTypeInstance <Renderer::VKImage>       (
                            "G_DEFAULT_NORMAL"
                        );
                        auto posImageObj  = collectionObj->getCollectionTypeInstance <Renderer::VKImage>       (
                            "G_DEFAULT_POSITION"
                        );
                        auto col0ImageObj = collectionObj->getCollectionTypeInstance <Renderer::VKImage>       (
                            "G_DEFAULT_COLOR_0"
                        );
                        auto col1ImageObj = collectionObj->getCollectionTypeInstance <Renderer::VKImage>       (
                            "G_DEFAULT_COLOR_1"
                        );
                        auto col2ImageObj = collectionObj->getCollectionTypeInstance <Renderer::VKImage>       (
                            "G_DEFAULT_COLOR_2"
                        );
                        auto depImageObj  = collectionObj->getCollectionTypeInstance <Renderer::VKImage>       (
                            "G_DEFAULT_DEPTH"
                        );
                        auto bufferObj    = collectionObj->getCollectionTypeInstance <Renderer::VKFrameBuffer> (
                            "G"
                        );
                        bufferObj->reAttach (
                            *nmlImageObj->getImageExtent(),
                            {
                                *nmlImageObj->getImageView(),   /* Attachment idx 0 */
                                *posImageObj->getImageView(),   /* Attachment idx 1 */
                                *col0ImageObj->getImageView(),  /* Attachment idx 2 */
                                *col1ImageObj->getImageView(),  /* Attachment idx 3 */
                                *col2ImageObj->getImageView(),  /* Attachment idx 4 */
                                *depImageObj->getImageView()    /* Attachment idx 5 */
                            }
                        );
                    }
                    {   /* Image            [F_LIGHT_COLOR] */
                        auto imageObj     = collectionObj->getCollectionTypeInstance <Renderer::VKImage>       (
                            "F_LIGHT_COLOR"
                        );
                        imageObj->reAttach (extent);
                    }
                    {   /* Frame buffer     [F] */
                        auto colImageObj  = collectionObj->getCollectionTypeInstance <Renderer::VKImage>       (
                            "F_LIGHT_COLOR"
                        );
                        auto depImageObj  = collectionObj->getCollectionTypeInstance <Renderer::VKImage>       (
                            "G_DEFAULT_DEPTH"
                        );
                        auto bufferObj    = collectionObj->getCollectionTypeInstance <Renderer::VKFrameBuffer> (
                            "F"
                        );
                        bufferObj->reAttach (
                            *colImageObj->getImageExtent(),
                            {
                                *colImageObj->getImageView(),   /* Attachment idx 0 */
                                *depImageObj->getImageView()    /* Attachment idx 1 */
                            }
                        );
                    }
                    {   /* Texture id       [F_LIGHT_COLOR] */
                        auto imageObj     = collectionObj->getCollectionTypeInstance <Renderer::VKImage>       (
                            "F_LIGHT_COLOR"
                        );
                        auto samplerObj   = collectionObj->getCollectionTypeInstance <Renderer::VKSampler>     (
                            "F_LIGHT_GBUFFER"
                        );
                        auto guiObj       = collectionObj->getCollectionTypeInstance <Renderer::VKGui>         (
                            "DRAW_OPS"
                        );
                        textureId         = guiObj->addTexture (
                            *imageObj->getImageView(),
                            *samplerObj->getSampler(),
                            VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL
                        );
                    }
                };
                setGizmoBindings();
            }

            void handleWindowResize (VkExtent2D* extent) {
                auto& sceneWindowResized = m_sceneViewInfo.state.sceneWindowResized;
                auto& resizeBinding      = m_sceneViewInfo.resource.resizeBinding;

                if (sceneWindowResized) {
                    /* Update extent */
                    *extent              = m_sceneViewInfo.meta.sceneImageExtent;
                    if (resizeBinding != nullptr)
                        resizeBinding (*extent);
                    sceneWindowResized   = false;
                }
            }

            void update (const Scene::Entity selectedEntity,
                         const VkExtent2D extent,
                         const float devicePixelRatio,
                         const ActiveCameraPC activeCamera) {

                auto& meta                 = m_sceneViewInfo.meta;
                auto& state                = m_sceneViewInfo.state;
                auto& style                = m_sceneViewInfo.style;
                auto& flag                 = m_sceneViewInfo.flag;
                auto& resource             = m_sceneViewInfo.resource;

                auto transformComponent    = resource.sceneObj->getComponent <TransformComponent> (selectedEntity);
                glm::mat4 modelMatrix      = transformComponent->createModelMatrix();
                glm::mat4 projectionMatrix = activeCamera.projectionMatrix;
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

                auto gizmoMode             = g_systemConfig.gizmo.localModeDisabled ? ImGuizmo::MODE::WORLD:
                                                                                      ImGuizmo::MODE::LOCAL;
                float* gizmoSnap           = state.gizmoSnapDisabled                ? nullptr:
                                                                                      glm::value_ptr (meta.gizmoSnap);
                /* Save default window padding */
                ImVec2 windowPadding       = ImGui::GetStyle().WindowPadding;

                ImGui::PushStyleVar (ImGuiStyleVar_WindowPadding, style.sceneWindowPadding);
                if (ImGui::Begin    (ICON_FA_EYE " Scene", nullptr, flag.sceneWindowFlags)) {

                    ImVec2 cursorScreenPosition = ImGui::GetCursorScreenPos();
                    ImVec2 availableContentSize = ImGui::GetContentRegionAvail();
                    ImVec2 imageSize            = ImVec2 (extent.width  / devicePixelRatio,
                                                          extent.height / devicePixelRatio);
                    ImVec2 plotWindowPosition   = ImVec2 (cursorScreenPosition.x + windowPadding.x,
                                                          cursorScreenPosition.y + windowPadding.y);

                    {   /* Resize */
                        if (!ImGui::IsAnyItemActive() && !state.firstFrameEvent && (availableContentSize != imageSize)) {
                            LOG_WARNING (resource.logObj) << "Scene window resized"
                                                          << " "
                                                          << "[" << availableContentSize.x << "]"
                                                          << "[" << availableContentSize.y << "]"
                                                          << std::endl;
                            /* Save extent */
                            meta.sceneImageExtent    = {
                                static_cast <uint32_t> (availableContentSize.x * devicePixelRatio),
                                static_cast <uint32_t> (availableContentSize.y * devicePixelRatio)
                            };
                            state.sceneWindowResized = true;
                        }
                        /* The size of a window, particularly when docking is involved, isn't fully determined on its very
                         * first frame because it needs an initial pass to calculate its natural size based on its content
                         * and layout. The correct size is typically available starting from the second frame
                        */
                        state.firstFrameEvent = false;
                    }
                    {   /* Image */
                        ImGui::Image (meta.textureId, imageSize);
                    }
                    {   /* Plot */
                        ImGui::SetNextWindowPos         (plotWindowPosition);
                        ImGui::SetNextWindowBgAlpha     (style.plotWindowAlpha);

                        ImGui::PushStyleVar             (ImGuiStyleVar_WindowPadding, style.plotWindowPadding);
                        if (ImGui::BeginChild           ("##PlotChild",
                                                         style.plotSize,
                                                         ImGuiChildFlags_None,
                                                         flag.plotWindowFlags)) {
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
                        ImGui::EndChild();
                        ImGui::PopStyleVar();
                    }
                    {   /* Gizmo */
                        ImGuizmo::SetOrthographic (projectionMatrix[3][3] == 1.0f);
                        ImGuizmo::SetDrawlist();
                        ImGuizmo::SetRect         (cursorScreenPosition.x,
                                                   cursorScreenPosition.y,
                                                   imageSize.x,
                                                   imageSize.y);
                        ImGuizmo::Manipulate      (glm::value_ptr (activeCamera.viewMatrix),
                                                   glm::value_ptr (projectionMatrix),
                                                   meta.gizmoOperation,
                                                   gizmoMode,
                                                   glm::value_ptr (modelMatrix),
                                                   nullptr,
                                                   gizmoSnap);
                        if (ImGuizmo::IsUsing())
                            transformComponent->decomposeModelMatrix (modelMatrix);
                    }
                }
                ImGui::End();
                ImGui::PopStyleVar();
            }

            ~SYSceneView (void) {
                delete m_sceneViewInfo.resource.logObj;
            }
    };
}   // namespace SandBox