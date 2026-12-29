"""Host checks for Ghost 5 TFT paging, edit callbacks and touch controls."""
import os
from pathlib import Path
import shlex
import subprocess
import tempfile

lcd = Path(__file__).resolve().parents[1] / "firmware/Marlin/src/lcd"


def section(file, start, end):
    source = (lcd / file).read_text()
    i = source.index(start)
    return source[i:source.index(end, i)]


program = Path(__file__).with_suffix(".cpp").read_text()
for mark, file, start, end in [
    ("VIEW", "tft/ui_480x320.cpp", "    static bool idle()", "    static void idle_header"),
    ("STEP_BUTTONS", "tft/ui_480x320.cpp", "      const auto step = []", "      if (!live) control("),
    ("FONT", "tft/fontdata/helvetica_18.cpp", "extern const uint8_t Helvetica18[", "#else"),
    ("GLYPH", "tft/tft_string.h", "typedef struct __attribute__((__packed__))", "class TFT_String"),
    ("FIT", "tft/tft_string.cpp", "void TFT_String::fit_width(", "void TFT_String::rtrim("),
    ("ZIGZAG", "../feature/bedlevel/mbl/mesh_bed_leveling.h", "  static void zigzag(", "  static void set_zigzag_z("),
    ("RESUMABLE", "menu/menu_main.cpp", "  static bool can_resume_job()", "  static bool job_active()"),
    ("FIELDS", "tft/ghost5_controls.cpp", "  enum Field", "  static void apply()"),
    ("APPLY", "tft/ghost5_controls.cpp", "  static void apply()", "  static void editor()"),
    ("OPEN_EDIT", "tft/ghost5_controls.cpp", "  static void edit(Field", "  static void choose("),
    ("PROBE_CANCEL", "../gcode/bedlevel/mbl/G29.cpp", "  void Ghost5::cancel_mesh_probe()", "#endif"),
    ("MESH", "menu/menu_bed_leveling.cpp", "  #ifdef GHOST5_MESH\n    // G29 S1", "  #if ENABLED(PROBE_MANUALLY)\n    extern bool g29_in_progress;"),
    ("FILE_LOOKUP", "../sd/cardreader.cpp", "void CardReader::selectByIndex(", "// Get file/folder info for an item by name"),
    ("INDEX", "marlinui.h", "  using menu_index_t = int32_t;", "#else"),
    ("LOOP", "menu/menu_item.h", "#define SCREEN_OR_MENU_LOOP", "/**\n * MENU_ITEM generates"),
    ("ROWS", "menu/menu.h", "    constexpr uint8_t rows", "    extern bool list_active"),
    ("PAGE", "tft/ghost5_list.h", "  static void page(", "  void navigation("),
    ("SCROLL", "menu/menu.cpp", "void scroll_screen(", "#if HAS_LINE_TO_Z"),
    ("EDIT", "menu/menu.cpp", "void MenuEditItemBase::edit_screen(", "// Going to an edit screen"),
    ("TOUCH", "tft/touch.cpp", "    case BACK:", "    case MENU_CLICK:"),
    ("DELTA", "tft/touch.cpp", "    case INCREASE:", "    case HEATER:"),
    ("CHOICE", "tft/touch.cpp", "    case CANCEL:", "    case MENU_ITEM:"),
]:
    program = program.replace("// " + mark, section(file, start, end))

with tempfile.TemporaryDirectory() as tmp:
    exe = Path(tmp) / "menu"
    compiler = shlex.split(os.environ.get("CXX", "c++"))
    subprocess.run([*compiler, "-std=c++14", "-x", "c++", "-", "-o", str(exe)],
                   input=program, text=True, check=True)
    subprocess.run([exe], check=True)
