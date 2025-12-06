#pragma once

namespace SandBox {
    struct SystemConfig {
        struct Shadow {
            float minShadowFactor           =  0.0f;
            float depthBiasConstantFactor   =  4.0f;
            float depthBiasSlopeFactor      =  1.5f;
            float minDepthBias              = 0.01f;
            float maxDepthBias              =  0.2f;
        } shadow;

        struct Camera {
            struct FineSensitivity {
                float cursor                = 0.03f;
                float scroll                = 0.25f;
                float movement              =  1.0f;
                float fov                   =  0.1f;
                float deltaDamp             =  0.0f;
            } fineSensitivity;

            struct CoarseSensitivity {
                float cursor                = 0.08f;
                float scroll                =  0.9f;
                float movement              = 10.0f;
                float fov                   =  0.4f;
                float deltaDamp             = 0.85f;
            } coarseSensitivity;
        } camera;

        struct Gizmo {
            bool localModeDisabled          = false;
            struct Snap {
                float position              =  1.0f;
                float rotation              = 30.0f;
                float scale                 =  1.0f;
            } snap;
        } gizmo;
    } g_systemConfig;
}   // namespace SandBox