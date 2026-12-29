/**
 * Marlin 3D Printer Firmware
 * Copyright (c) 2020 MarlinFirmware [https://github.com/MarlinFirmware/Marlin]
 *
 * Based on Sprinter and grbl.
 * Copyright (c) 2011 Camiel Gubbels / Erik van der Zalm
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 *
 */

//
// Bed Leveling Menus
//

#include "../../inc/MarlinConfigPre.h"

#if ENABLED(LCD_BED_LEVELING)

#include "menu_item.h"
#ifdef GHOST5_MENU
  #include "../tft/ghost5_service.h"
  #include "../tft/ghost5_controls.h"
  #include "../../MarlinCore.h"
#endif
#include "../../module/planner.h"
#include "../../feature/bedlevel/bedlevel.h"

#if HAS_BED_PROBE && DISABLED(BABYSTEP_ZPROBE_OFFSET)
  #include "../../module/probe.h"
#endif

#if HAS_GRAPHICAL_TFT
  #include "../tft/tft.h"
  #if ENABLED(TOUCH_SCREEN)
    #include "../tft/touch.h"
  #endif
#endif

#if EITHER(PROBE_MANUALLY, MESH_BED_LEVELING)

  #include "../../module/motion.h"
  #include "../../gcode/queue.h"

  //
  // Motion > Level Bed handlers
  //

  // LCD probed points are from defaults
  constexpr uint8_t total_probe_points = TERN(AUTO_BED_LEVELING_3POINT, 3, GRID_MAX_POINTS);

  #if defined(GHOST5_MENU) && ENABLED(MESH_BED_LEVELING)
    static void mesh_result() {
      if (!ui.should_draw()) return;
      Ghost5::Service::message("Сетка стола", imgGhostServiceCheck, "Сетка построена",
                             planner.leveling_active ? "Компенсация включена" : "Компенсация выключена");
      Ghost5::Service::done(ui.goto_previous_screen_no_defer);
    }

    static void draw_mesh_point() {
      using namespace Ghost5;
      using Service::center;
      char label[48];
      snprintf(label, sizeof(label), "Сетка стола   %u / %u", manual_probe_index + 1U, unsigned(total_probe_points));
      Service::heading(label);
      rounded_panel(12, 53, 200, 195, 0x1946);
      int8_t x, y;
      for (uint8_t i = 0; i < total_probe_points; ++i) {
        bedlevel.zigzag(i, x, y);
        const int px = (2 * x + 1) * 100 / GRID_MAX_POINTS_X,
                  py = 195 - (2 * y + 1) * 195 / (2 * GRID_MAX_POINTS_Y);
        sprite(px - 14, py - 14, i == manual_probe_index ? imgGhostMeshActive : imgGhostMeshPoint,
               i <= manual_probe_index ? COLOR_MENU_VALUE : 0x436E, 0x1946);
      }
      tft.canvas(220, 53, 248, 126);
      tft.set_background(COLOR_BACKGROUND);
      center(248, 3, "Высота Z, мм", 0xBE5A);
      center(248, 44, ftostr43sign(current_position.z, '+'));
      tft_string.set("Шаг ");
      tft_string.add(ftostr43sign(MESH_EDIT_Z_STEP));
      tft_string.add(" мм");
      tft.add_text(tft_string.center(248), 87, 0xBE5A, tft_string);
      control(220, 185, 120, 63, "-", DECREASE);
      control(348, 185, 120, 63, "+", INCREASE);
      bedlevel.zigzag(manual_probe_index, x, y);
      tft.canvas(12, 256, 224, 52);
      tft.set_background(COLOR_BACKGROUND);
      for (uint8_t axis = 0; axis < 2; ++axis) {
        const int offset = axis * 112;
        tft.add_text(offset + 4, 11, 0xBE5A, axis ? "Y" : "X");
        tft_string.set(ftostr52sp(axis ? bedlevel.get_mesh_y(y) : bedlevel.get_mesh_x(x)));
        tft_string.trim();
        tft.add_text(offset + 26, 11, COLOR_MENU_TEXT, tft_string, 85);
      }
      control(244, 256, 224, 52, manual_probe_index + 1 == total_probe_points ? "Завершить" : "Дальше",
              CLICK, 0, COLOR_MENU_VALUE);
    }
  #endif

  #ifdef GHOST5_MESH
    // G29 S1 clears the live mesh. Keep its previous contents until the last S2 succeeds.
    static decltype(bedlevel.z_values) saved_mesh;
    static float saved_offset;
    static bool probing, saved_leveling;

    static bool mesh_job_pending() {
      return printingIsActive() || printingIsPaused() || IS_SD_FILE_OPEN();
    }

    static void cancel_mesh() {
      if (probing) {
        Ghost5::cancel_mesh_probe();
        memcpy(bedlevel.z_values, saved_mesh, sizeof(saved_mesh));
        bedlevel.z_offset = saved_offset;
        probing = false;
        set_bed_leveling_enabled(saved_leveling);
      }
      ui.return_to_status();
    }
  #endif

  //
  // Bed leveling is done. Wait for G29 to complete.
  // A flag is used so that this can release control
  // and allow the command queue to be processed.
  //
  // When G29 finishes the last move:
  // - Raise Z to the "Z after probing" height
  // - Don't return until done.
  //
  // ** This blocks the command queue! **
  //
  void _lcd_level_bed_done() {
    if (!ui.wait_for_move) {
      #if DISABLED(MESH_BED_LEVELING) && defined(Z_AFTER_PROBING)
        if (Z_AFTER_PROBING) {
          // Display "Done" screen and wait for moves to complete
          line_to_z(Z_AFTER_PROBING);
          ui.synchronize(GET_TEXT_F(MSG_LEVEL_BED_DONE));
        }
      #endif
      #if defined(GHOST5_MENU) && ENABLED(MESH_BED_LEVELING)
        #ifdef GHOST5_MESH
          probing = false;
        #endif
        ui.goto_screen(mesh_result);
      #else
        ui.goto_previous_screen_no_defer();
      #endif
      ui.completion_feedback();
      return;
    }
    #ifdef GHOST5_MENU
      if (ui.should_draw()) Ghost5::Service::message("Сетка стола", imgGhostLevel, "Завершение замеров");
      ui.refresh(LCDVIEW_CALL_NO_REDRAW);
    #else
      if (ui.should_draw()) MenuItem_static::draw(LCD_HEIGHT >= 4, GET_TEXT_F(MSG_LEVEL_BED_DONE));
      ui.refresh(LCDVIEW_CALL_REDRAW_NEXT);
    #endif
  }

  void _lcd_level_goto_next_point();

  //
  // Step 7: Get the Z coordinate, click goes to the next point or exits
  //
  void _lcd_level_bed_get_z() {
    #ifdef GHOST5_MESH
      if (mesh_job_pending()) return cancel_mesh();
    #endif

    if (ui.use_click()) {

      //
      // Save the current Z position and move
      //

      // If done...
      if (++manual_probe_index >= total_probe_points) {
        //
        // The last G29 records the point and enables bed leveling
        //
        ui.wait_for_move = true;
        ui.goto_screen(_lcd_level_bed_done);
        #if ENABLED(MESH_BED_LEVELING)
          queue.inject(F("G29S2"));
        #elif ENABLED(PROBE_MANUALLY)
          queue.inject(F("G29V1"));
        #endif
      }
      else
        _lcd_level_goto_next_point();

      return;
    }

    //
    // Encoder knob or keypad buttons adjust the Z position
    //
    if (ui.encoderPosition) {
      const float z = current_position.z + float(int32_t(ui.encoderPosition)) * (MESH_EDIT_Z_STEP);
      line_to_z(constrain(z, -(LCD_PROBE_Z_RANGE) * 0.5f, (LCD_PROBE_Z_RANGE) * 0.5f));
      ui.refresh(LCDVIEW_CALL_REDRAW_NEXT);
      ui.encoderPosition = 0;
    }

    //
    // Draw on first display, then only on Z change
    //
    if (ui.should_draw()) {
      #if defined(GHOST5_MENU) && ENABLED(MESH_BED_LEVELING)
        draw_mesh_point();
      #else
        const float v = current_position.z;
        MenuEditItemBase::draw_edit_screen(GET_TEXT_F(MSG_MOVE_Z), ftostr43sign(v + (v < 0 ? -0.0001f : 0.0001f), '+'));
      #endif
    }
  }

  //
  // Step 6: Display "Next point: 1 / 9" while waiting for move to finish
  //
  void _lcd_level_bed_moving() {
    if (ui.should_draw()) {
      char msg[10];
      sprintf_P(msg, PSTR("%i / %u"), int(manual_probe_index + 1), total_probe_points);
      #ifdef GHOST5_MENU
        Ghost5::Service::message("Сетка стола", imgGhostMove, "Переход к точке", msg);
      #else
        MenuEditItemBase::draw_edit_screen(GET_TEXT_F(MSG_LEVEL_BED_NEXT_POINT), msg);
      #endif
    }
    ui.refresh(LCDVIEW_CALL_NO_REDRAW);
    if (!ui.wait_for_move) ui.goto_screen(_lcd_level_bed_get_z);
  }

  //
  // Step 5: Initiate a move to the next point
  //
  void _lcd_level_goto_next_point() {
    ui.goto_screen(_lcd_level_bed_moving);

    // G29 Records Z, moves, and signals when it pauses
    ui.wait_for_move = true;
    #if ENABLED(MESH_BED_LEVELING)
      queue.inject(manual_probe_index ? F("G29S2") : F("G29S1"));
    #elif ENABLED(PROBE_MANUALLY)
      queue.inject(F("G29V1"));
    #endif
  }

  //
  // Step 4: Display "Click to Begin", wait for click
  //         Move to the first probe position
  //
  void _lcd_level_bed_homing_done() {
    #ifdef GHOST5_MESH
      if (mesh_job_pending()) return cancel_mesh();
    #endif
    if (ui.should_draw()) {
      #ifdef GHOST5_MENU
        Ghost5::Service::message("Сетка стола", imgGhostLevel, "Парковка завершена", "Подложите бумагу под сопло");
        Ghost5::control(12, 256, 456, 52, "Начать", CLICK, 0, COLOR_MENU_VALUE);
      #else
        MenuItem_static::draw(1, GET_TEXT_F(MSG_LEVEL_BED_WAITING));
        #if BOTH(TOUCH_SCREEN, HAS_GRAPHICAL_TFT)
          touch.add_control(CLICK, 0, 0, TFT_WIDTH, TFT_HEIGHT);
        #endif
      #endif
    }
    if (ui.use_click()) {
      #ifdef GHOST5_MESH
        memcpy(saved_mesh, bedlevel.z_values, sizeof(saved_mesh));
        saved_offset = bedlevel.z_offset;
        saved_leveling = planner.leveling_active;
        set_bed_leveling_enabled(false);
        probing = true;
      #endif
      manual_probe_index = 0;
      _lcd_level_goto_next_point();
    }
  }

  //
  // Step 3: Display "Homing XYZ" - Wait for homing to finish
  //
  void _lcd_level_bed_homing() {
    _lcd_draw_homing();
    if (all_axes_homed()) ui.goto_screen(_lcd_level_bed_homing_done);
  }

  #ifdef GHOST5_MESH
    // Runs between commands, including between a remote M23 and M24.
    void Ghost5::service_mesh() {
      const auto screen = ui.currentScreen;
      if (screen == _lcd_level_bed_done && !ui.wait_for_move) probing = false;
      const bool wizard = screen == _lcd_level_bed_homing || screen == _lcd_level_bed_homing_done
                       || screen == _lcd_level_bed_moving || screen == _lcd_level_bed_get_z
                       || screen == _lcd_level_bed_done;
      if (wizard ? mesh_job_pending() : probing) cancel_mesh();
    }
  #endif

  #if ENABLED(PROBE_MANUALLY)
    extern bool g29_in_progress;
  #endif

  //
  // Step 2: Continue Bed Leveling...
  //
  void _lcd_level_bed_continue() {
    #ifdef GHOST5_MESH
      if (mesh_job_pending()) return cancel_mesh();
    #endif
    ui.defer_status_screen();
    set_all_unhomed();
    ui.goto_screen(_lcd_level_bed_homing);
    queue.inject_P(G28_STR);
  }

#endif // PROBE_MANUALLY || MESH_BED_LEVELING

#if ENABLED(MESH_EDIT_MENU)

  inline void refresh_planner() {
    set_current_from_steppers_for_axis(ALL_AXES_ENUM);
    sync_plan_position();
  }

  void menu_edit_mesh() {
    static uint8_t xind, yind; // =0
    START_MENU();
    BACK_ITEM(MSG_BED_LEVELING);
    EDIT_ITEM(uint8, MSG_MESH_X, &xind, 0, (GRID_MAX_POINTS_X) - 1);
    EDIT_ITEM(uint8, MSG_MESH_Y, &yind, 0, (GRID_MAX_POINTS_Y) - 1);
    EDIT_ITEM_FAST(float43, MSG_MESH_EDIT_Z, &bedlevel.z_values[xind][yind], -(LCD_PROBE_Z_RANGE) * 0.5, (LCD_PROBE_Z_RANGE) * 0.5, refresh_planner);
    END_MENU();
  }

#endif // MESH_EDIT_MENU

/**
 * Step 1: Bed Level entry-point
 *
 * << Motion
 *    Auto Home           (if homing needed)
 *    Leveling On/Off     (if data exists, and homed)
 *    Fade Height: ---    (Req: ENABLE_LEVELING_FADE_HEIGHT)
 *    Mesh Z Offset: ---  (Req: MESH_BED_LEVELING)
 *    Z Probe Offset: --- (Req: HAS_BED_PROBE, Opt: BABYSTEP_ZPROBE_OFFSET)
 *    Level Bed >
 *    Bed Tramming >      (if homed)
 *    Load Settings       (Req: EEPROM_SETTINGS)
 *    Save Settings       (Req: EEPROM_SETTINGS)
 */
void menu_bed_leveling() {
  const bool is_homed = all_axes_trusted(),
             is_valid = leveling_is_valid();

  START_MENU();
  BACK_ITEM(MSG_MOTION);

  // Auto Home if not using manual probing
  #if NONE(PROBE_MANUALLY, MESH_BED_LEVELING)
    if (!is_homed) GCODES_ITEM(MSG_AUTO_HOME, FPSTR(G28_STR));
  #endif

  // Level Bed
  #if EITHER(PROBE_MANUALLY, MESH_BED_LEVELING)
    // Manual leveling uses a guided procedure
    SUBMENU(MSG_LEVEL_BED, _lcd_level_bed_continue);
  #else
    // Automatic leveling can just run the G-code
    GCODES_ITEM(MSG_LEVEL_BED, is_homed ? F("G29") : F("G29N"));
  #endif

  #if ENABLED(MESH_EDIT_MENU)
    if (is_valid) SUBMENU(MSG_EDIT_MESH, menu_edit_mesh);
  #endif

  // Homed and leveling is valid? Then leveling can be toggled.
  if (is_homed && is_valid) {
    bool show_state = planner.leveling_active;
    EDIT_ITEM(bool, MSG_BED_LEVELING, &show_state, _lcd_toggle_bed_leveling);
  }

  // Z Fade Height
  #if ENABLED(ENABLE_LEVELING_FADE_HEIGHT)
    // Shadow for editing the fade height
    editable.decimal = planner.z_fade_height;
    EDIT_ITEM_FAST(float3, MSG_Z_FADE_HEIGHT, &editable.decimal, 0, 100, []{ set_z_fade_height(editable.decimal); });
  #endif

  //
  // Mesh Bed Leveling Z-Offset
  //
  #if ENABLED(MESH_BED_LEVELING)
    #if WITHIN(Z_PROBE_OFFSET_RANGE_MIN, -9, 9)
      #define LCD_Z_OFFSET_TYPE float43    // Values from -9.000 to +9.000
    #else
      #define LCD_Z_OFFSET_TYPE float42_52 // Values from -99.99 to 99.99
    #endif
    EDIT_ITEM(LCD_Z_OFFSET_TYPE, MSG_BED_Z, &bedlevel.z_offset, Z_PROBE_OFFSET_RANGE_MIN, Z_PROBE_OFFSET_RANGE_MAX);
  #endif

  #if ENABLED(BABYSTEP_ZPROBE_OFFSET)
    SUBMENU(MSG_ZPROBE_ZOFFSET, lcd_babystep_zoffset);
  #elif HAS_BED_PROBE
    EDIT_ITEM(LCD_Z_OFFSET_TYPE, MSG_ZPROBE_ZOFFSET, &probe.offset.z, Z_PROBE_OFFSET_RANGE_MIN, Z_PROBE_OFFSET_RANGE_MAX);
  #endif

  #if ENABLED(LCD_BED_TRAMMING)
    SUBMENU(MSG_BED_TRAMMING, _lcd_level_bed_corners);
  #endif

  #if ENABLED(EEPROM_SETTINGS)
    ACTION_ITEM(MSG_LOAD_EEPROM, ui.load_settings);
    ACTION_ITEM(MSG_STORE_EEPROM, ui.store_settings);
  #endif
  END_MENU();
}

#endif // LCD_BED_LEVELING
