#include <lvgl.h>
#include <src/drivers/sdl/lv_sdl_keyboard.h>
#include <src/drivers/sdl/lv_sdl_mouse.h>
#include <src/drivers/sdl/lv_sdl_window.h>
#include <stdio.h>
#include "font_loader.h"
#include "nav_bar.h"

#define WINDOW_WIDTH  1280
#define WINDOW_HEIGHT 800

int main(void) {
  lv_init();

  lv_display_t *display = lv_sdl_window_create(WINDOW_WIDTH, WINDOW_HEIGHT);
  if (!display) {
    return 1;
  }
  lv_sdl_window_set_title(display, "LVGL Hello World");
  lv_sdl_mouse_create();
  lv_sdl_keyboard_create();

  lv_obj_t *screen = lv_screen_active();
  const char *font_path = NULL;
  lv_font_t *korean_font = load_korean_font(&font_path);

  if (!korean_font) {
    fprintf(stderr, "Failed to load a Korean-capable font.\n");
  } else {
    fprintf(stderr, "Loaded Korean font: %s\n", font_path);
  }

  lv_obj_t *label = lv_label_create(screen);
  lv_label_set_text(label, korean_font ? "Active tab: 홈" : "Active tab: Home");
  if (korean_font) {
    lv_obj_set_style_text_font(label, korean_font, 0);
  }
  lv_obj_align(label, LV_ALIGN_CENTER, 0, -20);

  create_bottom_nav_bar(screen, label, korean_font);

  while (1) {
    uint32_t delay_ms = lv_timer_handler();
    if (delay_ms > 16) {
      delay_ms = 16;
    }
    lv_delay_ms(delay_ms);
  }

  return 0;
}
