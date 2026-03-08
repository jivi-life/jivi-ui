#ifndef HOME_SCREEN_H
#define HOME_SCREEN_H

#include <stdbool.h>
#include <stdint.h>
#include <lvgl.h>
#include "light_widget.h"
#include "src/util/dbus_jivi_api.h"

typedef struct {
  char device_id[JIVI_DBUS_ITEM_TEXT_LEN];
  char endpoint_path[JIVI_DBUS_ITEM_TEXT_LEN * 2];
  char power_key[64];
  char brightness_key[64];
  int brightness_max_value;
  bool resolved;
  bool valid;
} home_widget_binding_t;

typedef struct {
  struct home_screen_t *home;
  uint32_t index;
} home_widget_event_ctx_t;

typedef struct home_screen_t {
  lv_obj_t *container;
  lv_obj_t *widget_box;
  lv_obj_t *widget_list;
  const lv_font_t *font;
  light_widget_t device_widgets[JIVI_DBUS_LIST_MAX_COUNT];
  home_widget_binding_t bindings[JIVI_DBUS_LIST_MAX_COUNT];
  home_widget_event_ctx_t event_ctx[JIVI_DBUS_LIST_MAX_COUNT];
  uint32_t device_widget_count;
} home_screen_t;

void home_screen_create(home_screen_t *home, lv_obj_t *parent,
                        const lv_font_t *font);
void home_screen_show(home_screen_t *home, bool visible);
void home_screen_refresh(home_screen_t *home);

#endif
