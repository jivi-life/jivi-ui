#include <lvgl.h>
#include <src/drivers/sdl/lv_sdl_keyboard.h>
#include <src/drivers/sdl/lv_sdl_mouse.h>
#include <src/drivers/sdl/lv_sdl_window.h>
#include <stdbool.h>
#include <SDL2/SDL.h>
#include "src/component/home_screen.h"
#include "src/component/nav_bar.h"
#include "src/component/ui_style.h"
#include "src/util/font_loader.h"
#include "src/util/log.h"

#define WINDOW_WIDTH  1280
#define WINDOW_HEIGHT 800

static const char *LOG_TAG = "main";

typedef struct {
  home_screen_t home_screen;
  lv_obj_t *placeholder_label;
  const lv_font_t *font;
} app_state_t;

static void apply_font_if_exists(lv_obj_t *obj, const lv_font_t *font) {
  if (obj && font) {
    lv_obj_set_style_text_font(obj, font, 0);
  }
}

static void enable_kiosk_fullscreen(lv_display_t *display) {
  if (!display) {
    return;
  }

  lv_sdl_window_set_resizeable(display, false);
  SDL_Window *window = lv_sdl_window_get_window(display);
  if (!window) {
    LOG_WARN(LOG_TAG, "Failed to get SDL window handle");
    return;
  }

  if (SDL_SetWindowFullscreen(window, SDL_WINDOW_FULLSCREEN_DESKTOP) != 0) {
    LOG_WARN(LOG_TAG, "Failed to enable fullscreen: %s", SDL_GetError());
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
  } else {
    home_screen_show(&state->home_screen, false);
    lv_obj_clear_flag(state->placeholder_label, LV_OBJ_FLAG_HIDDEN);
    lv_label_set_text_fmt(state->placeholder_label, "%s 화면 준비중", tab_name);
    apply_font_if_exists(state->placeholder_label, state->font);
  }
}

int main(void) {
  lv_init();

  lv_display_t *display = lv_sdl_window_create(WINDOW_WIDTH, WINDOW_HEIGHT);
  if (!display) {
    return 1;
  }
  enable_kiosk_fullscreen(display);
  lv_sdl_window_set_title(display, "LVGL Hello World");
  lv_sdl_mouse_create();
  lv_sdl_keyboard_create();

  lv_obj_t *screen = lv_screen_active();
  lv_obj_set_style_pad_all(screen, 0, 0);
  lv_obj_set_style_bg_color(screen, lv_color_hex(ui_style::kScreenBgHex), 0);
  lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);
  lv_obj_set_layout(screen, LV_LAYOUT_FLEX);
  lv_obj_set_flex_flow(screen, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(screen, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START,
                        LV_FLEX_ALIGN_START);
  const char *font_path = NULL;
  lv_font_t *korean_font = load_korean_font(&font_path);
  app_state_t app_state = {0};
  app_state.font = korean_font;

  if (!korean_font) {
    LOG_WARN(LOG_TAG, "Failed to load a Korean-capable font.");
  } else {
    LOG_INFO(LOG_TAG, "Loaded Korean font: %s", font_path);
  }

  lv_obj_t *content_area = lv_obj_create(screen);
  lv_obj_set_size(content_area, lv_pct(100), LV_SIZE_CONTENT);
  lv_obj_set_flex_grow(content_area, 1);
  lv_obj_set_style_border_width(content_area, 0, 0);
  lv_obj_set_style_bg_opa(content_area, LV_OPA_TRANSP, 0);
  lv_obj_set_style_pad_all(content_area, 0, 0);

  app_state.placeholder_label = lv_label_create(content_area);
  lv_label_set_text(app_state.placeholder_label, "화면 준비중");
  apply_font_if_exists(app_state.placeholder_label, korean_font);
  lv_obj_align(app_state.placeholder_label, LV_ALIGN_CENTER, 0, 0);
  lv_obj_add_flag(app_state.placeholder_label, LV_OBJ_FLAG_HIDDEN);

  home_screen_create(&app_state.home_screen, content_area, korean_font);

  lv_obj_t *nav_bar = create_bottom_nav_bar(screen, NULL, korean_font,
                                            on_tab_changed, &app_state);
  if (nav_bar) {
    lv_obj_move_to_index(nav_bar, 0);
  }

  while (1) {
    uint32_t delay_ms = lv_timer_handler();
    if (delay_ms > 16) {
      delay_ms = 16;
    }
    lv_delay_ms(delay_ms);
  }

  return 0;
}
