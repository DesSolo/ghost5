#pragma once

#include "ghost5_ui.h"
extern bool draw_menu_navigation;

namespace Ghost5 {
  namespace Service {
    inline void center(int width, int y, const char *label, uint16_t color = COLOR_MENU_TEXT) {
      tft_string.set(label);
      tft_string.trim();
      tft_string.fit_width(width - 8);
      tft.add_text(tft_string.center(width), y, color, tft_string);
    }

    inline void heading(const char *title, screenFunc_t back = nullptr) {
      touch.clear();
      draw_menu_navigation = false;
      if (back) back_button(back);
      const int x = back ? 120 : 0;
      tft.canvas(x, 0, 480 - x, 52);
      tft.set_background(COLOR_BACKGROUND);
      tft_string.set(title);
      tft_string.fit_width(464 - x);
      tft.add_text(468 - x - tft_string.width(), 11, COLOR_MENU_TEXT, tft_string);
    }

    inline void message(const char *title, MarlinImage image, const char *main,
                        const char *detail = nullptr, uint16_t color = COLOR_MENU_VALUE) {
      heading(title);
      tft.canvas(12, 53, 456, 190);
      tft.set_background(COLOR_BACKGROUND);
      sprite((456 - Images[image].width) / 2, 19, image, color);
      center(456, 83, main);
      if (detail) center(456, 126, detail, 0xBE5A);
    }

    inline void homing() {
      message("Парковка", imgGhostServiceHome, "Парковка XYZ", "Поиск нулевого положения");
    }

    inline void done(screenFunc_t action) {
      control(12, 256, 456, 52, "Готово", BUTTON, (intptr_t)action, COLOR_MENU_VALUE);
    }
  }
}
