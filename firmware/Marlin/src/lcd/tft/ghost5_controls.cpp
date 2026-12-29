#include "ghost5_controls.h"

#ifdef GHOST5_CONTROLS

#include "ghost5_service.h"
#include "../marlinui.h"
#include "../../libs/numtostr.h"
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
    tft_string.fit_width(w - 8);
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
    back_button(ui.goto_previous_screen);
    tft.canvas(120, 0, 348, 52);
    tft.set_background(COLOR_BACKGROUND);
    tft_string.set(str);
    tft_string.fit_width(344);
    tft.add_text(348 - tft_string.width(), 11, ink, tft_string);
  }

  enum Field : uint8_t { Nozzle, Bed, Rate, Flow, Fan, ProfileNozzle, ProfileBed };
  static Field field;
  static uint8_t flow_extruder;
  static int16_t original, draft;
  enum class EditPhase : uint8_t { Idle, Selected, Printing, Paused, Transfer, Stopping };
  static EditPhase editing_phase;

  static EditPhase edit_phase() {
    if (card.flag.abort_sd_printing) return EditPhase::Stopping;
    if (card.flag.saving || card.flag.logging) return EditPhase::Transfer;
    if (print_job_timer.isPaused()) return EditPhase::Paused;
    if (printingIsActive()) return EditPhase::Printing;
    return job() ? EditPhase::Selected : EditPhase::Idle;
  }

  static int field_value(Field what) {
    switch (what) {
      case Nozzle: return thermalManager.degTargetHotend(0);
      case Bed: return thermalManager.degTargetBed();
      case Rate: return feedrate_percentage;
      case Flow: return planner.flow_percentage[flow_extruder];
      case Fan: return (thermalManager.fan_speed[0] * 100U + 127) / 255;
      case ProfileNozzle: return preset(material).hotend_temp;
      case ProfileBed: return preset(material).bed_temp;
    }
    return 0;
  }

  static int limit() {
    switch (field) {
      case Rate: case Flow: return 999;
      case Fan: return 100;
      case Bed: case ProfileBed: return BED_MAX_TARGET;
      default: return thermalManager.hotend_max_target(0);
    }
  }

  static int minimum() {
    if (field == Rate || field == Flow) return 10;
    if (field == ProfileNozzle) return _MAX(EXTRUDE_MINTEMP, thermalManager.extrude_min_temp);
    return 0;
  }

  static void change(int delta) {
    draft = constrain(draft + delta, minimum(), limit());
    ui.refresh();
  }

  static void apply() {
    if (editing_phase != edit_phase() || original != field_value(field)
        || (field == Flow && flow_extruder != active_extruder))
      return ui.return_to_status();
    change(0);
    switch (field) {
      case Nozzle: thermalManager.setTargetHotend(draft, 0); break;
      case Bed: thermalManager.setTargetBed(draft); break;
      case Rate: feedrate_percentage = draft; break;
      case Flow: planner.set_flow(flow_extruder, draft); break;
      case Fan: thermalManager.set_fan_speed(0, (draft * 255 + 50) / 100); break;
      case ProfileNozzle: preset(material).hotend_temp = draft; break;
      case ProfileBed: preset(material).bed_temp = draft; break;
    }
    ui.goto_previous_screen();
  }

  static void editor() {
    if (!ui.should_draw()) return;
    const char *label = field == Rate ? "Скорость" : field == Flow ? "Поток" : field == Fan ? "Обдув"
                      : field == Bed || field == ProfileBed ? "Стол" : "Сопло";
    const char *unit = field == Rate || field == Flow || field == Fan ? "%" : LCD_STR_DEGREE "C";
    char value[16], before[16];
    snprintf(value, sizeof(value), "%d %s", draft, unit);
    snprintf(before, sizeof(before), "%d %s", original, unit);
    tft_string.set(label);
    numeric_editor(value, before, false, []{ change(-edit_step); }, []{ change(edit_step); }, apply);
  }

  static void edit(Field what) {
    field = what;
    original = draft = field_value(what);
    edit_step = 1;
    editing_phase = edit_phase();
    push(editor);
  }
  void edit_nozzle() { edit(Nozzle); }
  void edit_bed() { edit(Bed); }
  void edit_speed() { edit(Rate); }
  void edit_flow() { flow_extruder = active_extruder; edit(Flow); }
  void edit_fan() { edit(Fan); }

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
          ? +[]{ edit(ProfileBed); }
          : +[]{ edit(ProfileNozzle); });
    }
    key(12, 225, 456, 83, "Готово", ui.goto_previous_screen, accent, COLOR_BACKGROUND);
  }

  static bool refresh_idle_panel() {
    static millis_t next;
    if (job()) { ui.return_to_status(); return false; }
    const millis_t now = millis();
    const bool redraw = ui.should_draw() || ELAPSED(now, next);
    ui.refresh(LCDVIEW_CALL_NO_REDRAW);
    if (redraw) next = now + 500;
    return redraw;
  }

  void heating() {
    if (!refresh_idle_panel()) return;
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

  // Touch callbacks only request a move. Dispatch in loop(), outside idle()
  // so a tap during G28 or another blocking command cannot re-enter motion.
  enum class Jog : uint8_t { None, Home, Center, Disable, Left, Right, Rear, Front, Up, Down, Feed, Retract };
  static Jog pending_jog;
  static Jog command_in_progress = Jog::None;
  static uint8_t axis_step = 1, extruder_step = 1;
  static int32_t net_feed;
  static constexpr float distances[] = { 0.1f, 1, 10 };
  static constexpr int lengths[] = { 1, 5, 10 };

  static void motor_options();
  static void manual_extruder();

  static bool jog_ready() {
    return IsRunning() && !job() && !queue.has_commands_queued() && !planner.busy();
  }

  static bool extrusion_ready() {
    return thermalManager.wholeDegHotend(0) >= _MAX(EXTRUDE_MINTEMP, thermalManager.extrude_min_temp)
        && !thermalManager.tooColdToExtrude(0) && planner.e_factor[0] > 0;
  }

  static void request_jog(Jog action) {
    if (command_in_progress == Jog::None && pending_jog == Jog::None && jog_ready()) pending_jog = action;
  }

  static float bounded(AxisEnum axis, float value) {
    constexpr float lo[] = { X_MIN_POS, Y_MIN_POS, Z_MIN_POS };
    constexpr float hi[] = { X_MAX_POS, Y_MAX_POS, Z_MAX_POS };
    float lower, upper;
    soft_endstop.get_manual_axis_limits(axis, lower, upper);
    lower = _MAX(lower, lo[axis]);
    upper = _MIN(upper, hi[axis]);
    return lower <= upper ? constrain(value, lower, upper) : current_position[axis];
  }

  static bool move_to(const xyze_pos_t &point, AxisEnum axis) {
    if (!planner.buffer_line(point, manual_feedrate_mm_s[axis])) return false;
    current_position = point;
    return true;
  }

  static void jog_axis(AxisEnum axis, int direction) {
    xyze_pos_t point = current_position;
    const float step_mm = distances[axis_step];
    point[axis] = bounded(axis, point[axis] + direction * step_mm);
    if ((point[axis] - current_position[axis]) * direction > 0) move_to(point, axis);
  }

  static void center_bed() {
    xyze_pos_t point = current_position;
    if (point.z < BED_TRAMMING_Z_HOP) {
      point.z = bounded(Z_AXIS, BED_TRAMMING_Z_HOP);
      if (point.z < BED_TRAMMING_Z_HOP || !move_to(point, Z_AXIS)) return;
    }
    point.x = bounded(X_AXIS, X_CENTER);
    point.y = bounded(Y_AXIS, Y_CENTER);
    move_to(point, X_AXIS);
  }

  static void jog_extruder(int direction) {
    if (!extrusion_ready()) return;
    const int mm = direction * lengths[extruder_step];
    xyze_pos_t point = current_position;
    point.e += mm / planner.e_factor[0];
    TERN_(HAS_FILAMENT_SENSOR, runout.reset());
    if (planner.buffer_line(point, manual_feedrate_mm_s.e)) {
      // Marlin appends a position sync block behind the extrusion. Preserve
      // the print's absolute E coordinate without blocking the touch screen.
      sync_plan_position_e();
      net_feed += mm;
    }
  }

  void service_jog() {
    if (command_in_progress != Jog::None) {
      // queue.advance() executed our injected G28 / M84 on the previous loop.
      command_in_progress = Jog::None;
      if (ui.currentScreen == movement) ui.clear_lcd();
      ui.refresh();
    }
    const Jog action = pending_jog;
    pending_jog = Jog::None;
    if (action == Jog::None || !jog_ready()) return;
    const bool options = ui.currentScreen == motor_options;
    if (action == Jog::Feed || action == Jog::Retract) {
      if (ui.currentScreen == manual_extruder) jog_extruder(action == Jog::Feed ? 1 : -1);
    }
    else if (action == Jog::Home || action == Jog::Disable) {
      if (!options && ui.currentScreen != movement) return;
      command_in_progress = action;
      if (options) ui.goto_previous_screen();
      touch.clear();
      if (action == Jog::Home) queue.inject_P(G28_STR);
      else queue.inject(F("M84"));
    }
    else if (all_axes_trusted()) {
      if (action == Jog::Center && options) {
        center_bed();
        ui.goto_previous_screen();
      }
      else if (ui.currentScreen == movement) {
        switch (action) {
          case Jog::Left:  jog_axis(X_AXIS, -1); break;
          case Jog::Right: jog_axis(X_AXIS,  1); break;
          case Jog::Rear:  jog_axis(Y_AXIS,  1); break;
          case Jog::Front: jog_axis(Y_AXIS, -1); break;
          case Jog::Up:    jog_axis(Z_AXIS, -1); break;
          case Jog::Down:  jog_axis(Z_AXIS,  1); break;
          default: break;
        }
      }
    }
    ui.refresh();
  }

  static void jog_steps(bool e) {
    tft.canvas(12, 260, 68, 48);
    tft.set_background(COLOR_BACKGROUND);
    sprite(0, 12, imgGhostJogStep, 0xBE5A);
    static const screenFunc_t axes[] = {
      []{ axis_step = 0; ui.refresh(); }, []{ axis_step = 1; ui.refresh(); },
      []{ axis_step = 2; ui.refresh(); }
    };
    static const screenFunc_t extrusion[] = {
      []{ extruder_step = 0; ui.refresh(); }, []{ extruder_step = 1; ui.refresh(); },
      []{ extruder_step = 2; ui.refresh(); }
    };
    static const char * const scale[] = { "0,1", "1", "10" };
    for (uint8_t i = 0; i < 3; ++i) {
      const bool selected = i == (e ? extruder_step : axis_step);
      constexpr int w = 122;
      char number[5];
      if (e) itoa(lengths[i], number, 10);
      key(84 + i * (w + 8), 260, w, 48, e ? number : scale[i], e ? extrusion[i] : axes[i],
          selected ? accent : panel, selected ? COLOR_BACKGROUND : ink);
    }
  }

  static void jog_key(int x, int y, const char *label, MarlinImage arrow, screenFunc_t action) {
    rounded_panel(x, y, 98, 47, panel);
    const bool right = arrow == imgGhostJogRight;
    sprite(right ? 61 : 12, 11, arrow, accent, panel);
    tft.add_text(right ? 15 : 45, 8, ink, label);
    touch.add_control(BUTTON, x, y, 98, 47, (intptr_t)action);
  }

  static void table_key(int y, bool up, screenFunc_t action) {
    rounded_panel(323, y, 145, 74, panel);
    sprite(39, 10, up ? imgGhostJogUp : imgGhostJogDown, accent, panel);
    tft.add_text(72, 6, ink, up ? "Z-" : "Z+");
    sprite(24, 40, up ? imgGhostTableUp : imgGhostTableDown, 0xBE5A, panel);
    touch.add_control(BUTTON, 323, y, 145, 74, (intptr_t)action);
  }

  void movement() {
    if (!refresh_idle_panel()) return;
    touch.clear();
    if (command_in_progress != Jog::None) {
      tft.canvas(0, 0, 480, 320);
      tft.set_background(COLOR_BACKGROUND);
      if (command_in_progress == Jog::Home) Service::homing();
      else Service::message("Движение", imgGhostMove, "Отключение моторов");
      return;
    }
    back_button(ui.goto_previous_screen);
    tft.canvas(116, 0, 220, 52);
    tft.set_background(COLOR_BACKGROUND);
    sprite(54, 14, imgGhostLabel2, ink);
    rounded_panel(336, 5, 132, 43, panel);
    sprite(6, 9, imgGhostJogTool, accent, panel);
    sprite(98, 5, imgGhostSpool, accent, panel);
    touch.add_control(BUTTON, 336, 5, 132, 43, (intptr_t)+[]{
      net_feed = 0;
      push(manual_extruder);
    });
    rounded_panel(12, 53, 456, 38, 0x1946);
    for (uint8_t i = 0; i < 3; ++i) {
      const AxisEnum axis = AxisEnum(i);
      tft.add_text(16 + i * 152, 4, accent, i == 0 ? "X" : i == 1 ? "Y" : "Z");
      tft_string.set(axis_should_home(axis) ? "-" : ftostr52sp(ui.manual_move.axis_value(axis)));
      tft_string.trim();
      tft.add_text(44 + i * 152, 4, ink, tft_string, 104);
    }
    // Clear the cross-shaped area when the axes lose their position.
    static bool was_trusted;
    const bool trusted = all_axes_trusted();
    if (trusted != was_trusted) {
      tft.canvas(0, 94, 480, 162);
      tft.set_background(COLOR_BACKGROUND);
      was_trusted = trusted;
    }
    if (!trusted)
      key(12, 99, 456, 153, "Выполнить парковку XYZ", []{ request_jog(Jog::Home); }, accent, COLOR_BACKGROUND);
    else {
      jog_key(116, 99, "Y+", imgGhostJogUp, []{ request_jog(Jog::Rear); });
      jog_key(12, 152, "X-", imgGhostJogLeft, []{ request_jog(Jog::Left); });
      jog_key(220, 152, "X+", imgGhostJogRight, []{ request_jog(Jog::Right); });
      jog_key(116, 205, "Y-", imgGhostJogDown, []{ request_jog(Jog::Front); });
      rounded_panel(116, 152, 98, 47, 0x1A08);
      sprite(35, 9, imgGhostJogHome, accent, 0x1A08);
      touch.add_control(BUTTON, 116, 152, 98, 47, (intptr_t)+[]{ push(motor_options); });
      table_key(99, true, []{ request_jog(Jog::Up); });
      table_key(178, false, []{ request_jog(Jog::Down); });
    }
    jog_steps(false);
  }

  static void motor_options() {
    if (!refresh_idle_panel()) return;
    title("Парковка и моторы");
    option(0, imgGhostHomeAll, []{ request_jog(Jog::Home); }, true, accent);
    option(2, imgGhostCenterBed, all_axes_trusted() ? +[]{ request_jog(Jog::Center); } : nullptr, true);
    option(4, imgGhostMotorsOff, []{ request_jog(Jog::Disable); }, true, COLOR_CONTROL_CANCEL);
  }

  static void manual_extruder() {
    if (!refresh_idle_panel()) return;
    title("Экструдер");
    const bool hot = extrusion_ready();
    const int temp = thermalManager.wholeDegHotend(0), target = thermalManager.degTargetHotend(0);
    char buf[64];
    snprintf(buf, sizeof(buf), "Сопло  %d / %d" LCD_STR_DEGREE "C", temp, target);
    key(12, 53, 456, 56, buf, nullptr);
    const bool enabled = hot && !planner.busy();
    for (int i = 0; i < 2; ++i) {
      const int x = i ? 322 : 12;
      rounded_panel(x, 117, 146, 72, i && enabled ? accent : panel);
      sprite(i ? 29 : 25, 24, i ? imgGhostFeedE : imgGhostRetractE,
             enabled ? (i ? COLOR_BACKGROUND : ink) : COLOR_CONTROL_DISABLED, i && enabled ? accent : panel);
      if (enabled) touch.add_control(BUTTON, x, 117, 146, 72, (intptr_t)(i
          ? +[]{ request_jog(Jog::Feed); } : +[]{ request_jog(Jog::Retract); }));
    }
    snprintf(buf, sizeof(buf), "%+ld мм", (long)net_feed);
    tft.canvas(158, 117, 164, 72);
    tft.set_background(COLOR_BACKGROUND);
    text(164, 20, buf);
    const int desired = preset(material).hotend_temp;
    const bool heating_now = target >= _MAX(EXTRUDE_MINTEMP, thermalManager.extrude_min_temp);
    if (heating_now) strcpy(buf, "Охладить");
    else snprintf(buf, sizeof(buf), "Нагреть до %d" LCD_STR_DEGREE "C  %s", desired, name(material));
    key(12, 197, 456, 55, buf, []{
      if (!IsRunning() || job()) return;
      const int threshold = _MAX(EXTRUDE_MINTEMP, thermalManager.extrude_min_temp);
      const int old = thermalManager.degTargetHotend(0);
      if (old >= threshold) thermalManager.setTargetHotend(0, 0);
      else if (preset(material).hotend_temp >= threshold)
        thermalManager.setTargetHotend(preset(material).hotend_temp, 0);
      else push(heating);
      ui.refresh();
    }, heating_now ? panel : accent, heating_now ? ink : COLOR_BACKGROUND);
    jog_steps(true);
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
    if (!refresh_idle_panel()) return;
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
