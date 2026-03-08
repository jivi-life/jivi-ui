#include "home_screen.h"

#include "src/util/log.h"
#include <string.h>

static const char *LOG_TAG = "home_screen";

void home_screen_create(home_screen_t *home, lv_obj_t *parent,
                        const lv_font_t *font) {
  if (!home || !parent) {
    LOG_ERROR(LOG_TAG, "home_screen_create called with invalid arguments");
    return;
  }

  memset(home, 0, sizeof(*home));
  home->font = font;

  home->container = lv_obj_create(parent);
  lv_obj_set_size(home->container, lv_pct(100), lv_pct(100));
  lv_obj_set_style_border_width(home->container, 0, 0);
  lv_obj_set_style_bg_opa(home->container, LV_OPA_TRANSP, 0);
  lv_obj_set_style_pad_left(home->container, 20, 0);
  lv_obj_set_style_pad_right(home->container, 20, 0);
  lv_obj_set_style_pad_top(home->container, 16, 0);
  lv_obj_set_style_pad_bottom(home->container, 16, 0);
  lv_obj_set_layout(home->container, LV_LAYOUT_FLEX);
  lv_obj_set_flex_flow(home->container, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(home->container, LV_FLEX_ALIGN_START,
                        LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
  lv_obj_set_style_pad_row(home->container, 12, 0);

  // Device-based widget branching will be reintroduced later.
  // For now, always render the light widget.
  light_widget_create(&home->living_room_light_widget, home->container, home->font,
                      "거실 조명", 68, true);

  LOG_DEBUG(LOG_TAG, "Home screen created (light widget only)");
}

void home_screen_show(home_screen_t *home, bool visible) {
  if (!home || !home->container) {
    return;
  }

  if (visible) {
    lv_obj_clear_flag(home->container, LV_OBJ_FLAG_HIDDEN);
  } else {
    lv_obj_add_flag(home->container, LV_OBJ_FLAG_HIDDEN);
  }
}

void home_screen_refresh(home_screen_t *home) {
  (void)home;
}
