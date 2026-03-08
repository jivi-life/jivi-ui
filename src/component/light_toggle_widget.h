#ifndef LIGHT_TOGGLE_WIDGET_H
#define LIGHT_TOGGLE_WIDGET_H

#include <stdbool.h>
#include <lvgl.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
  lv_obj_t *card;
  lv_obj_t *switch_obj;
  const lv_font_t *font;
} light_toggle_widget_t;

void light_toggle_widget_create(light_toggle_widget_t *widget, lv_obj_t *parent,
                                const lv_font_t *font, const char *title,
                                bool enabled);

#ifdef __cplusplus
}
#endif

#endif
