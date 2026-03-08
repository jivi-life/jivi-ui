#ifndef HOME_SCREEN_H
#define HOME_SCREEN_H

#include <stdbool.h>
#include <stdint.h>
#include <lvgl.h>
#include "light_widget.h"
#include "src/util/dbus_jivi_api.h"

typedef struct {
  lv_obj_t *container;
  lv_obj_t *widget_list;
  const lv_font_t *font;
  light_widget_t device_widgets[JIVI_DBUS_LIST_MAX_COUNT];
  uint32_t device_widget_count;
} home_screen_t;

void home_screen_create(home_screen_t *home, lv_obj_t *parent,
                        const lv_font_t *font);
void home_screen_show(home_screen_t *home, bool visible);
void home_screen_refresh(home_screen_t *home);

#endif
