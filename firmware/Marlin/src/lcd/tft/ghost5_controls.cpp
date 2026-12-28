#include "ghost5_controls.h"

#ifdef GHOST5_CONTROLS

#include "ghost5_ui.h"
#include "../marlinui.h"
#include "../../MarlinCore.h"
#include "../../module/temperature.h"
#include "../../module/motion.h"
#include "../../module/planner.h"
#include "../../module/stepper.h"
#include "../../feature/pause.h"
#include "../../module/printcounter.h"
#if HAS_FILAMENT_SENSOR
  #include "../../feature/runout.h"
#endif
#include "../../gcode/queue.h"
#include "../../sd/cardreader.h"

namespace Ghost5 {
  constexpr uint16_t accent = COLOR_MENU_VALUE, ink = COLOR_MENU_TEXT, panel = COLOR_SELECTION_BG;
  static uint8_t material = 1;
  // Keep the V88 settings record and both existing M145 indices unchanged.
  static preheat_t pla = { 200, 60, 0 };
  static preheat_t &preset(uint8_t i) { return i ? ui.material_preset[i-1] : pla; }
  static const char *name(uint8_t i) { return i == 0 ? "PLA" : i == 1 ? "PETG" : "ABS"; }
  static bool job() { return printingIsActive() || printingIsPaused() || card.isFileOpen(); }

  static void push(screenFunc_t screen) {
    ui.push_current_screen();
    ui.goto_screen(screen);
  }

  static void text(int w, int y, const char *str, uint16_t color = ink) {
    tft_string.set(str);
    tft.add_text(tft_string.center(w), y, color, tft_string);
  }

  static void key(int x, int y, int w, int h, const char *str, screenFunc_t action,
                  uint16_t bg = panel, uint16_t color = ink) {
    rounded_panel(x, y, w, h, bg);
    text(w, (h - tft_string.font_height()) / 2, str, color);
    if (action) touch.add_control(BUTTON, x, y, w, h, (intptr_t)action);
  }

  static void title(const char *str) {
    touch.clear();
    key(12, 4, 104, 44, "Назад", ui.goto_previous_screen);
    tft.canvas(120, 0, 348, 52);
    tft.set_background(COLOR_BACKGROUND);
    tft_string.set(str);
    tft.add_text(348 - tft_string.width(), 11, ink, tft_string);
  }

  enum Field : uint8_t { Nozzle, Bed, Rate, Fan, ProfileNozzle, ProfileBed };
  static Field field;
  static int16_t original, draft, increment;
  static bool editing_job;

  static int limit() {
    switch (field) {
      case Rate: return 999;
      case Fan: return 100;
      case Bed: case ProfileBed: return BED_MAX_TARGET;
      default: return thermalManager.hotend_max_target(0);
    }
  }

  static int minimum() {
    if (field == Rate) return 10;
    if (field == ProfileNozzle) return _MAX(EXTRUDE_MINTEMP, thermalManager.extrude_min_temp);
    return 0;
  }

  static void change(int delta) {
    draft = constrain(draft + delta, minimum(), limit());
    ui.refresh();
  }

  static void apply() {
    if (editing_job != job()) { ui.return_to_status(); return; }
    change(0);
    switch (field) {
      case Nozzle: thermalManager.setTargetHotend(draft, 0); break;
      case Bed: thermalManager.setTargetBed(draft); break;
      case Rate: feedrate_percentage = draft; break;
      case Fan: thermalManager.set_fan_speed(0, (draft * 255 + 50) / 100); break;
      case ProfileNozzle: preset(material).hotend_temp = draft; break;
      case ProfileBed: preset(material).bed_temp = draft; break;
    }
    ui.goto_previous_screen();
  }

  static void editor() {
    if (!ui.should_draw()) return;
    touch.clear();
    char buf[48];
    const char *label = field == Rate ? "Скорость" : field == Fan ? "Обдув"
                      : field == Bed || field == ProfileBed ? "Стол" : "Сопло";
    const char *unit = field == Rate || field == Fan ? "%" : LCD_STR_DEGREE "C";
    snprintf(buf, sizeof(buf), "%s   Было %d %s", label, original, unit);
    tft.canvas(0, 0, 480, 52);
    tft.set_background(COLOR_BACKGROUND);
    text(480, 11, buf);
    key(12, 62, 96, 93, "-", []{ change(-increment); });
    key(372, 62, 96, 93, "+", []{ change(increment); });
    snprintf(buf, sizeof(buf), "%d %s", draft, unit);
    tft.canvas(108, 62, 264, 93);
    tft.set_background(COLOR_BACKGROUND);
    text(264, 31, buf, accent);
    const auto step = [](int x, int n, screenFunc_t cb) {
      char s[10];
      snprintf(s, sizeof(s), "+/- %d", n);
      key(x, 173, 146, 57, s, cb, increment == n ? accent : panel, increment == n ? COLOR_BACKGROUND : ink);
    };
    step(12, 1, []{ increment = 1; ui.refresh(); });
    step(167, 5, []{ increment = 5; ui.refresh(); });
    step(322, 10, []{ increment = 10; ui.refresh(); });
    key(12, 246, 224, 62, "Отмена", ui.goto_previous_screen);
    key(244, 246, 224, 62, "Применить", apply, accent, COLOR_BACKGROUND);
  }

  static void edit(Field what, int n) {
    field = what;
    original = draft = n;
    increment = 5;
    editing_job = job();
    push(editor);
  }
  void edit_nozzle() { edit(Nozzle, thermalManager.degTargetHotend(0)); }
  void edit_bed() { edit(Bed, thermalManager.degTargetBed()); }
  void edit_speed() { edit(Rate, feedrate_percentage); }
  void edit_fan() { edit(Fan, (thermalManager.fan_speed[0] * 100U + 127) / 255); }

  static void choose(uint8_t i) {
    if (job() || !IsRunning()) return;
    material = i;
    if (ui.currentScreen == heating) {
      thermalManager.setTargetHotend(preset(i).hotend_temp, 0);
      thermalManager.setTargetBed(preset(i).bed_temp);
    }
    ui.refresh();
  }

  static void materials(int y, bool show_temps) {
    static const screenFunc_t actions[] = { []{ choose(0); }, []{ choose(1); }, []{ choose(2); } };
    for (uint8_t i = 0; i < 3; ++i) {
      const auto &p = preset(i);
      const bool active = show_temps ? p.hotend_temp == thermalManager.degTargetHotend(0)
                                    && p.bed_temp == thermalManager.degTargetBed() : material == i;
      const int x = 12 + i * 155, h = show_temps ? 80 : 56;
      rounded_panel(x, y, 146, h, active ? accent : panel);
      text(146, show_temps ? 6 : 12, name(i), active ? COLOR_BACKGROUND : ink);
      if (show_temps) {
        char buf[16];
        snprintf(buf, sizeof(buf), "%d/%d", p.hotend_temp, p.bed_temp);
        text(146, 41, buf, active ? COLOR_BACKGROUND : ink);
      }
      touch.add_control(BUTTON, x, y, 146, h, (intptr_t)actions[i]);
    }
  }

  static void profiles() {
    if (job()) { ui.return_to_status(); return; }
    if (!ui.should_draw()) return;
    title("Профили");
    materials(53, false);
    for (uint8_t i = 0; i < 2; ++i) {
      char buf[32];
      snprintf(buf, sizeof(buf), "%s %d" LCD_STR_DEGREE "C", i ? "Стол" : "Сопло",
               i ? preset(material).bed_temp : preset(material).hotend_temp);
      key(12 + i * 232, 119, 224, 88, buf, i
          ? +[]{ edit(ProfileBed, preset(material).bed_temp); }
          : +[]{ edit(ProfileNozzle, preset(material).hotend_temp); });
    }
    key(12, 225, 456, 83, "Готово", ui.goto_previous_screen, accent, COLOR_BACKGROUND);
  }

  static bool refresh_temperature() {
    static millis_t next;
    if (job()) { ui.return_to_status(); return false; }
    const millis_t now = millis();
    const bool redraw = ui.should_draw() || ELAPSED(now, next);
    ui.refresh(LCDVIEW_CALL_NO_REDRAW);
    if (redraw) next = now + 500;
    return redraw;
  }

  void heating() {
    if (!refresh_temperature()) return;
    title("Нагрев");
    for (int i = 0; i < 2; ++i) {
      const int actual = i ? thermalManager.wholeDegBed() : thermalManager.wholeDegHotend(0);
      const int target = i ? thermalManager.degTargetBed() : thermalManager.degTargetHotend(0);
      char buf[32];
      if (target) snprintf(buf, sizeof(buf), "%d / %d" LCD_STR_DEGREE "C", actual, target);
      else snprintf(buf, sizeof(buf), "%d" LCD_STR_DEGREE " / выкл.", actual);
      const int x = 12 + i * 232;
      rounded_panel(x, 53, 224, 96, panel);
      sprite(18, 12, i ? imgGhostBed : imgGhostTherm, accent, panel);
      sprite(48, 12, i ? imgGhostPlate : imgGhostNozzle, ink, panel);
      text(224, 51, buf, !target ? ink : actual < target-1 ? 0xFD6C : actual > target+1 ? 0x865F : accent);
      touch.add_control(BUTTON, x, 53, 224, 96, (intptr_t)(i ? edit_bed : edit_nozzle));
    }
    materials(158, true);
    key(12, 247, 224, 61, "Охладить", []{
      if (!job()) { thermalManager.setTargetHotend(0, 0); thermalManager.setTargetBed(0); ui.refresh(); }
    });
    key(244, 247, 224, 61, "Профили", []{ push(profiles); });
  }

  enum Operation : uint8_t { Load, Unload, Swap };
  enum Stage : uint8_t { Off, Heat, Retract, CoolTip, ShapeTip, Pull, Remove, Insert, Feed, Purge, Extra };
  static Operation operation;
  static Stage stage;
  static int16_t previous_target, target;
  static uint32_t extra_mm;
  static float remaining, total;
  static millis_t deadline, tip_ready;
  static bool cancel;
  static void wizard();

  static void enter(Stage next, float length = 0) {
    stage = next;
    remaining = total = length;
    deadline = millis() + 300000UL;
    if (next == CoolTip) tip_ready = millis() + FILAMENT_UNLOAD_PURGE_DELAY;
    ui.refresh();
  }

  // Only the planner sees the wizard's temporary E coordinate. Drain its
  // short lookahead before handing E back to G-code or changing stages.
  static float e_offset;
  static void drain_feed() {
    if (!e_offset) return;
    planner.synchronize();
    sync_plan_position_e();
    e_offset = 0;
  }

  static void finish() {
    drain_feed();
    stage = Off;
    // M23 alone makes IS_SD_PAUSED true. An open file doesn't own the heater.
    const bool printing = printingIsActive() || print_job_timer.isPaused() || did_pause_print;
    if (!printing && IsRunning() && thermalManager.degTargetHotend(0) == target)
      thermalManager.setTargetHotend(previous_target, 0);
    if (ui.currentScreen == wizard) ui.goto_previous_screen_no_defer();
  }

  static void start(Operation op) {
    if (stage != Off || job() || printer_busy() || !IsRunning()) return;
    operation = op;
    extra_mm = 0;
    target = preset(material).hotend_temp;
    if (target < _MAX(EXTRUDE_MINTEMP, thermalManager.extrude_min_temp)
        || target > thermalManager.hotend_max_target(0)) {
      ui.set_status("Проверьте температуру");
      ui.return_to_status();
      return;
    }
    cancel = false;
    previous_target = thermalManager.degTargetHotend(0);
    thermalManager.setTargetHotend(target, 0);
    enter(Heat);
    push(wizard);
    ui.defer_status_screen();
  }

  static void operation_key(int x, MarlinImage arrow, MarlinImage label, screenFunc_t action, bool primary) {
    const uint16_t bg = primary ? accent : panel;
    rounded_panel(x, 185, 146, 123, bg);
    sprite(55, 25, arrow, primary ? COLOR_BACKGROUND : accent, bg);
    sprite(11, 72, label, primary ? COLOR_BACKGROUND : ink, bg);
    touch.add_control(BUTTON, x, 185, 146, 123, (intptr_t)action);
  }

  void filament() {
    if (!refresh_temperature()) return;
    title("Филамент");
    materials(53, false);
    char buf[40];
    snprintf(buf, sizeof(buf), "Сопло  %d / %d" LCD_STR_DEGREE "C", thermalManager.wholeDegHotend(0), preset(material).hotend_temp);
    key(12, 118, 456, 58, buf, nullptr);
    operation_key(12, imgGhostLoad, imgGhostLoadText, []{ start(Load); }, true);
    operation_key(167, imgGhostUnload, imgGhostUnloadText, []{ start(Unload); }, false);
    operation_key(322, imgGhostSwap, imgGhostSwapText, []{ start(Swap); }, false);
  }

  static void wizard() {
    static millis_t next;
    const millis_t now = millis();
    const bool redraw = ui.should_draw() || ELAPSED(now, next);
    ui.refresh(LCDVIEW_CALL_NO_REDRAW);
    if (!redraw) return;
    next = now + 500;
    touch.clear();
    tft.canvas(0, 0, 480, 320);
    tft.set_background(COLOR_BACKGROUND);
    char buf[56];
    snprintf(buf, sizeof(buf), "%s   %s", operation == Load ? "Загрузка" : operation == Unload ? "Выгрузка" : "Замена", name(material));
    text(480, 10, buf);
    snprintf(buf, sizeof(buf), "Сопло  %d / %d" LCD_STR_DEGREE "C", thermalManager.wholeDegHotend(0), target);
    text(480, 69, buf, accent);
    const char *caption = stage == Heat ? "Нагрев"
        : stage == Insert ? (operation == Swap ? "Вставьте новую нить до шестерни" : "Вставьте нить до шестерни")
        : stage == Remove ? "Извлеките нить"
        : stage == Feed ? "Подача"
        : stage == Purge || stage == Extra ? "Продувка" : "Отвод нити";
    if (stage == Purge && extra_mm) {
      snprintf(buf, sizeof(buf), "Продувка  +%lu мм", (unsigned long)extra_mm);
      caption = buf;
    }
    text(480, 143, caption);
    if (total > 0) {
      tft.add_bar(12, 207, 456, 7, panel);
      const int width = 456 * (total - remaining) / total;
      if (width > 0) tft.add_bar(12, 207, width, 7, accent);
    }
    if (stage == Insert || stage == Purge) {
      if (stage == Insert) {
        key(12, 246, 224, 62, "Отмена", []{ cancel = true; });
        key(244, 246, 224, 62, "Подать", []{
          if (stage == Insert) enter(Feed, fc_settings[0].load_length);
        }, accent, COLOR_BACKGROUND);
      }
      else {
        key(12, 246, 224, 62, "Ещё 10 мм", []{ if (stage == Purge) enter(Extra, 10); });
        key(244, 246, 224, 62, "Готово", []{ cancel = true; }, accent, COLOR_BACKGROUND);
      }
    }
    else key(12, 246, 456, 62, stage == Remove ? "Готово" : "Отменить", []{ cancel = true; });
  }

  // Called from loop(), never from a touch callback or recursively from idle().
  // One executing block plus two available for junction planning.
  void service_filament() {
    if (stage == Off) return;
    const millis_t now = millis();
    if (cancel || !IsRunning() || ui.currentScreen != wizard || job()
        || thermalManager.degTargetHotend(0) != target
        || ELAPSED(now, deadline)) {
      finish();
      return;
    }
    if (stage == Remove || stage == Insert || stage == Purge) return;
    if (queue.has_commands_queued()) {
      drain_feed();
      return;
    }
    if (e_offset && !planner.has_blocks_queued()) drain_feed();
    if ((!e_offset && planner.busy()) || planner.movesplanned() >= 3) return;
    if (remaining <= 0 && total > 0) {
      if (e_offset) return; // Finish the physical move before showing the next prompt.
      switch (stage) {
        case Retract: enter(CoolTip); break;
        case ShapeTip: enter(Pull, fc_settings[0].unload_length); break;
        case Pull:
          stepper.DISABLE_EXTRUDER(0);
          enter(operation == Unload ? Remove : Insert);
          break;
        case Extra: extra_mm += 10; enter(Purge); break;
        case Feed: enter(Purge); break;
        default: break;
      }
      return;
    }
    const int actual = thermalManager.wholeDegHotend(0);
    if (actual < _MAX(EXTRUDE_MINTEMP, thermalManager.extrude_min_temp)
        || thermalManager.tooColdToExtrude(0) || ABS(actual - target) > (stage == Heat ? TEMP_WINDOW : 5)) return;
    if (stage == Heat) {
      if (operation == Load) enter(Insert);
      else enter(Retract, FILAMENT_UNLOAD_PURGE_RETRACT);
      return;
    }
    if (stage == CoolTip) {
      if (ELAPSED(now, tip_ready)) enter(ShapeTip, FILAMENT_UNLOAD_PURGE_RETRACT + FILAMENT_UNLOAD_PURGE_LENGTH);
      return;
    }
    if (!(remaining > 0 && remaining <= EXTRUDE_MAXLENGTH) || !(planner.e_factor[0] > 0)) {
      finish();
      return;
    }
    float span = remaining;
    float speed = stage == Retract ? PAUSE_PARK_RETRACT_FEEDRATE
                : stage == ShapeTip ? FILAMENT_UNLOAD_PURGE_FEEDRATE
                : stage == Pull ? FILAMENT_CHANGE_UNLOAD_FEEDRATE
                : ADVANCED_PAUSE_PURGE_FEEDRATE;
    if (stage == Feed) {
      const float slow = FILAMENT_CHANGE_SLOW_LOAD_LENGTH;
      const float fed = total - remaining;
      speed = FILAMENT_CHANGE_SLOW_LOAD_FEEDRATE;
      if (fed < slow) span = _MIN(remaining, slow - fed);
      else if (remaining > slow) {
        span = remaining - slow;
        speed = FILAMENT_CHANGE_FAST_LOAD_FEEDRATE;
      }
    }
    const float amount = _MIN(span, speed * 0.25f);
    const float delta = (stage == Pull || stage == Retract ? -amount : amount) / planner.e_factor[0];
    xyze_pos_t destination = current_position;
    destination.e += e_offset + delta;
    TERN_(HAS_FILAMENT_SENSOR, runout.reset());
    if (!planner.buffer_line(destination, speed)) {
      finish();
      return;
    }
    e_offset += delta;
    remaining -= amount;
  }
}
#endif
