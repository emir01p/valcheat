#pragma once
#include <cstdint>

// ⚠️ OFFSETS VÁLIDOS PARA PARCHE ~10.x
// Cada parche cambia. Usa "pattern scanning" para no recompilar.
struct Offsets {
    uintptr_t viewMatrix     = 0x0;  // TODO: actualizar cada parche
    uintptr_t localPlayer    = 0x0;  // TODO
    uintptr_t entityList     = 0x0;  // TODO
    uintptr_t entityCount    = 0x0;  // TODO
    uintptr_t team           = 0x0;
    uintptr_t health         = 0x0;
    uintptr_t position       = 0x0;
    uintptr_t cameraPos      = 0x0;
    uintptr_t pitch          = 0x0;
    uintptr_t yaw            = 0x0;
};

// ⚠️ Aquí debes rellenar con offsets reales (los saca un dumper).
inline Offsets g_off = {
    /* viewMatrix  */ 0x0,
    /* localPlayer */ 0x0,
    /* entityList  */ 0x0,
    /* entityCount */ 0x0,
    /* team        */ 0x0,
    /* health      */ 0x0,
    /* position    */ 0x0,
    /* cameraPos   */ 0x0,
    /* pitch       */ 0x0,
    /* yaw         */ 0x0,
};
