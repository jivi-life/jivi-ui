#ifndef HOME_SCREEN_H
#define HOME_SCREEN_H

#include <stdbool.h>
#include <lvgl.h>
#include "name_editor.h"
#include "light_widget.h"
#include "light_toggle_widget.h"
#include "light_detail_widget.h"

typedef struct {
  lv_obj_t *container;
  lv_obj_t *summary_label;
  lv_obj_t *list;
  const lv_font_t *font;
  light_widget_t living_room_light_widget;
  light_toggle_widget_t living_room_toggle_widget;
  light_detail_widget_t living_room_detail_widget;
  name_editor_t name_editor;
  void *editing_card_ctx;
} home_screen_t;

void home_screen_create(home_screen_t *home, lv_obj_t *parent,
                        const lv_font_t *font);
void home_screen_show(home_screen_t *home, bool visible);
void home_screen_refresh(home_screen_t *home);

#endif
