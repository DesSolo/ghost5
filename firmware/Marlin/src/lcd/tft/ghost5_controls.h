#pragma once

#include "../../inc/MarlinConfig.h"

#if ALL(HAS_UI_480x320, TOUCH_SCREEN, HAS_HEATED_BED, HAS_FAN, FILAMENT_LOAD_UNLOAD_GCODES, PREVENT_COLD_EXTRUSION) && defined(MKS_WIFI) && PREHEAT_COUNT == 2
  #define GHOST5_CONTROLS
  namespace Ghost5 {
    void movement();
    void service_jog();
    void heating();
    void filament();
    void edit_nozzle();
    void edit_bed();
    void edit_speed();
    void edit_flow();
    void edit_fan();
    void service_filament();
  }
#endif

#if ALL(HAS_MARLINUI_MENU, LCD_BED_TRAMMING, HAS_UI_480x320, TOUCH_SCREEN, BED_TRAMMING_INCLUDE_CENTER) && DISABLED(BED_TRAMMING_USE_PROBE)
  #define TOUCH_TRAMMING
  namespace Ghost5 { void service_tramming(); }
#endif

#if ALL(HAS_UI_480x320, TOUCH_SCREEN, SINGLE_TOUCH_NAVIGATION, LCD_BED_LEVELING, MESH_BED_LEVELING) && defined(MKS_WIFI)
  #define GHOST5_MESH
  namespace Ghost5 {
    void service_mesh();
    void cancel_mesh_probe();
  }
#endif
