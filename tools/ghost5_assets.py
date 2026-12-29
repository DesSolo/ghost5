"""Regenerate TFT sprites from the Ghost 5 HTML mockups. Requires CairoSVG, Pillow and Liberation Sans."""
import ast
import io
import re
from pathlib import Path

import cairosvg
from PIL import Image

root = Path(__file__).resolve().parents[1]
ui = (root / "ghost5-ui.html").read_text()
paths = ast.literal_eval(re.search(r"^const paths=(.*)$", ui, re.M)[1])
paths.extend(ast.literal_eval("[" + re.search(r"^paths.push\((.*)\)$", ui, re.M)[1] + "]"))
out = root / "firmware/Marlin/src/lcd/tft"
assets = []


def sprite(name, w, h, body):
    svg = f'<svg xmlns="http://www.w3.org/2000/svg" width="{w}" height="{h}">{body}</svg>'
    alpha = Image.open(io.BytesIO(cairosvg.svg2png(bytestring=svg.encode()))).getchannel("A")
    # Marlin's GREYSCALE4 palette maps indices 8..15 from background to foreground.
    pixels = [8 + round(a * 7 / 255) for a in alpha.getdata()]
    data = bytes(a * 16 + b for a, b in zip(pixels[::2], pixels[1::2]))
    assets.append((name, w, h, data))


def label(name, text, w, size=16, weight=400):
    sprite(name, w, 24, f'<text x="{w//2}" y="18" text-anchor="middle" font-family="Liberation Sans" font-weight="{weight}" font-size="{size}">{text}</text>')


for i, name in enumerate(["Print", "Heat", "Move", "Spool", "Level", "Sliders", "Back", "Therm", "Bed", "Wifi", "Grid"]):
    size = 34 if i < 6 else 24
    sprite(name, size, size, f'<path transform="scale({size/24})" d="{paths[i]}" stroke="black" stroke-width="1.7" fill="none" stroke-linecap="round" stroke-linejoin="round"/>')

for i, text in enumerate(["Печать", "Нагрев", "Движение", "Филамент", "Калибровка", "Настройки"]):
    label(f"Label{i}", text, 120, 18, 700)
label("Brand", "GHOST 5", 84, 18, 700)
label("More", "Ещё", 44, 16, 700)
label("BackText", "Назад", 56, 16, 700)
label("SettingsTitle", "Настройки", 104, 18, 700)
for i, text in enumerate(["Экран и звук", "Параметры осей", "Расширенные", "О принтере", "Сохранить", "Сброс настроек"]):
    label(f"Setting{i}", text, 144, 16, 700)
for name, text, width in [
    ("SoundOn", "Звук включён", 120), ("SoundOff", "Звук выключен", 132),
    ("TouchSetup", "Калибровка сенсора", 180),
    ("Speed", "Макс. скорость", 134), ("Accel", "Ускорение", 100),
    ("Steps", "Шаги на мм", 108), ("Jerk", "Рывок", 66),
    ("Shaping", "Input Shaping", 120),
    ("Corners", "Выравнивание стола", 184), ("Mesh", "Сетка стола", 112),
]:
    label(name, text, width, 16, 700)
label("Ready", "Готов к печати", 116)
label("Nozzle", "Сопло", 62, 18)
label("Plate", "Стол", 48, 18)
label("Menu", "Меню", 70, 18, 700)
label("NoMedia", "Нет карты", 112, 18, 700)
label("Off", "/ выкл.", 64)
sprite("Dot", 10, 10, '<circle cx="5" cy="5" r="4"/>')
for name, text, width in [
    ("Paused", "Пауза", 60), ("Flow", "Поток", 60),
    ("Rate", "Скорость", 82), ("Fan", "Обдув", 62),
    ("Tune", "Настроить", 100), ("Resume", "Продолжить", 116),
    ("Stop", "Стоп", 48), ("Cancel", "Отмена", 72),
    ("ConfirmStop", "Остановить печать?", 192),
]:
    label(name, text, width, 16, 700)
job_icons = ast.literal_eval(re.search(r"^const jobIcons=({.*?^})", ui, re.M | re.S)[1])
job_icons["Tune"] = paths[5]
for name, path in job_icons.items():
    sprite("Job" + name, 24, 24, f'<path d="{path}" stroke="black" stroke-width="1.85" fill="none" stroke-linecap="round" stroke-linejoin="round"/>')
for action, caption, path in [
    ("Load", "Загрузить", "M12 3v18m-6-6 6 6 6-6"),
    ("Unload", "Выгрузить", "M12 21V3m-6 6 6-6 6 6"),
    ("Swap", "Заменить", "M7 21V3M2 8l5-5 5 5M17 3v18m-5-5 5 5 5-5"),
]:
    sprite(action, 36, 36, f'<path transform="scale(1.5)" d="{path}" stroke="black" stroke-width="1.8" fill="none" stroke-linecap="round" stroke-linejoin="round"/>')
    label(action + "Text", caption, 124, 18, 700)
for direction, angle in [("Up", 0), ("Right", 90), ("Down", 180), ("Left", 270)]:
    sprite("Jog" + direction, 24, 24, f'<path transform="rotate({angle} 12 12)" d="M12 20V4m-7 7 7-7 7 7" fill="none" stroke="black" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"/>')
sprite("JogHome", 28, 28, '<path transform="translate(2 2)" d="M2 11 12 3 22 11M5 9v12h5v-7h4v7h5V9" fill="none" stroke="black" stroke-width="1.8" stroke-linejoin="round"/>')
for name, text, width in [
    ("JogTool", "Экструдер", 92), ("TableUp", "Стол вверх", 98),
    ("TableDown", "Стол вниз", 92), ("JogStep", "Шаг, мм", 66),
    ("HomeAll", "Парковка XYZ", 124), ("CenterBed", "В центр стола", 128),
    ("MotorsOff", "Отключить моторы", 166),
    ("RetractE", "− Отвести", 96), ("FeedE", "+ Подать", 88),
]:
    label(name, text, width, 16, 700)
# Small outline icons shared by the Marlin lists and the interactive style mockup.
style = (root / "ghost5-style.html").read_text()
for icon in ("file", "folder", "left", "right", "speed", "fan", "flow", "stop"):
    path = re.search(rf"\b{icon}:'([^']+)'", style)[1]
    sprite("List" + icon.title(), 24, 24, f'<path d="{path}" stroke="black" stroke-width="1.8" fill="none" stroke-linecap="round" stroke-linejoin="round"/>')

service = (root / "ghost5-service.html").read_text()
for icon in ("save", "info"):
    path = re.search(rf"\b{icon}:'([^']+)'", service)[1]
    sprite("List" + icon.title(), 24, 24, f'<path d="{path}" stroke="black" stroke-width="1.8" fill="none" stroke-linecap="round" stroke-linejoin="round"/>')
for icon, size in (("cube", 68), ("pin", 30), ("home", 48), ("spool", 44), ("check", 48), ("save", 48)):
    path = re.search(rf"\b{icon}:'([^']+)'", service)[1]
    sprite("Service" + icon.title(), size, size, f'<path transform="scale({size/24})" d="{path}" stroke="black" stroke-width="1.7" fill="none" stroke-linecap="round" stroke-linejoin="round"/>')
sprite("BootTitle", 240, 48, '<text x="120" y="37" text-anchor="middle" font-family="Liberation Sans" font-weight="700" font-size="38" letter-spacing="5">GHOST 5</text>')
for name, radius in (("MeshPoint", 5), ("MeshActive", 8)):
    ring = '<circle cx="14" cy="14" r="13" stroke="black" stroke-width="2" fill="none"/>' if radius == 8 else ""
    sprite(name, 28, 28, f'<circle cx="14" cy="14" r="{radius}"/>' + ring)

for i in range(4):
    x, y = (0 if i & 1 else 8), (0 if i & 2 else 8)
    sprite(f"Corner{i}", 8, 8, f'<circle cx="{x}" cy="{y}" r="8"/>')

with (out / "ghost5_assets.inc").open("w") as f:
    print("// Generated by tools/ghost5_assets.py", file=f)
    for name, w, h, data in assets:
        print(f"GHOST_IMAGE({name}, {w}, {h},", file=f)
        for j in range(0, len(data), 24):
            print("  " + ",".join(f"0x{v:02x}" for v in data[j:j+24]) + ",", file=f)
        print(")", file=f)
