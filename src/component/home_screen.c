#include "home_screen.h"

#include "src/util/dbus_jivi_api.h"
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

  home->summary_label = lv_label_create(home->container);
  lv_label_set_text(home->summary_label, "연결된 기기 목록");
  if (home->font) {
    lv_obj_set_style_text_font(home->summary_label, home->font, 0);
  }

  home->list = lv_list_create(home->container);
  lv_obj_set_size(home->list, lv_pct(100), lv_pct(100));

  LOG_DEBUG(LOG_TAG, "Home screen created");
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
  if (!home || !home->summary_label || !home->list) {
    LOG_ERROR(LOG_TAG, "home_screen_refresh called before initialization");
    return;
  }

  char devices[JIVI_DBUS_LIST_MAX_COUNT][JIVI_DBUS_ITEM_TEXT_LEN];
  int device_count =
      jivi_dbus_get_device_id_path_list(devices, JIVI_DBUS_LIST_MAX_COUNT);

  lv_obj_clean(home->list);
  if (home->font) {
    lv_obj_set_style_text_font(home->list, home->font, 0);
  }

  if (device_count < 0) {
    LOG_ERROR(LOG_TAG, "Failed to fetch device list from D-Bus");
    lv_label_set_text(home->summary_label, "기기 목록을 불러오지 못했습니다.");
    if (home->font) {
      lv_obj_set_style_text_font(home->summary_label, home->font, 0);
    }
    lv_obj_t *label = lv_label_create(home->list);
    lv_label_set_text(label, "dbus-send 실행에 실패했습니다.");
    if (home->font) {
      lv_obj_set_style_text_font(label, home->font, 0);
    }
    return;
  }

  lv_label_set_text_fmt(home->summary_label, "연결된 기기 %d대", device_count);
  LOG_INFO(LOG_TAG, "Device list refreshed: %d devices", device_count);
  if (home->font) {
    lv_obj_set_style_text_font(home->summary_label, home->font, 0);
  }

  if (device_count == 0) {
    lv_obj_t *label = lv_label_create(home->list);
    lv_label_set_text(label, "연결된 기기가 없습니다.");
    if (home->font) {
      lv_obj_set_style_text_font(label, home->font, 0);
    }
    return;
  }

  for (int i = 0; i < device_count; i++) {
    lv_obj_t *button = lv_list_add_button(home->list, NULL, devices[i]);
    if (home->font) {
      lv_obj_set_style_text_font(button, home->font, 0);
    }
  }
}
