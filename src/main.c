#include <lvgl.h>
#include <src/drivers/sdl/lv_sdl_keyboard.h>
#include <src/drivers/sdl/lv_sdl_mouse.h>
#include <src/drivers/sdl/lv_sdl_window.h>
#include <stdbool.h>
#include <stdio.h>
#include "src/component/home_screen.h"
#include "src/component/nav_bar.h"
#include "src/util/font_loader.h"

#define WINDOW_WIDTH  1280
#define WINDOW_HEIGHT 800
#define NAV_BAR_HEIGHT 60

typedef struct {
  home_screen_t home_screen;
  lv_obj_t *placeholder_label;
  const lv_font_t *font;
  bool has_korean_font;
} app_state_t;

static void apply_font_if_exists(lv_obj_t *obj, const lv_font_t *font) {
  if (obj && font) {
    lv_obj_set_style_text_font(obj, font, 0);
  }
}

static void on_tab_changed(uint32_t tab_index, const char *tab_name, void *user_data) {
  app_state_t *state = (app_state_t *)user_data;
  if (!state || !state->placeholder_label) {
    return;
  }

  if (tab_index == 0) {
    home_screen_show(&state->home_screen, true);
    lv_obj_add_flag(state->placeholder_label, LV_OBJ_FLAG_HIDDEN);
    home_screen_refresh(&state->home_screen);
  } else {
    home_screen_show(&state->home_screen, false);
    lv_obj_clear_flag(state->placeholder_label, LV_OBJ_FLAG_HIDDEN);
    lv_label_set_text_fmt(state->placeholder_label,
                          state->has_korean_font ? "%s 화면 준비중" : "%s screen coming soon",
                          tab_name);
    apply_font_if_exists(state->placeholder_label, state->font);
  }
}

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
  app_state_t app_state = {0};
  app_state.font = korean_font;
  app_state.has_korean_font = (korean_font != NULL);

  if (!korean_font) {
    fprintf(stderr, "Failed to load a Korean-capable font.\n");
  } else {
    fprintf(stderr, "Loaded Korean font: %s\n", font_path);
  }

  lv_obj_t *content_area = lv_obj_create(screen);
  lv_obj_set_size(content_area, lv_pct(100), WINDOW_HEIGHT - NAV_BAR_HEIGHT);
  lv_obj_align(content_area, LV_ALIGN_TOP_MID, 0, 0);
  lv_obj_set_style_border_width(content_area, 0, 0);
  lv_obj_set_style_bg_opa(content_area, LV_OPA_TRANSP, 0);
  lv_obj_set_style_pad_all(content_area, 0, 0);

  app_state.placeholder_label = lv_label_create(content_area);
  lv_label_set_text(app_state.placeholder_label,
                    korean_font ? "화면 준비중" : "Screen coming soon");
  apply_font_if_exists(app_state.placeholder_label, korean_font);
  lv_obj_align(app_state.placeholder_label, LV_ALIGN_CENTER, 0, 0);
  lv_obj_add_flag(app_state.placeholder_label, LV_OBJ_FLAG_HIDDEN);

  home_screen_create(&app_state.home_screen, content_area, korean_font);
  home_screen_refresh(&app_state.home_screen);

  create_bottom_nav_bar_with_callback(screen, NULL, korean_font,
                                      on_tab_changed, &app_state);

  while (1) {
    uint32_t delay_ms = lv_timer_handler();
    if (delay_ms > 16) {
      delay_ms = 16;
    }
    lv_delay_ms(delay_ms);
  }

  return 0;
}
