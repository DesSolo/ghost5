#pragma once

#include "tft.h"
#include "touch.h"

namespace Ghost5 {
  extern uint8_t edit_step;
  void numeric_editor(const char *value, const char *before, bool live,
                      screenFunc_t minus, screenFunc_t plus, screenFunc_t apply);

  enum class Style : uint8_t { Normal, Selected, Confirm };

  inline void button(const uint16_t x, const uint16_t y, const uint16_t w, const uint16_t h,
                     const char *label, screenFunc_t action, const Style style = Style::Normal) {
    const bool selected = style == Style::Selected;
    tft.canvas(x, y, w, h);
    tft.set_background(selected ? COLOR_MENU_VALUE : COLOR_SELECTION_BG);
    if (style == Style::Confirm)
      tft.add_rectangle(0, 0, w, h, COLOR_CONTROL_CONFIRM);
    tft_string.set(label);
    tft.add_text(tft_string.center(w), (h - tft_string.font_height()) / 2,
                 selected ? COLOR_BACKGROUND : COLOR_MENU_TEXT, tft_string, w);
    touch.add_control(BUTTON, x, y, w, h, (intptr_t)action);
  }

  inline void sprite(int x, int y, MarlinImage image, uint16_t color, uint16_t bg = COLOR_BACKGROUND) {
    tft.add_image(x, y, image, color, bg, bg);
  }

  inline void rounded_panel(int x, int y, int w, int h, uint16_t bg) {
    tft.canvas(x, y, w, h);
    tft.set_background(bg);
    for (uint8_t i = 0; i < 4; ++i)
      sprite(i & 1 ? w - 8 : 0, i & 2 ? h - 8 : 0, MarlinImage(imgGhostCorner0 + i), bg);
  }

  inline void control(int x, int y, int w, int h, const char *label, TouchControlType type,
                      intptr_t data = 0, uint16_t bg = COLOR_SELECTION_BG) {
    rounded_panel(x, y, w, h, bg);
    tft_string.set(label);
    tft_string.trim();
    tft_string.fit_width(w - 12);
    tft.add_text(tft_string.center(w), (h - tft_string.font_height()) / 2,
                 bg == COLOR_SELECTION_BG ? COLOR_MENU_TEXT : COLOR_BACKGROUND, tft_string);
    touch.add_control(type, x, y, w, h, data);
  }

  inline void back_button(screenFunc_t back) {
    rounded_panel(12, 5, 104, 43, COLOR_SELECTION_BG);
    sprite(9, 9, imgGhostBack, COLOR_MENU_VALUE, COLOR_SELECTION_BG);
    sprite(38, 9, imgGhostBackText, COLOR_MENU_TEXT, COLOR_SELECTION_BG);
    touch.add_control(BUTTON, 12, 5, 104, 43, (intptr_t)back);
  }

  inline void section_header(MarlinImage title, screenFunc_t back) {
    back_button(back);
    const uint16_t width = Images[title].width;
    tft.canvas(468 - width, 14, width, 24);
    tft.set_background(COLOR_BACKGROUND);
    sprite(0, 0, title, COLOR_MENU_TEXT);
  }

  inline void option(uint8_t slot, MarlinImage label, screenFunc_t action,
                     bool wide = false, uint16_t color = COLOR_MENU_TEXT) {
    const int x = 12 + slot % 2 * 232, y = 53 + slot / 2 * 88;
    const int w = wide ? 456 : 224;
    rounded_panel(x, y, w, 80, COLOR_SELECTION_BG);
    sprite((w - Images[label].width) / 2, 28, label, action ? color : COLOR_CONTROL_DISABLED, COLOR_SELECTION_BG);
    if (action) touch.add_control(BUTTON, x, y, w, 80, (intptr_t)action);
  }

  inline void setting(uint8_t slot, screenFunc_t action) {
    option(slot, MarlinImage(imgGhostSetting0 + slot), action, false,
           slot == 5 ? COLOR_CONTROL_CANCEL : COLOR_MENU_TEXT);
  }

  inline void tile(const uint8_t slot, screenFunc_t action) {
    constexpr uint16_t w = 146, h = 123;
    const uint16_t x = 12 + slot % 3 * 155, y = 53 + slot / 3 * 132;
    const uint16_t bg = slot ? COLOR_SELECTION_BG : COLOR_MENU_VALUE;
    rounded_panel(x, y, w, h, bg);
    sprite(56, 31, MarlinImage(imgGhostPrint + slot), slot ? COLOR_MENU_VALUE : COLOR_BACKGROUND, bg);
    sprite(13, 70, MarlinImage(imgGhostLabel0 + slot), slot ? COLOR_MENU_TEXT : COLOR_BACKGROUND, bg);
    touch.add_control(BUTTON, x, y, w, h, (intptr_t)action);
  }

  inline void header(screenFunc_t home, screenFunc_t more) {
    tft.canvas(0, 0, 480, 53);
    tft.set_background(COLOR_BACKGROUND);
    sprite(12, 14, imgGhostBack, COLOR_MENU_VALUE);
    sprite(42, 14, imgGhostBrand, COLOR_MENU_TEXT);
    sprite(424, 14, imgGhostMore, COLOR_MENU_VALUE);
    touch.add_control(BUTTON, 0, 0, 150, 53, (intptr_t)home);
    touch.add_control(BUTTON, 380, 0, 100, 53, (intptr_t)more);
  }
}
