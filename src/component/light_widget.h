#ifndef LIGHT_WIDGET_H
#define LIGHT_WIDGET_H

#include <stdbool.h>
#include <lvgl.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
  lv_obj_t *card;
  lv_obj_t *switch_obj;
  lv_obj_t *slider;
  lv_obj_t *value_label;
  const lv_font_t *font;
} light_widget_t;

void light_widget_create(light_widget_t *widget, lv_obj_t *parent,
                         const lv_font_t *font, const char *title,
                         int brightness_percent, bool enabled);

#ifdef __cplusplus
}
#endif

#endif
