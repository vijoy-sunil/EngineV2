#include <json/single_include/nlohmann/json.hpp>
#include "../../Backend/Common.h"
#include "../../Backend/Scene/SNImpl.h"
#include "../System/Loading/SYMeshLoading.h"
#include "../System/Batching/SYMeshBatching.h"
#include "../System/Batching/SYStdMeshInstanceBatching.h"
#include "../System/Batching/SYWireMeshInstanceBatching.h"
#include "../System/Batching/SYLightInstanceBatching.h"
#include "../System/Controller/SYLightWireMeshScaling.h"
#include "../System/Controller/SYCameraWireMeshScaling.h"
#include "../System/Controller/SYCameraController.h"
#include "../System/Gui/SYSceneView.h"
#include "../System/Gui/SYEntityCollectionView.h"
#include "../System/Gui/SYComponentEditorView.h"
#include "../System/Gui/SYConfigView.h"
#include "../System/Rendering/SYShadowRendering.h"
#include "../System/Rendering/SYShadowCubeRendering.h"
#include "../System/Rendering/SYGDefaultRendering.h"
#include "../System/Rendering/SYLightRendering.h"
#include "../System/Rendering/SYWireRendering.h"
#include "../System/Rendering/SYSkyBoxRendering.h"
#include "../System/Rendering/SYFDefaultRendering.h"
#include "../System/Rendering/SYDebugRendering.h"
#include "../System/Rendering/SYGuiRendering.h"
#include "../SBImpl.h"
#include "../../Backend/Scene/SNType.h"
#include "../SBComponentType.h"
#include "../SBRendererType.h"

namespace SandBox {
    void SBImpl::configScene (void) {
        auto& meta     = m_sandBoxInfo.meta;
        auto& resource = m_sandBoxInfo.resource;
        auto& sceneObj = resource.sceneObj;

        /* Read and parse scene data file */
        std::ifstream file ("SandBox/Config/SBSceneData.json");
        if (!file.is_open())
            throw std::runtime_error ("Failed to open scene data file");

        auto sceneData = nlohmann::json::parse (file, nullptr, true, true);
        file.close();

        {   /* Register components */
            sceneObj->registerComponent <MetaComponent>();
            sceneObj->registerComponent <MeshComponent>();
            sceneObj->registerComponent <LightComponent>();
            sceneObj->registerComponent <CameraComponent>();
            sceneObj->registerComponent <TransformComponent>();
            sceneObj->registerComponent <TextureIdxOffsetsComponent>();
            sceneObj->registerComponent <ColorComponent>();
            sceneObj->registerComponent <RenderComponent>();
            sceneObj->registerComponent <StdNoAlphaTagComponent>();
            sceneObj->registerComponent <WireTagComponent>();
            sceneObj->registerComponent <SkyBoxTagComponent>();
            sceneObj->registerComponent <StdAlphaTagComponent>();
        }
        {   /* Register systems */
            auto meshLoadingObj              = sceneObj->registerSystem <SYMeshLoading>();
            auto meshBatchingObj             = sceneObj->registerSystem <SYMeshBatching>();
            auto stdMeshInstanceBatchingObj  = sceneObj->registerSystem <SYStdMeshInstanceBatching>();
            auto wireMeshInstanceBatchingObj = sceneObj->registerSystem <SYWireMeshInstanceBatching>();
            auto lightInstanceBatchingObj    = sceneObj->registerSystem <SYLightInstanceBatching>();
            auto lightWireMeshScalingObj     = sceneObj->registerSystem <SYLightWireMeshScaling>();
            auto cameraWireMeshScalingObj    = sceneObj->registerSystem <SYCameraWireMeshScaling>();
            auto cameraControllerObj         = sceneObj->registerSystem <SYCameraController>();
            auto sceneViewObj                = sceneObj->registerSystem <SYSceneView>();
            auto entityCollectionViewObj     = sceneObj->registerSystem <SYEntityCollectionView>();
            auto componentEditorViewObj      = sceneObj->registerSystem <SYComponentEditorView>();
            auto configViewObj               = sceneObj->registerSystem <SYConfigView>();
            auto shadowRenderingObj          = sceneObj->registerSystem <SYShadowRendering>();
            auto shadowCubeRenderingObj      = sceneObj->registerSystem <SYShadowCubeRendering>();
            auto gDefaultRenderingObj        = sceneObj->registerSystem <SYGDefaultRendering>();
            auto lightRenderingObj           = sceneObj->registerSystem <SYLightRendering>();
            auto wireRenderingObj            = sceneObj->registerSystem <SYWireRendering>();
            auto skyBoxRenderingObj          = sceneObj->registerSystem <SYSkyBoxRendering>();
            auto fDefaultRenderingObj        = sceneObj->registerSystem <SYFDefaultRendering>();
            auto debugRenderingObj           = sceneObj->registerSystem <SYDebugRendering>();
            auto guiRenderingObj             = sceneObj->registerSystem <SYGuiRendering>();

            /* Set system signature
             *                          +---+---+---+---+---+---+---+---+---+---+---+---+
             *                          | M | M | L | C | T | T | C | R | S | W | S | S |
             *                          | E | E | I | A | R | E | O | E | T | I | K | T |
             *                          | T | S | G | M | A | X | L | N | D | R | Y | D |
             *                          | A | H | H | E | N | T | O | D |   | E |   |   |
             *                          |   |   | T | R | S | U | R | E | N |   | B | A |
             *                          |   |   |   | A | F | R |   | R | O | T | O | L |
             *                          |   |   |   |   | O | E |   |   |   | A | X | P |
             *                          |   |   |   |   | R |   |   |   | A | G |   | H |
             *                          |   |   |   |   | M | I |   |   | L |   | T | A |
             *                          |   |   |   |   |   | D |   |   | P |   | A |   |
             *                          |   |   |   |   |   | X |   |   | H |   | G | T |
             *                          |   |   |   |   |   |   |   |   | A |   |   | A |
             *                          |   |   |   |   |   | O |   |   |   |   |   | G |
             *                          |   |   |   |   |   | F |   |   | T |   |   |   |
             *                          |   |   |   |   |   | F |   |   | A |   |   |   |
             *                          |   |   |   |   |   | S |   |   | G |   |   |   |
             *                          |   |   |   |   |   | E |   |   |   |   |   |   |
             *                          |   |   |   |   |   | T |   |   |   |   |   |   |
             *                          |   |   |   |   |   | S |   |   |   |   |   |   |
             *  +-----------------------+---+---+---+---+---+---+---+---+---+---+---+---+
             *  | Mesh                  |   |[o]|   |   |   |   |   |   |   |   |   |   |
             *  | loading               |   |   |   |   |   |   |   |   |   |   |   |   |
             *  +-----------------------+---+---+---+---+---+---+---+---+---+---+---+---+
             *  | Mesh                  |[o]|[o]|   |   |   |   |   |[o]|   |   |   |   |
             *  | batching              |   |   |   |   |   |   |   |   |   |   |   |   |
             *  +-----------------------+---+---+---+---+---+---+---+---+---+---+---+---+
             *  | Std mesh instance     |[o]|   |   |   |[o]|[o]|   |   |   |   |   |   |
             *  | batching              |   |   |   |   |   |   |   |   |   |   |   |   |
             *  +-----------------------+---+---+---+---+---+---+---+---+---+---+---+---+
             *  | Wire mesh instance    |   |   |   |   |[o]|   |[o]|   |   |   |   |   |
             *  | batching              |   |   |   |   |   |   |   |   |   |   |   |   |
             *  +-----------------------+---+---+---+---+---+---+---+---+---+---+---+---+
             *  | Light instance        |   |   |[o]|   |[o]|   |   |   |   |   |   |   |
             *  | batching              |   |   |   |   |   |   |   |   |   |   |   |   |
             *  +-----------------------+---+---+---+---+---+---+---+---+---+---+---+---+
             *  | Light wire mesh       |   |   |[o]|   |[o]|   |   |   |   |   |   |   |
             *  | scaling               |   |   |   |   |   |   |   |   |   |   |   |   |
             *  +-----------------------+---+---+---+---+---+---+---+---+---+---+---+---+
             *  | Camera wire mesh      |   |   |   |[o]|[o]|   |   |   |   |   |   |   |
             *  | scaling               |   |   |   |   |   |   |   |   |   |   |   |   |
             *  +-----------------------+---+---+---+---+---+---+---+---+---+---+---+---+
             *  | Camera                |   |   |   |[o]|[o]|   |   |   |   |   |   |   |
             *  | controller            |   |   |   |   |   |   |   |   |   |   |   |   |
             *  +-----------------------+---+---+---+---+---+---+---+---+---+---+---+---+
             *  | Scene                 |                                               |
             *  | view                  |                       ~                       |
             *  +-----------------------+---+---+---+---+---+---+---+---+---+---+---+---+
             *  | Entity collection     |[o]|   |   |   |   |   |   |   |   |   |   |   |
             *  | view                  |   |   |   |   |   |   |   |   |   |   |   |   |
             *  +-----------------------+---+---+---+---+---+---+---+---+---+---+---+---+
             *  | Component editor      |                                               |
             *  | view                  |                       ~                       |
             *  +-----------------------+-----------------------------------------------+
             *  | Config                |                                               |
             *  | view                  |                       ~                       |
             *  +-----------------------+---+---+---+---+---+---+---+---+---+---+---+---+
             *  | Shadow                |   |   |   |   |   |   |   |[o]|[o]|   |   |   |
             *  | rendering             |   |   |   |   |   |   |   |   |   |   |   |   |
             *  +-----------------------+---+---+---+---+---+---+---+---+---+---+---+---+
             *  | Shadow cube           |   |   |   |   |   |   |   |[o]|[o]|   |   |   |
             *  | rendering             |   |   |   |   |   |   |   |   |   |   |   |   |
             *  +-----------------------+---+---+---+---+---+---+---+---+---+---+---+---+
             *  | G default             |   |   |   |   |   |   |   |[o]|[o]|   |   |   |
             *  | rendering             |   |   |   |   |   |   |   |   |   |   |   |   |
             *  +-----------------------+---+---+---+---+---+---+---+---+---+---+---+---+
             *  | Light                 |                                               |
             *  | rendering             |                       ~                       |
             *  +-----------------------+---+---+---+---+---+---+---+---+---+---+---+---+
             *  | Wire                  |   |   |   |   |   |   |   |[o]|   |[o]|   |   |
             *  | rendering             |   |   |   |   |   |   |   |   |   |   |   |   |
             *  +-----------------------+---+---+---+---+---+---+---+---+---+---+---+---+
             *  | Sky box               |   |   |   |   |   |   |   |[o]|   |   |[o]|   |
             *  | rendering             |   |   |   |   |   |   |   |   |   |   |   |   |
             *  +-----------------------+---+---+---+---+---+---+---+---+---+---+---+---+
             *  | F default             |   |   |   |   |   |   |   |[o]|   |   |   |[o]|
             *  | rendering             |   |   |   |   |   |   |   |   |   |   |   |   |
             *  +-----------------------+---+---+---+---+---+---+---+---+---+---+---+---+
             *  | Debug                 |                                               |
             *  | rendering             |                       ~                       |
             *  +-----------------------+-----------------------------------------------+
             *  | Gui                   |                                               |
             *  | rendering             |                       ~                       |
             *  +-----------------------+-----------------------------------------------+
            */
            {   /* Mesh loading system */
                meshLoadingObj->initMeshLoadingInfo (sceneObj, resource.stdTexturePoolObj);

                Scene::Signature systemSignature;
                systemSignature.set (sceneObj->getComponentType <MeshComponent>());

                sceneObj->setSystemSignature <SYMeshLoading> (systemSignature);
            }
            {   /* Mesh batching system */
                meshBatchingObj->initMeshBatchingInfo (sceneObj);

                Scene::Signature systemSignature;
                systemSignature.set (sceneObj->getComponentType <MetaComponent>());
                systemSignature.set (sceneObj->getComponentType <MeshComponent>());
                systemSignature.set (sceneObj->getComponentType <RenderComponent>());

                sceneObj->setSystemSignature <SYMeshBatching> (systemSignature);
            }
            {   /* Std mesh instance batching system */
                stdMeshInstanceBatchingObj->initStdMeshInstanceBatchingInfo (sceneObj);

                Scene::Signature systemSignature;
                systemSignature.set (sceneObj->getComponentType <MetaComponent>());
                systemSignature.set (sceneObj->getComponentType <TransformComponent>());
                systemSignature.set (sceneObj->getComponentType <TextureIdxOffsetsComponent>());

                sceneObj->setSystemSignature <SYStdMeshInstanceBatching> (systemSignature);
            }
            {   /* Wire mesh instance batching system */
                wireMeshInstanceBatchingObj->initWireMeshInstanceBatchingInfo (sceneObj);

                Scene::Signature systemSignature;
                systemSignature.set (sceneObj->getComponentType <TransformComponent>());
                systemSignature.set (sceneObj->getComponentType <ColorComponent>());

                sceneObj->setSystemSignature <SYWireMeshInstanceBatching> (systemSignature);
            }
            {   /* Light instance batching system */
                lightInstanceBatchingObj->initLightInstanceBatchingInfo (sceneObj);

                Scene::Signature systemSignature;
                systemSignature.set (sceneObj->getComponentType <LightComponent>());
                systemSignature.set (sceneObj->getComponentType <TransformComponent>());

                sceneObj->setSystemSignature <SYLightInstanceBatching> (systemSignature);
            }
            {   /* Light wire mesh scaling system */
                lightWireMeshScalingObj->initLightWireMeshScalingInfo (sceneObj);

                Scene::Signature systemSignature;
                systemSignature.set (sceneObj->getComponentType <LightComponent>());
                systemSignature.set (sceneObj->getComponentType <TransformComponent>());

                sceneObj->setSystemSignature <SYLightWireMeshScaling> (systemSignature);
            }
            {   /* Camera wire mesh scaling system */
                cameraWireMeshScalingObj->initCameraWireMeshScalingInfo (sceneObj);

                Scene::Signature systemSignature;
                systemSignature.set (sceneObj->getComponentType <CameraComponent>());
                systemSignature.set (sceneObj->getComponentType <TransformComponent>());

                sceneObj->setSystemSignature <SYCameraWireMeshScaling> (systemSignature);
            }
            {   /* Camera controller system */
                /* Init method called post-renderer-config */
                static_cast <void> (cameraControllerObj);

                Scene::Signature systemSignature;
                systemSignature.set (sceneObj->getComponentType <CameraComponent>());
                systemSignature.set (sceneObj->getComponentType <TransformComponent>());

                sceneObj->setSystemSignature <SYCameraController> (systemSignature);
            }
            {   /* Scene view system */
                static_cast <void> (sceneViewObj);
            }
            {   /* Entity collection view system */
                static_cast <void> (entityCollectionViewObj);

                Scene::Signature systemSignature;
                systemSignature.set (sceneObj->getComponentType <MetaComponent>());

                sceneObj->setSystemSignature <SYEntityCollectionView> (systemSignature);
            }
            {   /* Component editor view system */
                static_cast <void> (componentEditorViewObj);
            }
            {   /* Config view system */
                static_cast <void> (configViewObj);
            }
            {   /* Shadow rendering system */
                static_cast <void> (shadowRenderingObj);

                Scene::Signature systemSignature;
                systemSignature.set (sceneObj->getComponentType <RenderComponent>());
                systemSignature.set (sceneObj->getComponentType <StdNoAlphaTagComponent>());

                sceneObj->setSystemSignature <SYShadowRendering> (systemSignature);
            }
            {   /* Shadow cube rendering system */
                static_cast <void> (shadowCubeRenderingObj);

                Scene::Signature systemSignature;
                systemSignature.set (sceneObj->getComponentType <RenderComponent>());
                systemSignature.set (sceneObj->getComponentType <StdNoAlphaTagComponent>());

                sceneObj->setSystemSignature <SYShadowCubeRendering> (systemSignature);
            }
            {   /* G default rendering system */
                static_cast <void> (gDefaultRenderingObj);

                Scene::Signature systemSignature;
                systemSignature.set (sceneObj->getComponentType <RenderComponent>());
                systemSignature.set (sceneObj->getComponentType <StdNoAlphaTagComponent>());

                sceneObj->setSystemSignature <SYGDefaultRendering> (systemSignature);
            }
            {   /* Light rendering system */
                static_cast <void> (lightRenderingObj);
            }
            {   /* Wire rendering system */
                static_cast <void> (wireRenderingObj);

                Scene::Signature systemSignature;
                systemSignature.set (sceneObj->getComponentType <RenderComponent>());
                systemSignature.set (sceneObj->getComponentType <WireTagComponent>());

                sceneObj->setSystemSignature <SYWireRendering> (systemSignature);
            }
            {   /* Sky box rendering system */
                static_cast <void> (skyBoxRenderingObj);

                Scene::Signature systemSignature;
                systemSignature.set (sceneObj->getComponentType <RenderComponent>());
                systemSignature.set (sceneObj->getComponentType <SkyBoxTagComponent>());

                sceneObj->setSystemSignature <SYSkyBoxRendering> (systemSignature);
            }
            {   /* F default rendering system */
                static_cast <void> (fDefaultRenderingObj);

                Scene::Signature systemSignature;
                systemSignature.set (sceneObj->getComponentType <RenderComponent>());
                systemSignature.set (sceneObj->getComponentType <StdAlphaTagComponent>());

                sceneObj->setSystemSignature <SYFDefaultRendering> (systemSignature);
            }
            {   /* Debug rendering system */
                static_cast <void> (debugRenderingObj);
            }
            {   /* Gui rendering system */
                static_cast <void> (guiRenderingObj);
            }
        }

        /* Add entities and components */
        Scene::Entity parentEntity;
        for (auto const& entityData: sceneData["entities"]) {
            auto entity = sceneObj->addEntity();

            {   /* Meta component */
                if (!entityData["Meta"].is_null())
                    sceneObj->addComponent (entity, MetaComponent (
                        entityData["Meta"]["id"],
                        getTagTypeEnum (entityData["Meta"]["tagType"])
                    ));
            }
            {   /* Mesh component */
                if (!entityData["Mesh"].is_null()) {
                    /* Choose the correct constructor */
                    if (!entityData["Mesh"]["modelFilePath"].is_null() &&
                        !entityData["Mesh"]["mtlFileDirPath"].is_null())
                        sceneObj->addComponent (entity, MeshComponent (
                            entityData["Mesh"]["modelFilePath"],
                            entityData["Mesh"]["mtlFileDirPath"]
                        ));

                    else if (!entityData["Mesh"]["vertices"].is_null() &&
                             !entityData["Mesh"]["indices"].is_null()) {

                        auto vertices = std::vector <Vertex>    {};
                        auto indices  = std::vector <IndexType> {};
                        for (auto const& vertexData: entityData["Mesh"]["vertices"]) {
                            Vertex vertex;

                            vertex.meta.uv                     = {0.0f, 0.0f};
                            vertex.meta.normal                 = {0.0f, 0.0f, 0.0f};
                            vertex.meta.position               = {vertexData[0], vertexData[1], vertexData[2]};

                            vertex.material.diffuseTextureIdx  = 0;
                            vertex.material.specularTextureIdx = 0;
                            vertex.material.emissionTextureIdx = 0;
                            vertex.material.shininess          = 0;

                            vertices.push_back (vertex);
                        }
                        for (auto const& indexData: entityData["Mesh"]["indices"])
                            indices.push_back (indexData);

                        sceneObj->addComponent (entity, MeshComponent (
                            vertices,
                            indices
                        ));
                    }

                    else if (!entityData["Mesh"]["imageFilePath"].is_null())
                        sceneObj->addComponent (entity, MeshComponent (
                            entityData["Mesh"]["imageFilePath"]
                        ));
                }
            }
            {   /* Light component */
                if (!entityData["Light"].is_null())
                    sceneObj->addComponent (entity, LightComponent (
                        getLightTypeEnum (entityData["Light"]["lightType"]),
                        {
                            entityData["Light"]["ambient"][0],
                            entityData["Light"]["ambient"][1],
                            entityData["Light"]["ambient"][2]
                        },
                        {
                            entityData["Light"]["diffuse"][0],
                            entityData["Light"]["diffuse"][1],
                            entityData["Light"]["diffuse"][2]
                        },
                        {
                            entityData["Light"]["specular"][0],
                            entityData["Light"]["specular"][1],
                            entityData["Light"]["specular"][2]
                        },
                        entityData["Light"]["constant"],
                        entityData["Light"]["linear"],
                        entityData["Light"]["quadratic"],
                        entityData["Light"]["innerRadius"],
                        entityData["Light"]["outerRadius"],
                        entityData["Light"]["nearPlane"],
                        entityData["Light"]["farPlane"]
                    ));
            }
            {   /* Camera component */
                if (!entityData["Camera"].is_null())
                    sceneObj->addComponent (entity, CameraComponent (
                        getProjectionTypeEnum (entityData["Camera"]["projectionType"]),
                        entityData["Camera"]["fov"],
                        entityData["Camera"]["nearPlane"],
                        entityData["Camera"]["farPlane"]
                    ));
            }
            {   /* Transform component */
                if (!entityData["Transform"].is_null())
                    sceneObj->addComponent (entity, TransformComponent (
                        {
                            entityData["Transform"]["position"][0],
                            entityData["Transform"]["position"][1],
                            entityData["Transform"]["position"][2]
                        },
                        {
                            entityData["Transform"]["rotation"][0],
                            entityData["Transform"]["rotation"][1],
                            entityData["Transform"]["rotation"][2]
                        },
                        {
                            entityData["Transform"]["scale"][0],
                            entityData["Transform"]["scale"][1],
                            entityData["Transform"]["scale"][2]
                        }
                    ));
            }
            {   /* Texture idx offsets component */
                if (!entityData["TextureIdxOffsets"].is_null())
                    sceneObj->addComponent (entity, TextureIdxOffsetsComponent (
                        entityData["TextureIdxOffsets"]["diffuseTextureIdxOffset"],
                        entityData["TextureIdxOffsets"]["specularTextureIdxOffset"],
                        entityData["TextureIdxOffsets"]["emissionTextureIdxOffset"]
                    ));
            }
            {   /* Color component */
                if (!entityData["Color"].is_null())
                    sceneObj->addComponent (entity, ColorComponent (
                        {
                            entityData["Color"]["color"][0],
                            entityData["Color"]["color"][1],
                            entityData["Color"]["color"][2],
                            entityData["Color"]["color"][3]
                        }
                    ));
            }
            {   /* Render component */
                if (!entityData["Render"].is_null())
                    sceneObj->addComponent (entity, RenderComponent (
                        entityData["Render"]["instancesCount"]
                    ));
            }
            {   /* Std no alpha tag component */
                if (!entityData["StdNoAlphaTag"].is_null() && entityData["StdNoAlphaTag"])
                    sceneObj->addComponent (entity, StdNoAlphaTagComponent());
            }
            {   /* Wire tag component */
                if (!entityData["WireTag"].is_null() && entityData["WireTag"])
                    sceneObj->addComponent (entity, WireTagComponent());
            }
            {   /* Sky box tag component */
                if (!entityData["SkyBoxTag"].is_null() && entityData["SkyBoxTag"])
                    sceneObj->addComponent (entity, SkyBoxTagComponent());
            }
            {   /* Std alpha tag component */
                if (!entityData["StdAlphaTag"].is_null() && entityData["StdAlphaTag"])
                    sceneObj->addComponent (entity, StdAlphaTagComponent());
            }

            /* Parse helper */
            if (!entityData["parseHelper"].is_null()) {
                /* Save sky box entity */
                if (entityData["parseHelper"]["skyBoxEntity"])
                    meta.skyBoxEntity = entity;

                /* Save active camera entity */
                if (entityData["parseHelper"]["activeCameraEntity"])
                    meta.activeCameraEntity = entity;

                /* Save entity parent-children relation (ordererd as shown below)
                 *  +-------+-------+-------+-------+-------+-------+-------+-------+       +-------+
                 *  |  A,0  |  A,1  |  A,2  |  A,3  |  B,0  |  C,0  |  C,1  |  C,2  | ..... |  C,n  |
                 *  +-------+-------+-------+-------+-------+-------+-------+-------+       +-------+
                 *      |       |               |       |       |       |                       |
                 *      v       +---------------+       v       v       +-----------------------+
                 *    Parent        Children          Parent  Parent            Children
                */
                if (entityData["parseHelper"]["parentEntity"]) {
                    parentEntity = entity;
                    meta.parentEntityToChildrenMap[parentEntity] = {};
                }
                else
                    meta.parentEntityToChildrenMap[parentEntity].push_back (entity);
            }
        }

        {   /* Some systems need to be updated pre-renderer-config */
            auto meshLoadingObj              = sceneObj->getSystem <SYMeshLoading>();
            auto meshBatchingObj             = sceneObj->getSystem <SYMeshBatching>();
            auto stdMeshInstanceBatchingObj  = sceneObj->getSystem <SYStdMeshInstanceBatching>();
            auto wireMeshInstanceBatchingObj = sceneObj->getSystem <SYWireMeshInstanceBatching>();
            auto lightInstanceBatchingObj    = sceneObj->getSystem <SYLightInstanceBatching>();

            {   /* Mesh loading system */
                meshLoadingObj->update();
            }
            {   /* Mesh batching system */
                meshBatchingObj->update();
                meshBatchingObj->generateReport();
            }
            {   /* Std mesh instance batching system */
                stdMeshInstanceBatchingObj->update();
                stdMeshInstanceBatchingObj->generateReport();
            }
            {   /* Wire mesh instance batching system */
                wireMeshInstanceBatchingObj->update();
                wireMeshInstanceBatchingObj->generateReport();
            }
            {   /* Light instance batching system */
                lightInstanceBatchingObj->update (meta.shadowImageExtent.width /
                                                  static_cast <float> (meta.shadowImageExtent.height));
                lightInstanceBatchingObj->generateReport();
            }
        }
    }
}   // namespace SandBox