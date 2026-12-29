#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define GHOST5_MENU
#define TERN(option,a,b) a
#define TERN_(option,a)
#define ENABLED(option) 0
#define ENCODER_RATE_MULTIPLY(x)
#define ENCODER_STEPS_PER_MENU_ITEM 1
#define LCD_HEIGHT 6
#define MENU_VISIBLE_ROWS (Ghost5::list_active ? Ghost5::rows : LCD_HEIGHT)
#define _MAX(a,b) ((a) > (b) ? (a) : (b))
#define NOMORE(a,b) if ((a) > (b)) (a) = (b)
#define constrain(v,lo,hi) ((v) < (lo) ? (lo) : (v) > (hi) ? (hi) : (v))
void menu_pause_option() {}
// INDEX
menu_index_t encoderLine, encoderTopLine, screen_items;
#define UNUSED(x) (void)(x)
// LOOP
struct {
  uint32_t encoderPosition;
  bool first_page = true, screen_changed, lcd_clicked, selection, closed;
  void (*currentScreen)() = nullptr;
  bool should_draw() { return true; }
  void encoder_direction_menus() {}
  void refresh() {}
  void goto_previous_screen() { closed = true; }
  bool use_click() { bool clicked = lcd_clicked; lcd_clicked = false; return clicked; }
} ui;
namespace Ghost5 {
  bool list_active;
  void begin_list() {}
  // ROWS
  // PAGE
}
// SCROLL

enum Type { INCREASE, DECREASE, BACK, CANCEL, CONFIRM };
struct Control { Type type; int32_t data; };
#define hold(c,t)
void tap(Type type, int step = 0) {
  Control key{type, step}, *control = &key;
  switch (type) {
    // TOUCH
    // DELTA
    // CHOICE
  }
}

using strfunc_t = const char *(*)(int32_t);
using loadfunc_t = void (*)(void *, int32_t);
int value = 5, callbacks;
namespace MenuEditItemBase {
  int32_t minEditValue = -10, maxEditValue = 20;
  bool liveEdit;
  void *editValue = &value;
  void (*callbackFunc)() = []{ ++callbacks; };
  void draw_numeric_editor(strfunc_t) {}
  void edit_screen(strfunc_t, loadfunc_t);
}
// EDIT
void redraw() {
  MenuEditItemBase::edit_screen(nullptr, [](void *p, int32_t n){ *(int *)p = n; });
}

namespace StepTest {
  using screenFunc_t = void(*)();
  enum { BUTTON, COLOR_MENU_VALUE, COLOR_SELECTION_BG };
  struct { bool pending; void refresh() { pending = true; } } ui;
  uint8_t edit_step;
  struct Key { screenFunc_t press; int bg; } keys[3];
  int count;
  void control(int, int, int, int, const char *, int, intptr_t fn, int bg) {
    assert(count < 3);
    keys[count++] = { (screenFunc_t)fn, bg };
  }
  void draw(bool apply) {
    count = 0;
    ui.pending = false;
    // STEP_BUTTONS
    assert(count == 3);
  }
  void run() {
    const int steps[] = { 1, 5, 10 }, sequence[] = { 2, 1, 0 };
    for (int mode = 0; mode < 2; ++mode) {
      edit_step = 1;
      draw(mode);
      for (int index : sequence) {
        keys[index].press();
        assert(edit_step == steps[index] && ui.pending);
        draw(mode);
        for (int i = 0; i < 3; ++i)
          assert(keys[i].bg == (i == index ? COLOR_MENU_VALUE : COLOR_SELECTION_BG));
      }
    }
    puts("PASS: step selection redraws both editors before plus or minus");
  }
}

// Exercise the Marlin wizard with a simulated completion signal for each G29.
namespace MeshTest {
  #undef ENABLED
  #define ENABLED(x) x
  #define DISABLED(x) (!ENABLED(x))
  #define MESH_BED_LEVELING 1
  #define GHOST5_MESH
  bool selected, printing, loose;
  bool printingIsActive() { return printing; }
  bool printingIsPaused() { return false; }
  #define IS_SD_FILE_OPEN() selected
  #define SET_SOFT_ENDSTOP_LOOSE(x) loose = (x)
  struct { float z_values[5][5], z_offset; } bedlevel;
  struct { bool leveling_active; } planner;
  void set_bed_leveling_enabled(bool enabled) { planner.leveling_active = enabled; }
  int mbl_probe_index = -1;
  bool all_axes_homed() { return true; }
  void _lcd_draw_homing() {}
  #define GRID_MAX_POINTS_X 5
  #define GRID_MAX_POINTS_Y 5
  #define MESH_EDIT_Z_STEP 0.025f
  #define LCD_PROBE_Z_RANGE 4
  #define F(s) s
  #define PSTR(s) s
  #define sprintf_P sprintf
  enum { LCDVIEW_CALL_NO_REDRAW, LCDVIEW_CALL_REDRAW_NEXT, imgGhostLevel, imgGhostMove, CLICK, COLOR_MENU_VALUE };
  using Screen = void(*)();
  struct {
    bool wait_for_move, click, done;
    uint32_t encoderPosition;
    Screen currentScreen;
    void return_to_status() { currentScreen = nullptr; }
    bool use_click() { bool b = click; click = false; return b; }
    bool should_draw() { return true; }
    void goto_screen(Screen s) { currentScreen = s; }
    void refresh(int) {}
    void completion_feedback() { done = true; }
  } ui;
  struct {
    int commands;
    void inject(const char *code) {
      assert(ui.wait_for_move && !strcmp(code, commands ? "G29S2" : "G29S1"));
      ++commands;
    }
  } queue;
  namespace Ghost5 {
    namespace Service { void message(const char*, int, const char*, const char* = nullptr) {} }
    void control(int,int,int,int,const char*,int,int,int) {}
  }
  constexpr int total_probe_points = GRID_MAX_POINTS_X * GRID_MAX_POINTS_Y;
  uint8_t manual_probe_index;
  struct { float z; } current_position;
  void line_to_z(float z) { assert(!ui.wait_for_move); current_position.z = z; }
  void mesh_result() {}
  void draw_mesh_point() { assert(!ui.wait_for_move && manual_probe_index < total_probe_points); }
  namespace Ghost5 { void cancel_mesh_probe(); void service_mesh(); }
  // PROBE_CANCEL
  // ZIGZAG
  // MESH
  void run() {
    ui.click = true;
    _lcd_level_bed_homing_done();
    bool seen[5][5] = {};
    for (int i = 0; i < total_probe_points; ++i) {
      assert(ui.currentScreen == _lcd_level_bed_moving && ui.wait_for_move && manual_probe_index == i);
      ui.currentScreen();
      assert(ui.currentScreen == _lcd_level_bed_moving && queue.commands == i + 1);
      ui.wait_for_move = false;
      ui.currentScreen();
      assert(ui.currentScreen == _lcd_level_bed_get_z);
      int8_t x, y;
      zigzag(i, x, y);
      assert(y == i / 5 && x == (y % 2 ? 4 - i % 5 : i % 5) && !seen[y][x]);
      seen[y][x] = true;
      ui.encoderPosition = 1; ui.currentScreen();
      assert(current_position.z == MESH_EDIT_Z_STEP);
      ui.encoderPosition = -1; ui.currentScreen();
      assert(current_position.z == 0);
      if (i == 24) {
        ui.encoderPosition = 100; ui.currentScreen(); assert(current_position.z == 2);
        ui.encoderPosition = -200; ui.currentScreen(); assert(current_position.z == -2);
      }
      ui.click = true;
      ui.currentScreen();
    }
    assert(ui.currentScreen == _lcd_level_bed_done && queue.commands == 26);
    ui.currentScreen();
    assert(!ui.done);
    ui.wait_for_move = false;
    ui.currentScreen();
    assert(ui.done && ui.currentScreen == mesh_result);
    assert(!probing);
    for (int mode = 0; mode < 3; ++mode) {
      selected = printing = false;
      queue.commands = 0;
      planner.leveling_active = mode != 1;
      bedlevel.z_values[1][2] = 0.25f;
      bedlevel.z_offset = 0.1f;
      ui.click = true;
      _lcd_level_bed_homing_done();
      assert(!planner.leveling_active);
      mbl_probe_index = 1;
      loose = true;
      bedlevel = {};
      ui.wait_for_move = false;
      ui.currentScreen();
      selected = mode != 1;
      printing = mode == 1;
      const float z = current_position.z;
      ui.encoderPosition = 1;
      ui.click = mode == 1;
      if (mode == 2) Ghost5::service_mesh();
      else ui.currentScreen();
      assert(!ui.currentScreen && !probing && !loose && mbl_probe_index == -1);
      assert(current_position.z == z && queue.commands == 1);
      assert(planner.leveling_active == (mode != 1));
      assert(bedlevel.z_values[1][2] == 0.25f && bedlevel.z_offset == 0.1f);
    }
    puts("PASS: mesh interrupted by file selection or print, restore limits and mesh");
    puts("PASS: 25 mesh points, zigzag, Z limits, G29 sequence and completion");
  }
}

namespace DashboardTest {
  struct {
    struct { bool abort_sd_printing, logging, saving; } flag;
    bool opened;
    bool isFileOpen() { return opened; }
  } card;
  bool active, paused;
  bool printingIsActive() { return active; }
  bool printingIsPaused() { return paused || (card.opened && !active); }
  struct { bool isPaused() { return paused; } } print_job_timer;
  #define HAS_FAN 1
  // VIEW
  // RESUMABLE
  constexpr int BED_MAX_TARGET = 110, EXTRUDE_MINTEMP = 170;
  uint8_t active_extruder;
  struct {
    int flow_percentage[2] = { 100, 98 }, updates;
    void set_flow(uint8_t e, int value) { flow_percentage[e] = value; ++updates; }
  } planner;
  struct {
    int nozzle, bed, fan_speed[1];
    int extrude_min_temp = EXTRUDE_MINTEMP;
    int hotend_max_target(int) { return 260; }
    int degTargetHotend(int) { return nozzle; }
    int degTargetBed() { return bed; }
    void setTargetHotend(int n, int) { nozzle = n; }
    void setTargetBed(int n) { bed = n; }
    void set_fan_speed(int, int n) { fan_speed[0] = n; }
  } thermalManager;
  int feedrate_percentage = 100, material, edit_step;
  struct Profile { int hotend_temp, bed_temp; } profile;
  Profile &preset(int) { return profile; }
  bool job() { return !idle(); }
  void editor() {}
  void push(void(*)()) {}
  struct {
    bool rejected;
    void refresh() {}
    void return_to_status() { rejected = true; }
    void goto_previous_screen() { rejected = false; }
  } ui;
  // FIELDS
  // APPLY
  // OPEN_EDIT
  void run() {
    assert(status_view() == View::Idle);
    card.opened = true;
    assert(printingIsPaused() && status_view() == View::Selected);
    assert(!can_resume_job());
    edit_nozzle();
    draft = 210;
    active = true;
    apply();
    assert(ui.rejected && thermalManager.nozzle == 0);
    edit_bed();
    draft = 0;
    thermalManager.bed = 60;
    apply();
    assert(ui.rejected && thermalManager.bed == 60);
    edit_bed();
    draft = 65;
    apply();
    assert(!ui.rejected && thermalManager.bed == 65);
    assert(status_view() == View::Printing);
    active_extruder = 1;
    edit_flow();
    assert(draft == 98 && edit_step == 1);
    change(10);
    assert(draft == 108 && planner.flow_percentage[1] == 98);
    apply();
    assert(!ui.rejected && planner.updates == 1 && planner.flow_percentage[1] == 108);
    assert(planner.flow_percentage[0] == 100 && feedrate_percentage == 100);
    edit_flow();
    change(-1000);
    assert(draft == 10);
    change(1000);
    assert(draft == 999);
    planner.flow_percentage[1] = 90;
    apply();
    assert(ui.rejected && planner.updates == 1 && planner.flow_percentage[1] == 90);
    edit_flow();
    active_extruder = 0;
    apply();
    assert(ui.rejected && planner.updates == 1);
    edit_flow();
    change(5);
    active = false; paused = true;
    apply();
    assert(ui.rejected && planner.updates == 1);
    edit_flow();
    change(-5);
    apply();
    assert(!ui.rejected && planner.updates == 2 && planner.flow_percentage[0] == 95);
    puts("PASS: flow limits, active tool, apply, external updates and pause");
    assert(status_view() == View::Printing);
    assert(can_resume_job());
    card.flag.abort_sd_printing = true;
    assert(!can_resume_job());
    assert(status_view() == View::Stopping);
    card.flag.abort_sd_printing = paused = false;
    card.flag.saving = true;
    assert(status_view() == View::Saving);
    card.flag.logging = true;
    assert(status_view() == View::Logging);
    card.flag.saving = card.flag.logging = card.opened = false;
    assert(status_view() == View::Idle);
    puts("PASS: file selection, start, pause, abort, save and logging");
  }
}

namespace DirectoryTest {
  struct dir_t { int index; };
  struct MediaFile {
    int pos = 0;
    int readDir(dir_t *entry, char*) {
      entry->index = pos++;
      return entry->index < 65535;
    }
  };
  char longFilename[1];
  int filename;
  bool is_visible_entity(dir_t) { return true; }
  void createFilename(int &out, dir_t entry) { out = entry.index; }
  struct CardReader { static void selectByIndex(MediaFile, uint16_t); };
  // FILE_LOOKUP
  void run() {
    const int indices[] = { 0, 127, 128, 255, 256, 511, 32768, 65534 };
    for (int index : indices) {
      filename = -1;
      CardReader::selectByIndex({}, index);
      assert(filename == index);
    }
    puts("PASS: SD filename lookup through index 65534");
  }
}

namespace FontTest {
  // FONT
  // GLYPH
  struct TFT_String {
    static uint16_t span;
    static uint8_t length;
    static char data[MAX_STRING_LENGTH + 1];
    static void eol() { data[length] = 0; }
    static void set() { length = span = 0; eol(); }
    static const glyph_t *glyph(uint8_t c) { return glyphs[c]; }
    static const glyph_t *glyphs[256];
    static void fit_width(uint16_t pixels);
  };
  uint16_t TFT_String::span;
  uint8_t TFT_String::length;
  char TFT_String::data[];
  const glyph_t *TFT_String::glyphs[256];
  // FIT
  void run() {
    using S = TFT_String;
    const uint8_t *p = Helvetica18 + 17;
    for (int c = 32; c <= 255; ++c) {
      if (*p == 255) { ++p; continue; }
      S::glyphs[c] = (const glyph_t*)p;
      p += sizeof(glyph_t) + S::glyph(c)->DataSize;
    }
    for (int width = 0; width <= 480; ++width) {
      S::set();
      for (int i = 0; i < MAX_STRING_LENGTH; ++i) {
        const uint8_t c = i == MAX_STRING_LENGTH - 1 ? 'Z' : (i % 2 ? 'W' : 0x94);
        S::data[S::length++] = c;
        S::span += S::glyph(c)->DWidth;
      }
      S::eol();
      S::fit_width(width);
      assert(S::span <= width && strlen(S::data) == S::length);
      int measured = 0;
      for (int i = 0; i < S::length; ++i) measured += S::glyph(S::data[i])->DWidth;
      assert(measured == S::span);
      if (width >= 128) assert(strstr(S::data, "...") && S::data[S::length - 1] == 'Z');
    }
    puts("PASS: display glyph widths and suffix preservation at 0..480 pixels");
  }
}

int main() {
  StepTest::run();
  DirectoryTest::run();
  DashboardTest::run();
  FontTest::run();
  MeshTest::run();
  const int large[] = { 32767, 32768, 65535 };
  for (int test = 0; test <= 260; ++test) {
    const int count = test <= 257 ? test : large[test - 258];
    ui.encoderPosition = 0;
    START_MENU();
    for (int i = 0; i < count; ++i) SKIP_ITEM();
    END_MENU();
    assert(screen_items == count);
    ui.encoderPosition = 0;
    scroll_screen(1, true);
    assert(encoderTopLine == 0 && MENU_VISIBLE_ROWS == 4);
    for (int i = 0; i < count; ++i) {
      ui.encoderPosition = i;
      scroll_screen(1, true);
      assert(encoderTopLine == (i / 4) * 4);
      const int top = encoderTopLine;
      Ghost5::page(1);
      scroll_screen(1, true);
      assert(encoderTopLine == (top + 4 < count ? top + 4 : top));
      Ghost5::page(-1);
      scroll_screen(1, true);
      assert(encoderTopLine == (top + 4 < count ? top : _MAX(0, top - 4)));
    }
  }
  ui.currentScreen = menu_pause_option;
  scroll_screen(1, true);
  assert(MENU_VISIBLE_ROWS == 6);
  ui.currentScreen = nullptr;
  scroll_screen(6, false);
  assert(MENU_VISIBLE_ROWS == 6);

  ui.encoderPosition = 15;
  tap(INCREASE, 10); redraw();
  assert(ui.encoderPosition == 20 && value == 5 && !callbacks);
  tap(BACK);
  assert(ui.closed && value == 5 && !callbacks);
  ui.closed = false;
  ui.encoderPosition = 4;
  tap(DECREASE, 5); redraw();
  assert(ui.encoderPosition == 0);
  ui.lcd_clicked = true; redraw();
  assert(ui.closed && value == -10 && callbacks == 1);
  MenuEditItemBase::liveEdit = true;
  tap(INCREASE); redraw();
  assert(value == -9 && callbacks == 2);
  tap(CONFIRM); assert(ui.selection && ui.use_click());
  tap(CANCEL); assert(!ui.selection && ui.use_click());
  puts("PASS: paging, pause layout, edit bounds, cancel, apply, live updates, confirmation");
}
