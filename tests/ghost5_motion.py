"""Run the Ghost 5 motion handlers on a host C++ compiler, with simulated hardware."""
import os
from pathlib import Path
import shlex
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
lcd = root / "firmware/Marlin/src/lcd"
controls = (lcd / "tft/ghost5_controls.cpp").read_text()
corners = (lcd / "menu/menu_bed_corners.cpp").read_text()


def section(source, start, end):
    first = source.index(start)
    return source[first:source.index(end, first)]


# Compile the production state transitions, excluding TFT drawing and board headers.
program = (Path(__file__).with_name("ghost5_motion.cpp")).read_text()
handlers = (
    "namespace Ghost5 {\n"
    + section(controls, "  static bool job()", "  static void text(")
    + "void movement() {}\n"
    + section(controls, "  enum class Jog", "  static void jog_steps")
    + "static void motor_options() {}\nstatic void manual_extruder() {}\n"
    + section(controls, "  enum Operation", "  static void operation_key")
    + section(controls, "  void service_filament()", "\n}\n#endif")
    + "\nvoid wizard() {}\n}\n"
    + section(corners, "    static int8_t selected_point;", "    static void tramming_screen() {")
    + "\nstatic void tramming_screen() {}\nstatic void _lcd_level_bed_corners_homing() {}\n"
)
with tempfile.TemporaryDirectory() as tmp:
    exe = Path(tmp) / "motion"
    compiler = shlex.split(os.environ.get("CXX", "c++"))
    subprocess.run([*compiler, "-std=c++14", "-x", "c++", "-", "-o", str(exe)],
                   input=program.replace("// HANDLERS", handlers), text=True, check=True)
    subprocess.run([exe], check=True)
