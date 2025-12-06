#pragma once

namespace SandBox {
    typedef enum {
        KEY_STATE_LOCKED,
        KEY_STATE_PENDING_UNLOCK,
        KEY_STATE_UNLOCKED,
        KEY_STATE_PENDING_LOCK
    } e_keyState;

    typedef enum {
        SENSITIVITY_TYPE_FINE,
        SENSITIVITY_TYPE_COARSE
    } e_sensitivityType;
}   // namespace SandBox