// Hardware doubles for ghost5_motion.py. No heater or motor I/O.
#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>

#define _MIN(a,b) ((a)<(b)?(a):(b))
#define _MAX(a,b) ((a)>(b)?(a):(b))
#define ABS(a) ((a)<0?-(a):(a))
#define ELAPSED(a,b) ((int32_t)((a)-(b))>=0)
#define TERN_(feature,expr) expr
#define EXTRUDE_MINTEMP 170
#define TEMP_WINDOW 1
#define EXTRUDE_MAXLENGTH 710
#define FILAMENT_UNLOAD_PURGE_DELAY 750
#define FILAMENT_UNLOAD_PURGE_RETRACT 10
#define FILAMENT_UNLOAD_PURGE_LENGTH 3
#define FILAMENT_UNLOAD_PURGE_FEEDRATE 25
#define PAUSE_PARK_RETRACT_FEEDRATE 60
#define FILAMENT_CHANGE_UNLOAD_FEEDRATE 10
#define FILAMENT_CHANGE_FAST_LOAD_FEEDRATE 6
#define FILAMENT_CHANGE_SLOW_LOAD_FEEDRATE 2
#define FILAMENT_CHANGE_SLOW_LOAD_LENGTH 25
#define ADVANCED_PAUSE_PURGE_FEEDRATE 2
#define BED_TRAMMING_Z_HOP 4
#define IS_SD_FILE_OPEN() opened
using millis_t = uint32_t;
using screenFunc_t = void(*)();
millis_t now_ms;
millis_t millis() { return now_ms; }
bool opened, printing, did_pause_print, queued, trusted = true;
bool printingIsActive() { return printing; }
bool printingIsPaused() { return opened && !printing; }
bool printer_busy() { return printing; }
bool IsRunning() { return true; }
bool all_axes_trusted() { return trusted; }
struct { bool isPaused() { return false; } } print_job_timer;
struct { bool isFileOpen() { return opened; } } card;
struct { bool has_commands_queued() { return queued; } } queue;
struct { void clear() {} } touch;
struct { void reset() {} } runout;
struct { void DISABLE_EXTRUDER(int) {} } stepper;
struct { float load_length, unload_length; } fc_settings[] = {{595,600}};
struct xyze_pos_t { float e, z; } current_position = {42, 0.1f};
struct {
  int count = 0, waits = 0, moves = 0;
  float e_factor[1] = {1}, end_e = 42, distance = 0, slow = 0;
  bool has_blocks_queued() { return count != 0; }
  bool busy() { return count != 0; }
  int movesplanned() { return count; }
  void synchronize() { if (count) ++waits; count = 0; }
  bool buffer_line(xyze_pos_t pos, float speed) {
    assert(count < 3 && speed > 0);
    float mm = (pos.e - end_e) * e_factor[0];
    assert(fabs(mm) <= 0.25f * speed + 0.001f);
    if (speed == 2) slow += mm;
    distance += mm;
    end_e = pos.e;
    ++moves;
    ++count;
    return true;
  }
} planner;
void sync_plan_position_e() {
  assert(!planner.busy() && current_position.e == 42);
  planner.end_e = current_position.e;
}
struct {
  int actual = 24, set = 0, extrude_min_temp = 170;
  int degTargetHotend(int) { return set; }
  int wholeDegHotend(int) { return actual; }
  void setTargetHotend(int v,int) { set = v; }
  int hotend_max_target(int) { return 260; }
  bool tooColdToExtrude(int) { return actual < 170; }
} thermalManager;
struct {
  screenFunc_t currentScreen = nullptr, prior = nullptr;
  void push_current_screen() { prior = currentScreen; }
  void goto_screen(screenFunc_t s) { currentScreen = s; }
  void goto_previous_screen_no_defer() { currentScreen = prior; }
  void set_status(const char*) {}
  void defer_status_screen() {}
  void refresh() {}
  void return_to_status() { currentScreen = nullptr; }
} ui;
namespace Ghost5 {
  int material;
  struct Profile { int hotend_temp; };
  Profile preset(int) { return {235}; }
  void service_tramming();
}
int bed_corner, selections;
bool leveling_was_active = true, leveling;
void set_bed_leveling_enabled(bool on) { leveling = on; }
void line_to_z(float z) { assert(!planner.busy()); current_position.z = z; }
void _lcd_goto_next_corner() { ++selections; }
// HANDLERS

using namespace Ghost5;
static void until(Stage goal) {
  for (int i = 0; i < 3000 && stage != goal; ++i) {
    now_ms += 10;
    if (i % 3 == 0 && planner.count) --planner.count;
    service_filament();
  }
  assert(stage == goal);
}
int main() {
  start(Load);
  service_filament();
  assert(stage == Heat && !planner.moves);
  opened = true; // M23 without M24
  service_filament();
  assert(stage == Off && thermalManager.set == 0);
  opened = false;
  thermalManager.actual = 235;
  start(Load);
  until(Insert);
  enter(Feed, 595);
  until(Purge);
  assert(planner.distance == 595 && planner.slow == 50 && !planner.waits);
  assert(!planner.busy() && planner.end_e == 42);
  enter(Extra, 10);
  until(Purge);
  assert(extra_mm == 10 && planner.distance == 605);
  cancel = true;
  service_filament();
  planner.distance = 0;
  start(Swap);
  until(Insert);
  assert(planner.distance == -597);
  enter(Feed, 595);
  service_filament();
  service_filament();
  service_filament();
  assert(planner.count == 3);
  const int moves = planner.moves;
  cancel = true;
  service_filament();
  assert(!planner.busy() && planner.moves == moves && planner.end_e == 42);
  start(Load);
  until(Insert);
  enter(Feed, 595);
  service_filament();
  queued = true;
  service_filament();
  assert(!planner.busy() && planner.end_e == 42);
  queued = false;
  now_ms += 300001;
  service_filament();
  assert(stage == Off && thermalManager.set == 0);
  start(Load);
  printing = true;
  thermalManager.set = 215;
  service_filament();
  assert(stage == Off && thermalManager.set == 215);
  printing = false;
  start(Load);
  opened = true;
  service_filament();
  assert(stage == Off && thermalManager.set == 215);
  opened = false;

  tramming_active = true;
  ui.currentScreen = tramming_screen;
  select_point(0);
  assert(selections == 1);
  queued = true;
  select_point(1);
  queued = false;
  opened = true;
  select_point(2);
  assert(selections == 1);
  planner.count = 1;
  service_tramming();
  assert(!tramming_active && !planner.busy() && leveling && current_position.z == 4);
  tramming_active = true;
  ui.currentScreen = _lcd_level_bed_corners_homing;
  current_position.z = 20;
  service_tramming();
  assert(!tramming_active && current_position.z == 20);
  opened = false;
  tramming_active = true;
  current_position.z = 0.1f;
  ui.currentScreen = tramming_screen;
  finish_tramming();
  service_tramming();
  assert(!tramming_active && current_position.z == 4);
  puts("PASS: M23, heater ownership, feed, purge, swap, cancellation, tramming");
}
