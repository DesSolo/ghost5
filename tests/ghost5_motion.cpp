// Hardware doubles for ghost5_motion.py. No heater or motor I/O.
#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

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
#define G28_STR "G28"
#define F(s) s
struct {
  const char *command = nullptr;
  bool has_commands_queued() { return queued; }
  void inject_P(const char *s) { command = s; }
  void inject(const char *s) { command = s; }
} queue;
struct { void clear() {} } touch;
struct { void reset() {} } runout;
struct { void DISABLE_EXTRUDER(int) {} } stepper;
struct { float load_length, unload_length; } fc_settings[] = {{595,600}};
enum AxisEnum { X_AXIS, Y_AXIS, Z_AXIS };
constexpr int X_MIN_POS = 0, Y_MIN_POS = 0, Z_MIN_POS = 0;
constexpr int X_MAX_POS = 250, Y_MAX_POS = 210, Z_MAX_POS = 200;
constexpr int X_CENTER = 125, Y_CENTER = 105;
#define constrain(v,lo,hi) _MIN(_MAX(v,lo),hi)
struct {
  float max_x = X_MAX_POS;
  void get_manual_axis_limits(AxisEnum axis, float &lo, float &hi) {
    lo = -100000; hi = axis == X_AXIS ? max_x : 100000;
  }
} soft_endstop;
struct xyze_pos_t {
  float e, z, x, y;
  float &operator[](AxisEnum axis) { return axis == X_AXIS ? x : axis == Y_AXIS ? y : z; }
} current_position = {42, 0.2f, 0, 0}, manual_feedrate_mm_s = {2, 4, 50, 50};
bool manual_e;

struct {
  xyze_pos_t jogs[2];
  int count = 0, waits = 0, moves = 0;
  float e_factor[1] = {1}, end_e = 42, distance = 0, slow = 0;
  bool has_blocks_queued() { return count != 0; }
  bool busy() { return count != 0; }
  int movesplanned() { return count; }
  void synchronize() { if (count) ++waits; count = 0; }
  bool buffer_line(xyze_pos_t pos, float speed) {
    assert(count < 3 && speed > 0);
    if (pos.e == end_e) {
      assert(count < 2);
      jogs[count++] = pos;
      return true;
    }
    float mm = (pos.e - end_e) * e_factor[0];
    if (!manual_e) assert(fabs(mm) <= 0.25f * speed + 0.001f);
    if (speed == 2) slow += mm;
    distance += mm;
    end_e = pos.e;
    ++moves;
    ++count;
    return true;
  }
} planner;
void sync_plan_position_e() {
  assert((manual_e || !planner.busy()) && current_position.e == 42);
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
  void goto_previous_screen() { currentScreen = prior; }
  void goto_previous_screen_no_defer() { currentScreen = prior; }
  void set_status(const char*) {}
  void defer_status_screen() {}
  void refresh() {}
  void clear_lcd() {}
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
static void tramming_result() {}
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
static void tap(Jog action) {
  request_jog(action);
  service_jog();
}

static void test_motion() {
  planner.distance = 0;
  current_position = {42, 0.2f, 0, 0};
  ui.currentScreen = movement;
  trusted = false;
  tap(Jog::Right);
  assert(!planner.busy());
  tap(Jog::Home);
  assert(!strcmp(queue.command, "G28"));
  request_jog(Jog::Home);
  assert(pending_jog == Jog::None);
  service_jog();
  trusted = true;
  static_assert(sizeof(distances) / sizeof(*distances) == 3, "Expected three XYZ jog distances");
  assert(distances[axis_step] == 1 && distances[2] == 10);
  axis_step = 0;
  tap(Jog::Right);
  assert(current_position.x == 0.1f);
  planner.synchronize();
  tap(Jog::Up);
  assert(fabs(current_position.z - 0.1f) < 0.0001f);
  planner.synchronize();
  axis_step = 2;
  tap(Jog::Up);
  assert(current_position.z == 0);
  planner.synchronize();
  current_position.z = 199;
  tap(Jog::Down);
  assert(current_position.z == 200);
  planner.synchronize();
  current_position.z = 0;
  current_position.y = 209;
  tap(Jog::Rear);
  assert(current_position.y == 210);
  planner.synchronize();
  current_position.x = 239;
  soft_endstop.max_x = 240;
  tap(Jog::Right);
  assert(current_position.x == 240);
  planner.synchronize();
  request_jog(Jog::Left);
  printing = true;
  service_jog();
  assert(!planner.busy() && current_position.x == 240);
  printing = false;
  push(motor_options);
  tap(Jog::Center);
  assert(planner.count == 2 && planner.jogs[0].z == 4 && planner.jogs[0].x == 240);
  assert(current_position.x == 125 && current_position.y == 105 && current_position.z == 4);
  planner.synchronize();
  current_position.z = 20;
  push(motor_options);
  tap(Jog::Center);
  assert(current_position.z == 20);
  planner.synchronize();
  push(motor_options);
  tap(Jog::Disable);
  assert(!strcmp(queue.command, "M84"));
  service_jog();
  trusted = false;
  tap(Jog::Down);
  assert(!planner.busy());
  ui.currentScreen = manual_extruder;
  manual_e = true;
  thermalManager.actual = 169;
  tap(Jog::Feed);
  tap(Jog::Retract);
  assert(!planner.busy() && net_feed == 0);
  thermalManager.actual = 235;
  planner.e_factor[0] = 0.5f;
  tap(Jog::Feed);
  assert(planner.distance == 5 && net_feed == 5 && planner.end_e == 42);
  planner.synchronize();
  tap(Jog::Retract);
  assert(planner.distance == 0 && net_feed == 0 && planner.end_e == 42);
  puts("PASS: home, limits, fine jog, remote job, center, motors, cold lock, E coordinate");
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
  assert(!tramming_active && current_position.z == 4 && ui.currentScreen == tramming_result);
  test_motion();
  puts("PASS: M23, heater ownership, feed, purge, swap, cancellation, tramming");
}
