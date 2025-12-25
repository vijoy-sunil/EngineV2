#pragma once
#include "../Backend/Common.h"
#include "../Backend/Scene/SNImpl.h"
#include "../Backend/Collection/CNImpl.h"
#include "../Backend/Renderer/VKWindow.h"
#include "../Backend/Renderer/VKLogDevice.h"
#include "../Backend/Renderer/VKRenderer.h"
#include "../Backend/Renderer/VKGui.h"
#include "System/Batching/SYStdMeshInstanceBatching.h"
#include "System/Batching/SYWireMeshInstanceBatching.h"
#include "System/Batching/SYLightInstanceBatching.h"
#include "System/Controller/SYCameraController.h"
#include "System/Controller/SYDataModifier.h"
#include "System/Gui/SYSceneView.h"
#include "System/Gui/SYEntityCollectionView.h"
#include "System/Gui/SYComponentEditorView.h"
#include "System/Gui/SYConfigView.h"
#include "System/Rendering/SYShadowRendering.h"
#include "System/Rendering/SYShadowCubeRendering.h"
#include "System/Rendering/SYGDefaultRendering.h"
#include "System/Rendering/SYLightRendering.h"
#include "System/Rendering/SYWireRendering.h"
#include "System/Rendering/SYSkyBoxRendering.h"
#include "System/Rendering/SYFDefaultRendering.h"
#include "System/Rendering/SYDebugRendering.h"
#include "System/Rendering/SYGuiRendering.h"
#include "SBTexturePool.h"
#include "SBTimeMgr.h"
#include "../Backend/Scene/SNType.h"
#include "System/SYConfig.h"
#include "SBComponentType.h"
#include "SBRendererType.h"

namespace SandBox {
    class SBImpl {
        private:
            struct SandBoxInfo {
                struct Meta {
                    VkExtent2D shadowImageExtent;
                    VkExtent2D geometryImageExtent;

                    Scene::Entity skyBoxEntity;
                    Scene::Entity activeCameraEntity;
                    std::map <Scene::Entity, std::vector <Scene::Entity>> parentEntityToChildrenMap;
                } meta;

                struct Resource {
                    Scene::SNImpl* sceneObj;
                    Collection::CNImpl* collectionObj;
                    SBTexturePool* stdTexturePoolObj;
                    SBTexturePool* skyBoxTexturePoolObj;
                    SBTimeMgr* timeMgrObj;
                } resource;
            } m_sandBoxInfo;

            void configScene           (void);
            void configRendererCore    (void);
            void configRendererSPass   (void);      /* Shadow   (S) pass */
            void configRendererGPass   (void);      /* Geometry (G) pass */
            void configRendererFPass   (void);      /* Forward  (F) pass */
            void configRendererGuiPass (void);      /* Gui          pass */
            void configRendererOps     (void);
            void destroyRenderer       (void);

        public:
            SBImpl (void) {
                m_sandBoxInfo = {};

                m_sandBoxInfo.resource.sceneObj             = new Scene::SNImpl();
                m_sandBoxInfo.resource.sceneObj->initSceneInfo();
                m_sandBoxInfo.resource.collectionObj        = new Collection::CNImpl();
                m_sandBoxInfo.resource.collectionObj->initCollectionInfo();
                m_sandBoxInfo.resource.stdTexturePoolObj    = new SBTexturePool();
                m_sandBoxInfo.resource.stdTexturePoolObj->initTexturePoolInfo();
                m_sandBoxInfo.resource.skyBoxTexturePoolObj = new SBTexturePool();
                m_sandBoxInfo.resource.skyBoxTexturePoolObj->initTexturePoolInfo();
                m_sandBoxInfo.resource.timeMgrObj           = new SBTimeMgr();
                m_sandBoxInfo.resource.timeMgrObj->initTimeMgrInfo();

                /* Add default textures */
                m_sandBoxInfo.resource.stdTexturePoolObj->addTexture ("Asset/Texture/[D]_Simple_#FF00FF.png");  /* #0 */
                m_sandBoxInfo.resource.stdTexturePoolObj->addTexture ("Asset/Texture/[S]_Simple_#000000.png");  /* #1 */
                m_sandBoxInfo.resource.stdTexturePoolObj->addTexture ("Asset/Texture/[D]_Gui_No_Info.png");     /* #2 */
                /* Add sky box textures. The textures that make up the sky box are laid out in the below pattern. If you
                 * fold the 6 sides into a cube you'd get the completely textured cube that simulates a large landscape
                 *                              +-----------+
                 *                              |           |
                 *                              |     PY    |
                 *                              |           |
                 *                  +-----------+-----------+-----------+-----------+
                 *                  |           |           |           |           |
                 *                  |     NX    |     PZ    |     PX    |     NZ    |
                 *                  |           |           |           |           |
                 *                  +-----------+-----------+-----------+-----------+
                 *                              |           |
                 *                              |     NY    |
                 *                              |           |
                 *                              +-----------+
                */
                m_sandBoxInfo.resource.skyBoxTexturePoolObj->addTexture ("Asset/Texture/[D]_Sky_Box_PX.png");
                m_sandBoxInfo.resource.skyBoxTexturePoolObj->addTexture ("Asset/Texture/[D]_Sky_Box_NX.png");
                m_sandBoxInfo.resource.skyBoxTexturePoolObj->addTexture ("Asset/Texture/[D]_Sky_Box_PY.png");
                m_sandBoxInfo.resource.skyBoxTexturePoolObj->addTexture ("Asset/Texture/[D]_Sky_Box_NY.png");
                m_sandBoxInfo.resource.skyBoxTexturePoolObj->addTexture ("Asset/Texture/[D]_Sky_Box_PZ.png");
                m_sandBoxInfo.resource.skyBoxTexturePoolObj->addTexture ("Asset/Texture/[D]_Sky_Box_NZ.png");
            }

            void initSandBoxInfo (void) {
                auto& meta               = m_sandBoxInfo.meta;
                auto& resource           = m_sandBoxInfo.resource;
                /* Note that, larger the resolution of the shadow image, the higher the quality of shadows. But of course
                 * this comes with an additional computing cost, so you need to balance quality and performance for your
                 * particular target
                */
                meta.shadowImageExtent   = {1024, 1024};
                meta.geometryImageExtent = {2200, 1760};
                /* Configs */
                configScene();
                configRendererCore();
                configRendererSPass();
                configRendererGPass();
                configRendererFPass();
                configRendererGuiPass();
                configRendererOps();
                /* Reports */
                resource.sceneObj->generateReport();
                resource.collectionObj->generateReport();
                resource.stdTexturePoolObj->generateReport();
                resource.skyBoxTexturePoolObj->generateReport();
            }

            void runSandBox (void) {
                auto& meta                       = m_sandBoxInfo.meta;
                auto& resource                   = m_sandBoxInfo.resource;
                auto& shadow                     = g_systemConfig.shadow;

                auto stdMeshInstanceBatchingObj  = resource.sceneObj->getSystem <SYStdMeshInstanceBatching>();
                auto wireMeshInstanceBatchingObj = resource.sceneObj->getSystem <SYWireMeshInstanceBatching>();
                auto lightInstanceBatchingObj    = resource.sceneObj->getSystem <SYLightInstanceBatching>();
                auto cameraControllerObj         = resource.sceneObj->getSystem <SYCameraController>();
                auto dataModifierObj             = resource.sceneObj->getSystem <SYDataModifier>();
                auto sceneViewObj                = resource.sceneObj->getSystem <SYSceneView>();
                auto entityCollectionViewObj     = resource.sceneObj->getSystem <SYEntityCollectionView>();
                auto componentEditorViewObj      = resource.sceneObj->getSystem <SYComponentEditorView>();
                auto configViewObj               = resource.sceneObj->getSystem <SYConfigView>();
                auto shadowRenderingObj          = resource.sceneObj->getSystem <SYShadowRendering>();
                auto shadowCubeRenderingObj      = resource.sceneObj->getSystem <SYShadowCubeRendering>();
                auto gDefaultRenderingObj        = resource.sceneObj->getSystem <SYGDefaultRendering>();
                auto lightRenderingObj           = resource.sceneObj->getSystem <SYLightRendering>();
                auto wireRenderingObj            = resource.sceneObj->getSystem <SYWireRendering>();
                auto skyBoxRenderingObj          = resource.sceneObj->getSystem <SYSkyBoxRendering>();
                auto fDefaultRenderingObj        = resource.sceneObj->getSystem <SYFDefaultRendering>();
                auto debugRenderingObj           = resource.sceneObj->getSystem <SYDebugRendering>();
                auto guiRenderingObj             = resource.sceneObj->getSystem <SYGuiRendering>();

                auto windowObj                   = resource.collectionObj->getCollectionTypeInstance
                                                   <Renderer::VKWindow>    ("CORE");
                auto logDeviceObj                = resource.collectionObj->getCollectionTypeInstance
                                                   <Renderer::VKLogDevice> ("CORE");
                auto rendererObj                 = resource.collectionObj->getCollectionTypeInstance
                                                   <Renderer::VKRenderer>  ("DRAW_OPS");
                auto guiObj                      = resource.collectionObj->getCollectionTypeInstance
                                                   <Renderer::VKGui>       ("DRAW_OPS");

                auto activeLights                = lightInstanceBatchingObj->getBatchedActiveLights();
                auto lightTypeOffsets            = lightInstanceBatchingObj->getLightTypeOffsets();
                uint32_t otherLightsCount        = lightTypeOffsets->pointLightsOffset;
                uint32_t pointLightsCount        = lightTypeOffsets->lightsCount - lightTypeOffsets->pointLightsOffset;

                /* Un-batched buffer data */
                MeshInstanceUBO skyBoxMeshInstance;
                ShadowConfigUBO shadowConfig;
                ActiveCameraPC  activeCamera;

                /* Some systems need to be initialized post-renderer-config */
                cameraControllerObj->initCameraControllerInfo         (
                    resource.sceneObj,
                    resource.collectionObj,
                    resource.timeMgrObj
                );
                sceneViewObj->initSceneViewInfo                       (
                    resource.sceneObj,
                    resource.collectionObj,
                    resource.timeMgrObj
                );
                entityCollectionViewObj->initEntityCollectionViewInfo (
                    meta.activeCameraEntity,                                /* Default selected entity */
                    resource.sceneObj
                );
                componentEditorViewObj->initComponentEditorViewInfo   (
                    resource.sceneObj,
                    resource.collectionObj
                );
                configViewObj->initConfigViewInfo                     (
                    resource.collectionObj,
                    resource.stdTexturePoolObj
                );
                shadowRenderingObj->initShadowRenderingInfo           (
                    static_cast <uint32_t> (activeLights.size()),           /* Custom frame buffers count */
                    resource.sceneObj,
                    resource.collectionObj
                );
                shadowCubeRenderingObj->initShadowCubeRenderingInfo   (
                    static_cast <uint32_t> (activeLights.size()),           /* Custom frame buffers count */
                    resource.sceneObj,
                    resource.collectionObj
                );
                gDefaultRenderingObj->initGDefaultRenderingInfo       (
                    resource.sceneObj,
                    resource.collectionObj
                );
                lightRenderingObj->initLightRenderingInfo             (
                    resource.collectionObj
                );
                wireRenderingObj->initWireRenderingInfo               (
                    resource.sceneObj,
                    resource.collectionObj
                );
                skyBoxRenderingObj->initSkyBoxRenderingInfo           (
                    resource.sceneObj,
                    resource.collectionObj
                );
                fDefaultRenderingObj->initFDefaultRenderingInfo       (
                    resource.sceneObj,
                    resource.collectionObj
                );
                debugRenderingObj->initDebugRenderingInfo             (
                    resource.collectionObj
                );
                guiRenderingObj->initGuiRenderingInfo                 (
                    resource.collectionObj
                );

                while (!glfwWindowShouldClose (windowObj->getWindow())) {
                    glfwPollEvents();
                    resource.timeMgrObj->beginProfile ("FRAME_RENDER");

                    /* Data update */
                    {   /* Window events */
                        resource.collectionObj->updateCollectionType <Renderer::VKWindow>();
                        /* Update geometry image extent and call the resize binding before cmd buffer recording starts */
                        sceneViewObj->handleWindowResize (&meta.geometryImageExtent);
                    }
                    {   /* Controller updates */
                        cameraControllerObj->update (meta.activeCameraEntity);
                        dataModifierObj->update     (
                            meta.activeCameraEntity,
                            meta.geometryImageExtent.width / static_cast <float> (meta.geometryImageExtent.height)
                        );
                    }
                    {   /* Batched updates */
                        stdMeshInstanceBatchingObj->update();
                        wireMeshInstanceBatchingObj->update();
                        lightInstanceBatchingObj->update (
                            meta.shadowImageExtent.width / static_cast <float> (meta.shadowImageExtent.height)
                        );
                    }
                    {   /* Un-batched updates */
                        auto cameraComponent           = resource.sceneObj->getComponent
                                                         <CameraComponent>    (meta.activeCameraEntity);
                        auto skyBoxTransformComponent  = resource.sceneObj->getComponent
                                                         <TransformComponent> (meta.skyBoxEntity);
                        auto cameraTransformComponent  = resource.sceneObj->getComponent
                                                         <TransformComponent> (meta.activeCameraEntity);

                        /* Sky box */
                        skyBoxMeshInstance.modelMatrix = skyBoxTransformComponent->createModelMatrix();
                        /* Shadow config */
                        shadowConfig.minShadowFactor   = shadow.minShadowFactor;
                        shadowConfig.minDepthBias      = shadow.minDepthBias;
                        shadowConfig.maxDepthBias      = shadow.maxDepthBias;
                        /* Active camera */
                        activeCamera.position          = cameraTransformComponent->m_position;
                        activeCamera.viewMatrix        = glm::inverse (
                            cameraTransformComponent->createModelMatrix (false)
                        );
                        activeCamera.projectionMatrix  = cameraComponent->createProjectionMatrix (
                            meta.geometryImageExtent.width / static_cast <float> (meta.geometryImageExtent.height)
                        );
                    }
                    /* Frame update */
                    if (rendererObj->beginFrame()) {
                        {   /* S pass */
                            uint32_t activeLightIdx = 0;

                            for (uint32_t i = 0; i < otherLightsCount; i++) {
                                shadowRenderingObj->update (
                                    meta.shadowImageExtent,
                                    activeLightIdx,
                                    stdMeshInstanceBatchingObj->getBatchedMeshInstancesLite (TAG_TYPE_STD_NO_ALPHA).data(),
                                    &lightInstanceBatchingObj->getBatchedActiveLights()[activeLightIdx]
                                );
                                ++activeLightIdx;
                            }

                            for (uint32_t i = 0; i < pointLightsCount; i++) {
                            for (uint32_t cubeFaceIdx = 0; cubeFaceIdx < 6; cubeFaceIdx++) {
                                shadowCubeRenderingObj->update (
                                    meta.shadowImageExtent,
                                    activeLightIdx,
                                    stdMeshInstanceBatchingObj->getBatchedMeshInstancesLite (TAG_TYPE_STD_NO_ALPHA).data(),
                                    &lightInstanceBatchingObj->getBatchedActiveLights()[activeLightIdx]
                                );
                                ++activeLightIdx;
                            }
                            }
                        }
                        {   /* G pass */
                            gDefaultRenderingObj->update (
                                meta.geometryImageExtent,
                                stdMeshInstanceBatchingObj->getBatchedMeshInstances (TAG_TYPE_STD_NO_ALPHA).data(),
                                &activeCamera
                            );
                        }
                        {   /* F pass */
                            lightRenderingObj->update    (
                                meta.geometryImageExtent,
                                lightInstanceBatchingObj->getBatchedLightInstances().data(),
                                &shadowConfig,
                                lightTypeOffsets,
                                &activeCamera
                            );
                            wireRenderingObj->update     (
                                wireMeshInstanceBatchingObj->getBatchedMeshInstances().data(),
                                &activeCamera
                            );
                            skyBoxRenderingObj->update   (
                                &skyBoxMeshInstance,
                                &activeCamera
                            );
                            fDefaultRenderingObj->update (
                                stdMeshInstanceBatchingObj->getBatchedMeshInstances (TAG_TYPE_STD_ALPHA).data(),
                                &activeCamera
                            );
                            debugRenderingObj->update();
                        }
                        {   /* Gui pass */
                            guiObj->beginFrame();
                            {
                                sceneViewObj->update            (
                                    entityCollectionViewObj->getSelectedEntity(),
                                    meta.geometryImageExtent,
                                    2.0f,
                                    activeCamera
                                );
                                entityCollectionViewObj->update (
                                    meta.parentEntityToChildrenMap
                                );
                                componentEditorViewObj->update  (
                                    entityCollectionViewObj->getSelectedEntity(),
                                    meta.activeCameraEntity,
                                    entityCollectionViewObj->getSelectedComponentType()
                                );
                                configViewObj->update();
                            }
                            guiObj->endFrame();
                            guiRenderingObj->update();
                        }
                        rendererObj->endFrame();
                    }
                    resource.timeMgrObj->endProfile ("FRAME_RENDER");
                }
                /* Remember that all of the operations in the above render method are asynchronous. That means that when
                 * we exit the render loop, drawing and presentation operations may still be going on. Cleaning up the
                 * resources while that is happening is a bad idea. To fix that problem, we should wait for the logical
                 * device to finish operations before exiting the loop and destroying the window
                */
                vkDeviceWaitIdle (*logDeviceObj->getLogDevice());
            }

            void destroySandBox (void) {
                auto& resource = m_sandBoxInfo.resource;
                /* Configs */
                destroyRenderer();
                /* Reports */
                resource.sceneObj->generateReport();
                resource.collectionObj->generateReport();
                resource.stdTexturePoolObj->generateReport();
                resource.skyBoxTexturePoolObj->generateReport();
            }

            ~SBImpl (void) {
                auto& resource = m_sandBoxInfo.resource;
                delete resource.timeMgrObj;
                delete resource.skyBoxTexturePoolObj;
                delete resource.stdTexturePoolObj;
                delete resource.collectionObj;
                delete resource.sceneObj;
            }
    };
}   // namespace SandBox