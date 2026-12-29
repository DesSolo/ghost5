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
// Main Menu
//

#include "../../inc/MarlinConfigPre.h"

#if HAS_MARLINUI_MENU

#include "menu_item.h"
#ifdef GHOST5_MENU
  #include "../tft/ghost5_service.h"
#endif
#include "../../module/temperature.h"
#include "../../gcode/queue.h"
#include "../../module/printcounter.h"
#include "../../module/stepper.h"
#include "../../sd/cardreader.h"

#if ENABLED(PSU_CONTROL)
  #include "../../feature/power.h"
#endif

#if HAS_GAMES && DISABLED(LCD_INFO_MENU)
  #include "game/game.h"
#endif

#if EITHER(SDSUPPORT, HOST_PROMPT_SUPPORT) || defined(ACTION_ON_CANCEL)
  #define MACHINE_CAN_STOP 1
#endif
#if ANY(SDSUPPORT, HOST_PROMPT_SUPPORT, PARK_HEAD_ON_PAUSE) || defined(ACTION_ON_PAUSE)
  #define MACHINE_CAN_PAUSE 1
#endif

#if ENABLED(MMU2_MENUS)
  #include "menu_mmu2.h"
#endif

#if ENABLED(PASSWORD_FEATURE)
  #include "../../feature/password/password.h"
#endif

#if (ENABLED(HOST_START_MENU_ITEM) && defined(ACTION_ON_START)) || (ENABLED(HOST_SHUTDOWN_MENU_ITEM) && defined(SHUTDOWN_ACTION))
  #include "../../feature/host_actions.h"
#endif

#if ENABLED(GCODE_REPEAT_MARKERS)
  #include "../../feature/repeat.h"
#endif

void menu_tune();
void menu_cancelobject();
void menu_motion();
void menu_temperature();
void menu_configuration();

#if HAS_POWER_MONITOR
  void menu_power_monitor();
#endif

#if ENABLED(MIXING_EXTRUDER)
  void menu_mixer();
#endif

#if ENABLED(ADVANCED_PAUSE_FEATURE)
  void menu_change_filament();
#endif

#if ENABLED(LCD_INFO_MENU)
  void menu_info();
#endif

#if EITHER(LED_CONTROL_MENU, CASE_LIGHT_MENU)
  void menu_led();
#endif

#if HAS_CUTTER
  void menu_spindle_laser();
#endif

#if ENABLED(PREHEAT_SHORTCUT_MENU_ITEM)
  void menu_preheat_only();
#endif

#if HAS_MULTI_LANGUAGE
  void menu_language();
#endif

#if ENABLED(CUSTOM_MENU_MAIN)

  void _lcd_custom_menu_main_gcode(FSTR_P const fstr) {
    queue.inject(fstr);
    TERN_(CUSTOM_MENU_MAIN_SCRIPT_AUDIBLE_FEEDBACK, ui.completion_feedback());
    TERN_(CUSTOM_MENU_MAIN_SCRIPT_RETURN, ui.return_to_status());
  }

  void custom_menus_main() {
    START_MENU();
    BACK_ITEM(MSG_MAIN);

    #define HAS_CUSTOM_ITEM_MAIN(N) (defined(MAIN_MENU_ITEM_##N##_DESC) && defined(MAIN_MENU_ITEM_##N##_GCODE))

    #ifdef CUSTOM_MENU_MAIN_SCRIPT_DONE
      #define _DONE_SCRIPT "\n" CUSTOM_MENU_MAIN_SCRIPT_DONE
    #else
      #define _DONE_SCRIPT ""
    #endif
    #define GCODE_LAMBDA_MAIN(N) []{ _lcd_custom_menu_main_gcode(F(MAIN_MENU_ITEM_##N##_GCODE _DONE_SCRIPT)); }
    #define _CUSTOM_ITEM_MAIN(N) ACTION_ITEM_F(F(MAIN_MENU_ITEM_##N##_DESC), GCODE_LAMBDA_MAIN(N));
    #define _CUSTOM_ITEM_MAIN_CONFIRM(N)          \
      SUBMENU_F(F(MAIN_MENU_ITEM_##N##_DESC), []{ \
          MenuItem_confirm::confirm_screen(       \
            GCODE_LAMBDA_MAIN(N), nullptr,        \
            F(MAIN_MENU_ITEM_##N##_DESC "?")      \
          );                                      \
        })

    #define CUSTOM_ITEM_MAIN(N) do{ \
      constexpr char c = MAIN_MENU_ITEM_##N##_GCODE[strlen(MAIN_MENU_ITEM_##N##_GCODE) - 1]; \
      static_assert(c != '\n' && c != '\r', "MAIN_MENU_ITEM_" STRINGIFY(N) "_GCODE cannot have a newline at the end. Please remove it."); \
      if (ENABLED(MAIN_MENU_ITEM_##N##_CONFIRM)) \
        _CUSTOM_ITEM_MAIN_CONFIRM(N); \
      else \
        _CUSTOM_ITEM_MAIN(N); \
    }while(0)

    #if HAS_CUSTOM_ITEM_MAIN(1)
      CUSTOM_ITEM_MAIN(1);
    #endif
    #if HAS_CUSTOM_ITEM_MAIN(2)
      CUSTOM_ITEM_MAIN(2);
    #endif
    #if HAS_CUSTOM_ITEM_MAIN(3)
      CUSTOM_ITEM_MAIN(3);
    #endif
    #if HAS_CUSTOM_ITEM_MAIN(4)
      CUSTOM_ITEM_MAIN(4);
    #endif
    #if HAS_CUSTOM_ITEM_MAIN(5)
      CUSTOM_ITEM_MAIN(5);
    #endif
    #if HAS_CUSTOM_ITEM_MAIN(6)
      CUSTOM_ITEM_MAIN(6);
    #endif
    #if HAS_CUSTOM_ITEM_MAIN(7)
      CUSTOM_ITEM_MAIN(7);
    #endif
    #if HAS_CUSTOM_ITEM_MAIN(8)
      CUSTOM_ITEM_MAIN(8);
    #endif
    #if HAS_CUSTOM_ITEM_MAIN(9)
      CUSTOM_ITEM_MAIN(9);
    #endif
    #if HAS_CUSTOM_ITEM_MAIN(10)
      CUSTOM_ITEM_MAIN(10);
    #endif
    #if HAS_CUSTOM_ITEM_MAIN(11)
      CUSTOM_ITEM_MAIN(11);
    #endif
    #if HAS_CUSTOM_ITEM_MAIN(12)
      CUSTOM_ITEM_MAIN(12);
    #endif
    #if HAS_CUSTOM_ITEM_MAIN(13)
      CUSTOM_ITEM_MAIN(13);
    #endif
    #if HAS_CUSTOM_ITEM_MAIN(14)
      CUSTOM_ITEM_MAIN(14);
    #endif
    #if HAS_CUSTOM_ITEM_MAIN(15)
      CUSTOM_ITEM_MAIN(15);
    #endif
    #if HAS_CUSTOM_ITEM_MAIN(16)
      CUSTOM_ITEM_MAIN(16);
    #endif
    #if HAS_CUSTOM_ITEM_MAIN(17)
      CUSTOM_ITEM_MAIN(17);
    #endif
    #if HAS_CUSTOM_ITEM_MAIN(18)
      CUSTOM_ITEM_MAIN(18);
    #endif
    #if HAS_CUSTOM_ITEM_MAIN(19)
      CUSTOM_ITEM_MAIN(19);
    #endif
    #if HAS_CUSTOM_ITEM_MAIN(20)
      CUSTOM_ITEM_MAIN(20);
    #endif
    #if HAS_CUSTOM_ITEM_MAIN(21)
      CUSTOM_ITEM_MAIN(21);
    #endif
    #if HAS_CUSTOM_ITEM_MAIN(22)
      CUSTOM_ITEM_MAIN(22);
    #endif
    #if HAS_CUSTOM_ITEM_MAIN(23)
      CUSTOM_ITEM_MAIN(23);
    #endif
    #if HAS_CUSTOM_ITEM_MAIN(24)
      CUSTOM_ITEM_MAIN(24);
    #endif
    #if HAS_CUSTOM_ITEM_MAIN(25)
      CUSTOM_ITEM_MAIN(25);
    #endif
    END_MENU();
  }

#endif // CUSTOM_MENU_MAIN

#if ENABLED(ADVANCED_PAUSE_FEATURE)
  // This menu item is last with an encoder. Otherwise, somewhere in the middle.
  #if E_STEPPERS == 1 && DISABLED(FILAMENT_LOAD_UNLOAD_GCODES)
    #define FILAMENT_CHANGE_ITEM() YESNO_ITEM(MSG_FILAMENTCHANGE, menu_change_filament, nullptr, \
                                    GET_TEXT_F(MSG_FILAMENTCHANGE), (const char *)nullptr, F("?"))
  #else
    #define FILAMENT_CHANGE_ITEM() SUBMENU(MSG_FILAMENTCHANGE, menu_change_filament)
  #endif
#endif

#if ALL(HAS_UI_480x320, TOUCH_SCREEN, SDSUPPORT, LCD_BED_TRAMMING, LCD_BED_LEVELING, ADVANCED_PAUSE_FEATURE, FILAMENT_LOAD_UNLOAD_GCODES)
  #include "../tft/ghost5_ui.h"
  #include "../tft/ghost5_controls.h"
  #include "../../MarlinCore.h"

  static void classic_main();
  void menu_bed_leveling();

  static bool can_resume_job() {
    return print_job_timer.isPaused() && !card.flag.abort_sd_printing && !card.flag.saving && !card.flag.logging;
  }

  static bool job_active() {
    return printingIsActive() || printingIsPaused() || card.isFileOpen();
  }

  static void open_idle_menu(screenFunc_t screen) {
    if (job_active()) { ui.goto_screen(classic_main); return; }
    ui.push_current_screen();
    ui.goto_screen(screen);
  }

  // Keep the touch targets in sync when a move finishes or a remote job starts.
  static bool begin_section(MarlinImage title) {
    if (job_active()) { ui.goto_screen(classic_main); return false; }
    static bool was_busy;
    const bool busy = printer_busy();
    const bool draw = ui.should_draw() || was_busy != busy;
    was_busy = busy;
    ui.refresh(LCDVIEW_CALL_NO_REDRAW);
    if (draw) {
      touch.clear();
      Ghost5::section_header(title, ui.goto_previous_screen);
    }
    return draw;
  }

  #if ALL(EEPROM_SETTINGS, LCD_INFO_MENU, SOUND_MENU_ITEM, TOUCH_SCREEN_CALIBRATION) && DISABLED(SLIM_LCD_MENUS)
    #include "../../module/settings.h"

    void menu_advanced_settings();
    void menu_advanced_velocity();
    void menu_advanced_acceleration();
    void menu_advanced_steps_per_mm();
    void menu_advanced_jerk();
    void menu_advanced_input_shaping();
    void confirm_settings_reset();

    static void screen_and_sound() {
      if (!begin_section(imgGhostSetting0)) return;
      Ghost5::option(0, ui.sound_on ? imgGhostSoundOn : imgGhostSoundOff, []{
        ui.sound_on = !ui.sound_on;
        if (ui.sound_on) ui.chirp();
        ui.refresh();
      }, true, ui.sound_on ? COLOR_MENU_VALUE : COLOR_MENU_TEXT);
      Ghost5::option(2, imgGhostTouchSetup, printer_busy() ? nullptr : +[]{
        if (!printer_busy()) open_idle_menu(touch_screen_calibration);
      }, true);
    }

    static void axis_settings() {
      if (!begin_section(imgGhostSetting1)) return;
      Ghost5::option(0, imgGhostSpeed, []{ open_idle_menu(menu_advanced_velocity); });
      Ghost5::option(1, imgGhostAccel, []{ open_idle_menu(menu_advanced_acceleration); });
      Ghost5::option(2, imgGhostSteps, printer_busy() ? nullptr : +[]{
        if (!printer_busy()) open_idle_menu(menu_advanced_steps_per_mm);
      });
      #if HAS_CLASSIC_JERK
        Ghost5::option(3, imgGhostJerk, []{ open_idle_menu(menu_advanced_jerk); });
      #endif
      #if ENABLED(SHAPING_MENU)
        Ghost5::option(4, imgGhostShaping, printer_busy() ? nullptr : +[]{
          if (!printer_busy()) open_idle_menu(menu_advanced_input_shaping);
        }, true);
      #endif
    }

    static bool save_ok;

    static void save_result() {
      if (!ui.should_draw()) return;
      Ghost5::Service::message("Настройки", save_ok ? imgGhostServiceCheck : imgGhostListStop,
        save_ok ? "Настройки сохранены" : "Ошибка сохранения", nullptr,
        save_ok ? COLOR_MENU_VALUE : COLOR_CONTROL_CANCEL);
      Ghost5::Service::done(ui.goto_previous_screen);
    }

    static void confirm_save() {
      if (job_active()) { ui.return_to_status(); return; }
      if (!ui.should_draw()) return;
      using namespace Ghost5;
      Service::message("Настройки", imgGhostServiceSave, "Сохранить настройки?", "Сохранятся после перезапуска");
      control(12, 256, 224, 52, "Отмена", BACK);
      control(244, 256, 224, 52, "Сохранить", BUTTON, (intptr_t)+[]{
        if (job_active()) { ui.return_to_status(); return; }
        save_ok = settings.save();
        ui.completion_feedback(save_ok);
        ui.goto_screen(save_result);
      }, COLOR_MENU_VALUE);
    }

    static void settings_tiles() {
      if (job_active()) { ui.goto_screen(classic_main); return; }
      if (ui.should_draw()) {
        touch.clear();
        Ghost5::section_header(imgGhostSettingsTitle, ui.goto_previous_screen);
        Ghost5::setting(0, []{ open_idle_menu(screen_and_sound); });
        Ghost5::setting(1, []{ open_idle_menu(axis_settings); });
        Ghost5::setting(2, []{ open_idle_menu(menu_advanced_settings); });
        Ghost5::setting(3, []{ open_idle_menu(menu_info); });
        Ghost5::setting(4, []{ open_idle_menu(confirm_save); });
        Ghost5::setting(5, []{ open_idle_menu(confirm_settings_reset); });
      }
      ui.refresh(LCDVIEW_CALL_NO_REDRAW);
    }
  #else
    static constexpr screenFunc_t settings_tiles = menu_configuration;
  #endif

  static void calibration_tiles() {
    if (!begin_section(imgGhostLabel4)) return;
    Ghost5::option(0, imgGhostCorners, []{ open_idle_menu(_lcd_level_bed_corners); }, true);
    Ghost5::option(2, imgGhostMesh, []{ open_idle_menu(menu_bed_leveling); }, true);
  }

  void menu_main() {
    if (job_active()) { ui.goto_screen(classic_main); return; }
    if (ui.should_draw()) {
      touch.clear();
      Ghost5::header([]{ ui.return_to_status(); }, []{ open_idle_menu(classic_main); });
      Ghost5::tile(0, []{
        if (card.isMounted()) open_idle_menu(MEDIA_MENU_GATEWAY);
        else open_idle_menu(classic_main);
      });
      Ghost5::tile(1, []{ open_idle_menu(TERN(GHOST5_CONTROLS, Ghost5::heating, menu_temperature)); });
      Ghost5::tile(2, []{ open_idle_menu(TERN(GHOST5_CONTROLS, Ghost5::movement, menu_motion)); });
      Ghost5::tile(3, []{ open_idle_menu(TERN(GHOST5_CONTROLS, Ghost5::filament, menu_change_filament)); });
      Ghost5::tile(4, []{ open_idle_menu(calibration_tiles); });
      Ghost5::tile(5, []{ open_idle_menu(settings_tiles); });
    }
    // Switch to job controls if a remote print starts while the menu is open.
    ui.refresh(LCDVIEW_CALL_NO_REDRAW);
  }

  static void classic_main() {
#else
  void menu_main() {
#endif
  const bool busy = printingIsActive()
    #if ENABLED(SDSUPPORT)
      , card_detected = card.isMounted()
      , card_open = card_detected && card.isFileOpen()
    #endif
  ;

  START_MENU();
  BACK_ITEM(MSG_INFO_SCREEN);

  #if ENABLED(SDSUPPORT) && !defined(MEDIA_MENU_AT_TOP) && !HAS_ENCODER_WHEEL
    #define MEDIA_MENU_AT_TOP
  #endif

  if (busy) {
    #if MACHINE_CAN_PAUSE
      ACTION_ITEM(MSG_PAUSE_PRINT, ui.pause_print);
    #endif
    #if MACHINE_CAN_STOP
      SUBMENU(MSG_STOP_PRINT, []{
        MenuItem_confirm::select_screen(
          GET_TEXT_F(MSG_BUTTON_STOP), GET_TEXT_F(MSG_BACK),
          ui.abort_print, nullptr,
          GET_TEXT_F(MSG_STOP_PRINT), (const char *)nullptr, F("?")
        );
      });
    #endif

    #if ENABLED(GCODE_REPEAT_MARKERS)
      if (repeat.is_active())
        ACTION_ITEM(MSG_END_LOOPS, repeat.cancel);
    #endif

    SUBMENU(MSG_TUNE, menu_tune);

    #if ENABLED(CANCEL_OBJECTS) && DISABLED(SLIM_LCD_MENUS)
      SUBMENU(MSG_CANCEL_OBJECT, []{ editable.int8 = -1; ui.goto_screen(menu_cancelobject); });
    #endif
  }
  else {
    #if BOTH(SDSUPPORT, MEDIA_MENU_AT_TOP)
      // BEGIN MEDIA MENU
      #if ENABLED(MENU_ADDAUTOSTART)
        ACTION_ITEM(MSG_RUN_AUTO_FILES, card.autofile_begin); // Run Auto Files
      #endif

      if (card_detected) {
        if (!card_open) {
          #if HAS_SD_DETECT
            GCODES_ITEM(MSG_CHANGE_MEDIA, F("M21" TERN_(MULTI_VOLUME, "S"))); // M21 Change Media
            #if ENABLED(MULTI_VOLUME)
              GCODES_ITEM(MSG_ATTACH_USB_MEDIA, F("M21U")); // M21 Attach USB Media
            #endif
          #else                                             // - or -
            ACTION_ITEM(MSG_RELEASE_MEDIA, []{              // M22 Release Media
              queue.inject(F("M22"));
              #if ENABLED(TFT_COLOR_UI)
                // Menu display issue on item removal with multi language selection menu
                if (encoderTopLine > 0) encoderTopLine--;
                ui.refresh(LCDVIEW_CALL_REDRAW_NEXT);
              #endif
            });
          #endif
          SUBMENU(MSG_MEDIA_MENU, MEDIA_MENU_GATEWAY);      // Media Menu (or Password First)
        }
      }
      else {
        #if HAS_SD_DETECT
          ACTION_ITEM(MSG_NO_MEDIA, nullptr);               // "No Media"
        #else
          GCODES_ITEM(MSG_ATTACH_MEDIA, F("M21" TERN_(MULTI_VOLUME, "S"))); // M21 Attach Media
          #if ENABLED(MULTI_VOLUME)
            GCODES_ITEM(MSG_ATTACH_USB_MEDIA, F("M21U"));   // M21 Attach USB Media
          #endif
        #endif
      }
      // END MEDIA MENU
    #endif

    #ifdef GHOST5_MENU
      if (can_resume_job())
        ACTION_ITEM(MSG_RESUME_PRINT, []{ if (can_resume_job()) ui.resume_print(); });
    #else
      if (TERN0(MACHINE_CAN_PAUSE, printingIsPaused()))
        ACTION_ITEM(MSG_RESUME_PRINT, ui.resume_print);
    #endif

    #if ENABLED(HOST_START_MENU_ITEM) && defined(ACTION_ON_START)
      ACTION_ITEM(MSG_HOST_START_PRINT, hostui.start);
    #endif

    #if ENABLED(PREHEAT_SHORTCUT_MENU_ITEM)
      SUBMENU(MSG_PREHEAT_CUSTOM, menu_preheat_only);
    #endif

    SUBMENU(MSG_MOTION, menu_motion);
  }

  #if BOTH(ADVANCED_PAUSE_FEATURE, DISABLE_ENCODER)
    FILAMENT_CHANGE_ITEM();
  #endif

  #if HAS_CUTTER
    SUBMENU(MSG_CUTTER(MENU), STICKY_SCREEN(menu_spindle_laser));
  #endif

  #if HAS_TEMPERATURE
    SUBMENU(MSG_TEMPERATURE, menu_temperature);
  #endif

  #if HAS_POWER_MONITOR
    SUBMENU(MSG_POWER_MONITOR, menu_power_monitor);
  #endif

  #if ENABLED(MIXING_EXTRUDER)
    SUBMENU(MSG_MIXER, menu_mixer);
  #endif

  #if ENABLED(MMU2_MENUS)
    if (!busy) SUBMENU(MSG_MMU2_MENU, menu_mmu2);
  #endif

  SUBMENU(MSG_CONFIGURATION, menu_configuration);

  #if ENABLED(CUSTOM_MENU_MAIN)
    if (TERN1(CUSTOM_MENU_MAIN_ONLY_IDLE, !busy)) {
      #ifdef CUSTOM_MENU_MAIN_TITLE
        SUBMENU_F(F(CUSTOM_MENU_MAIN_TITLE), custom_menus_main);
      #else
        SUBMENU(MSG_CUSTOM_COMMANDS, custom_menus_main);
      #endif
    }
  #endif

  #if ENABLED(LCD_INFO_MENU)
    SUBMENU(MSG_INFO_MENU, menu_info);
  #endif

  #if EITHER(LED_CONTROL_MENU, CASE_LIGHT_MENU)
    SUBMENU(MSG_LEDS, menu_led);
  #endif

  //
  // Switch power on/off
  //
  #if ENABLED(PSU_CONTROL)
    if (powerManager.psu_on)
      #if ENABLED(PS_OFF_CONFIRM)
        CONFIRM_ITEM(MSG_SWITCH_PS_OFF,
          MSG_YES, MSG_NO,
          ui.poweroff, nullptr,
          GET_TEXT_F(MSG_SWITCH_PS_OFF), (const char *)nullptr, F("?")
        );
      #else
        ACTION_ITEM(MSG_SWITCH_PS_OFF, ui.poweroff);
      #endif
    else
      GCODES_ITEM(MSG_SWITCH_PS_ON, F("M80"));
  #endif

  #if ENABLED(SDSUPPORT) && DISABLED(MEDIA_MENU_AT_TOP)
    // BEGIN MEDIA MENU
    #if ENABLED(MENU_ADDAUTOSTART)
      ACTION_ITEM(MSG_RUN_AUTO_FILES, card.autofile_begin); // Run Auto Files
    #endif

    if (card_detected) {
      if (!card_open) {
        #if HAS_SD_DETECT
          GCODES_ITEM(MSG_CHANGE_MEDIA, F("M21" TERN_(MULTI_VOLUME, "S"))); // M21 Change Media
          #if ENABLED(MULTI_VOLUME)
            GCODES_ITEM(MSG_ATTACH_USB_MEDIA, F("M21U")); // M21 Attach USB Media
          #endif
        #else                                             // - or -
          ACTION_ITEM(MSG_RELEASE_MEDIA, []{              // M22 Release Media
            queue.inject(F("M22"));
            #if ENABLED(TFT_COLOR_UI)
              // Menu display issue on item removal with multi language selection menu
              if (encoderTopLine > 0) encoderTopLine--;
              ui.refresh(LCDVIEW_CALL_REDRAW_NEXT);
            #endif
          });
        #endif
        SUBMENU(MSG_MEDIA_MENU, MEDIA_MENU_GATEWAY);      // Media Menu (or Password First)
      }
    }
    else {
      #if HAS_SD_DETECT
        ACTION_ITEM(MSG_NO_MEDIA, nullptr);               // "No Media"
      #else
        GCODES_ITEM(MSG_ATTACH_MEDIA, F("M21" TERN_(MULTI_VOLUME, "S"))); // M21 Attach Media
        #if ENABLED(MULTI_VOLUME)
          GCODES_ITEM(MSG_ATTACH_USB_MEDIA, F("M21U"));   // M21 Attach USB Media
        #endif
      #endif
    }
    // END MEDIA MENU
  #endif

  #if HAS_SERVICE_INTERVALS
    static auto _service_reset = [](const int index) {
      print_job_timer.resetServiceInterval(index);
      ui.completion_feedback();
      ui.reset_status();
      ui.return_to_status();
    };
    #if SERVICE_INTERVAL_1 > 0
      CONFIRM_ITEM_F(F(SERVICE_NAME_1),
        MSG_BUTTON_RESET, MSG_BUTTON_CANCEL,
        []{ _service_reset(1); }, nullptr,
        GET_TEXT_F(MSG_SERVICE_RESET), F(SERVICE_NAME_1), F("?")
      );
    #endif
    #if SERVICE_INTERVAL_2 > 0
      CONFIRM_ITEM_F(F(SERVICE_NAME_2),
        MSG_BUTTON_RESET, MSG_BUTTON_CANCEL,
        []{ _service_reset(2); }, nullptr,
        GET_TEXT_F(MSG_SERVICE_RESET), F(SERVICE_NAME_2), F("?")
      );
    #endif
    #if SERVICE_INTERVAL_3 > 0
      CONFIRM_ITEM_F(F(SERVICE_NAME_3),
        MSG_BUTTON_RESET, MSG_BUTTON_CANCEL,
        []{ _service_reset(3); }, nullptr,
        GET_TEXT_F(MSG_SERVICE_RESET), F(SERVICE_NAME_3), F("?")
      );
    #endif
  #endif

  #if HAS_GAMES && DISABLED(LCD_INFO_MENU)
    #if ENABLED(GAMES_EASTER_EGG)
      SKIP_ITEM();
      SKIP_ITEM();
      SKIP_ITEM();
    #endif
    // Game sub-menu or the individual game
    {
      SUBMENU(
        #if HAS_GAME_MENU
          MSG_GAMES, menu_game
        #elif ENABLED(MARLIN_BRICKOUT)
          MSG_BRICKOUT, brickout.enter_game
        #elif ENABLED(MARLIN_INVADERS)
          MSG_INVADERS, invaders.enter_game
        #elif ENABLED(MARLIN_SNAKE)
          MSG_SNAKE, snake.enter_game
        #elif ENABLED(MARLIN_MAZE)
          MSG_MAZE, maze.enter_game
        #endif
      );
    }
  #endif

  #if HAS_MULTI_LANGUAGE
    SUBMENU(LANGUAGE, menu_language);
  #endif

  #if ENABLED(HOST_SHUTDOWN_MENU_ITEM) && defined(SHUTDOWN_ACTION)
    SUBMENU(MSG_HOST_SHUTDOWN, []{
      MenuItem_confirm::select_screen(
        GET_TEXT_F(MSG_BUTTON_PROCEED), GET_TEXT_F(MSG_BUTTON_CANCEL),
        []{ ui.return_to_status(); hostui.shutdown(); }, nullptr,
        GET_TEXT_F(MSG_HOST_SHUTDOWN), (const char *)nullptr, F("?")
      );
    });
  #endif

  #if ENABLED(ADVANCED_PAUSE_FEATURE) && DISABLED(DISABLE_ENCODER)
    FILAMENT_CHANGE_ITEM();
  #endif

  END_MENU();
}

#endif // HAS_MARLINUI_MENU
