#pragma once

#include "../../inc/MarlinConfig.h"

#if ALL(HAS_UI_480x320, TOUCH_SCREEN, HAS_HEATED_BED, HAS_FAN, FILAMENT_LOAD_UNLOAD_GCODES, PREVENT_COLD_EXTRUSION) && defined(MKS_WIFI) && PREHEAT_COUNT == 2
  #define GHOST5_CONTROLS
  namespace Ghost5 {
    void heating();
    void filament();
    void edit_nozzle();
    void edit_bed();
    void edit_speed();
    void edit_fan();
    void service_filament();
  }
#endif
