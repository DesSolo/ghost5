#pragma once

#include "ghost5_ui.h"
#include "../../sd/cardreader.h"

void lcd_sd_updir();
void menu_advanced_temperature();
void menu_advanced_jerk();
void menu_advanced_input_shaping();

void menu_media_filelist();
void menu_tune();
void menu_temperature();
void menu_info();
void menu_info_printer();
void menu_info_board();
void menu_info_thermistors();
void menu_info_stats();
void menu_advanced_settings();
void menu_advanced_velocity();
void menu_advanced_acceleration();
void menu_advanced_steps_per_mm();
void menu_bed_leveling();
void menu_motion();
void menu_configuration();
void menu_advanced_filament();
void menu_change_filament();
void menu_preheat_m();
void _menu_configuration_preheat_settings();
void menu_edit_mesh();
void menu_config_retract();
void menu_language();
void menu_cancelobject();
void menu_job_recovery();

namespace Ghost5 {
  bool list_active = false;
  static int row_y(uint8_t row) { return 53 + row * 50; }
  static int text_y() { return (43 - tft_string.font_height()) / 2; }

  static bool browsing_files() {
    return ui.currentScreen == menu_media || ui.currentScreen == menu_media_filelist;
  }

  static const char *list_title() {
    const auto s = ui.currentScreen;
    if (browsing_files()) return "Файлы на SD";
    if (s == menu_tune) return "Настроить печать";
    if (s == menu_motion) return "Движение";
    if (s == menu_configuration) return "Настройки";
    if (s == menu_advanced_filament) return "Параметры филамента";
    if (s == menu_change_filament) return "Филамент";
    if (s == menu_preheat_m) return "Нагрев";
    if (s == _menu_configuration_preheat_settings) return "Профиль нагрева";
    #if ENABLED(MESH_EDIT_MENU)
      if (s == menu_edit_mesh) return "Правка сетки";
    #endif
    #if ENABLED(FWRETRACT)
      if (s == menu_config_retract) return "Откат";
    #endif
    #if HAS_MULTI_LANGUAGE
      if (s == menu_language) return "Язык";
    #endif
    #if ENABLED(CANCEL_OBJECTS)
      if (s == menu_cancelobject) return "Отмена объекта";
    #endif
    #if ENABLED(POWER_LOSS_RECOVERY)
      if (s == menu_job_recovery) return "Восстановление печати";
    #endif
    #if HAS_CLASSIC_JERK
      if (s == menu_advanced_jerk) return "Рывок";
    #endif
    #if ENABLED(SHAPING_MENU)
      if (s == menu_advanced_input_shaping) return "Input Shaping";
    #endif
    if (s == menu_temperature || s == menu_advanced_temperature) return "Температура";
    if (s == menu_advanced_settings) return "Расширенные";
    if (s == menu_advanced_velocity) return "Макс. скорость";
    if (s == menu_advanced_acceleration) return "Ускорение";
    if (s == menu_advanced_steps_per_mm) return "Шаги на мм";
    if (s == menu_bed_leveling) return "Сетка стола";
    if (s == menu_info || s == menu_info_printer) return "О принтере";
    if (s == menu_info_board) return "Плата";
    if (s == menu_info_thermistors) return "Термисторы";
    #if ENABLED(PRINTCOUNTER)
      if (s == menu_info_stats) return "Статистика";
    #endif
    return "Ещё";
  }

  void begin_list() {
    touch.clear();
    draw_menu_navigation = true;
    back_button([]{
      if (browsing_files() && card.isMounted() && !card.flag.workDirIsRoot) lcd_sd_updir();
      else ui.goto_previous_screen();
    });
    tft.canvas(120, 0, 348, 52);
    tft.set_background(COLOR_BACKGROUND);
    tft_string.set(list_title());
    tft_string.fit_width(344);
    tft.add_text(348 - tft_string.width(), 11, COLOR_MENU_TEXT, tft_string);
  }

  static void page(int direction) {
    const int next = encoderTopLine + direction * rows;
    if (next < 0 || next >= screen_items) return;
    ui.encoderPosition = next * ENCODER_STEPS_PER_MENU_ITEM;
    ui.refresh();
  }

  void navigation() {
    // The menu count is final only after END_MENU. Erase unused rows on short pages.
    const int used = _MAX(0, screen_items - encoderTopLine);
    if (used < rows) {
      const int y = row_y(used);
      tft.canvas(12, y, 456, 253 - y);
      tft.set_background(COLOR_BACKGROUND);
      if (!used) {
        tft_string.set("Список пуст");
        tft.add_text(tft_string.center(456), 80, 0xBE5A, tft_string);
      }
    }
    const auto arrow = [](int x, MarlinImage img, bool active, screenFunc_t action) {
      rounded_panel(x, 258, 180, 50, COLOR_SELECTION_BG);
      sprite(78, 13, img, active ? COLOR_MENU_VALUE : COLOR_CONTROL_DISABLED, COLOR_SELECTION_BG);
      if (active) touch.add_control(BUTTON, x, 258, 180, 50, (intptr_t)action);
    };
    arrow(12, imgGhostListLeft, encoderTopLine > 0, []{ page(-1); });
    arrow(288, imgGhostListRight, used > rows, []{ page(1); });
    char count[16];
    const uint16_t current = encoderTopLine / rows + 1, pages = _MAX(1, (screen_items + rows - 1) / rows);
    snprintf(count, sizeof(count), "%u / %u", unsigned(current), unsigned(pages));
    tft.canvas(192, 258, 96, 50);
    tft.set_background(COLOR_BACKGROUND);
    tft_string.set(count);
    tft.add_text(tft_string.center(96), 10, 0xBE5A, tft_string);
  }

  static MarlinImage row_icon(FSTR_P label) {
    if (!label) return noImage;
    if (!strcmp(FTOP(label), GET_TEXT(MSG_NOZZLE))) return imgGhostTherm;
    if (!strcmp(FTOP(label), GET_TEXT(MSG_BED))) return imgGhostBed;
    if (!strcmp(FTOP(label), GET_TEXT(MSG_SPEED))) return imgGhostListSpeed;
    if (!strcmp(FTOP(label), GET_TEXT(MSG_FAN_SPEED))) return imgGhostListFan;
    if (!strcmp(FTOP(label), GET_TEXT(MSG_FLOW))) return imgGhostListFlow;
    return noImage;
  }

  static MarlinImage action_icon(FSTR_P label) {
    const char *text = FTOP(label);
    if (!text) return noImage;
    if (!strcmp(text, GET_TEXT(MSG_MOTION)) || !strcmp(text, GET_TEXT(MSG_MOVE_AXIS))) return imgGhostMove;
    if (!strcmp(text, GET_TEXT(MSG_AUTO_HOME)) || !strcmp(text, GET_TEXT(MSG_AUTO_HOME_A))) return imgGhostJogHome;
    if (!strcmp(text, GET_TEXT(MSG_TEMPERATURE)) || !strcmp(text, GET_TEXT(MSG_PREHEAT_M))
        || !strcmp(text, GET_TEXT(MSG_PREHEAT_M_SETTINGS))) return imgGhostHeat;
    if (!strcmp(text, GET_TEXT(MSG_BED_LEVELING)) || !strcmp(text, GET_TEXT(MSG_LEVEL_BED))
        || !strcmp(text, GET_TEXT(MSG_BED_TRAMMING))) return imgGhostLevel;
    if (!strcmp(text, GET_TEXT(MSG_EDIT_MESH))) return imgGhostGrid;
    if (!strcmp(text, GET_TEXT(MSG_CONFIGURATION)) || !strcmp(text, GET_TEXT(MSG_ADVANCED_SETTINGS))
        || !strcmp(text, GET_TEXT(MSG_TUNE)) || !strcmp(text, GET_TEXT(MSG_STEPS_PER_MM))) return imgGhostSliders;
    if (!strcmp(text, GET_TEXT(MSG_MEDIA_MENU))) return imgGhostPrint;
    if (!strcmp(text, GET_TEXT(MSG_FILAMENT)) || !strcmp(text, GET_TEXT(MSG_FILAMENTCHANGE))
        || !strcmp(text, GET_TEXT(MSG_RETRACT))) return imgGhostSpool;
    if (!strcmp(text, GET_TEXT(MSG_MAX_SPEED)) || !strcmp(text, GET_TEXT(MSG_ACCELERATION))) return imgGhostListSpeed;
    if (!strcmp(text, GET_TEXT(MSG_STOP_PRINT)) || !strcmp(text, GET_TEXT(MSG_RESTORE_DEFAULTS))) return imgGhostListStop;
    if (!strcmp(text, GET_TEXT(MSG_STORE_EEPROM))) return imgGhostListSave;
    if (!strcmp(text, GET_TEXT(MSG_LOAD_EEPROM))) return imgGhostListFolder;
    if (!strcmp(text, GET_TEXT(MSG_INFO_MENU)) || !strcmp(text, GET_TEXT(MSG_INFO_PRINTER_MENU))
        || !strcmp(text, GET_TEXT(MSG_INFO_BOARD_MENU)) || !strcmp(text, GET_TEXT(MSG_INFO_STATS_MENU))
        || !strcmp(text, GET_TEXT(MSG_INFO_THERMISTOR_MENU))) return imgGhostListInfo;
    return noImage;
  }

  static void list_row(uint8_t row, MarlinImage icon) {
    const int y = row_y(row);
    rounded_panel(12, y, 456, 43, COLOR_SELECTION_BG);
    if (icon != noImage)
      sprite(26 - Images[icon].width / 2, (43 - Images[icon].height) / 2, icon,
             icon == imgGhostListStop ? COLOR_CONTROL_CANCEL : COLOR_MENU_VALUE, COLOR_SELECTION_BG);
    sprite(422, 9, imgGhostListRight, 0xBE5A, COLOR_SELECTION_BG);
    touch.add_control(MENU_CLICK, 12, y, 456, 43, encoderTopLine + row);
  }

  static void row_label(bool icon, int right = 422) {
    const int left = icon ? 52 : 14;
    tft_string.fit_width(right - left - 14);
    tft.add_text(left, text_y(), COLOR_MENU_TEXT, tft_string, right - left - 10);
  }
}
