#ifndef LIGHT_DETAIL_WIDGET_H
#define LIGHT_DETAIL_WIDGET_H

#include <stdbool.h>
#include <lvgl.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
  lv_obj_t *card;
  lv_obj_t *switch_obj;
  lv_obj_t *temp_label;
  lv_obj_t *up_button;
  lv_obj_t *down_button;
  const lv_font_t *font;
} light_detail_widget_t;

void light_detail_widget_create(light_detail_widget_t *widget, lv_obj_t *parent,
                                const lv_font_t *font, const char *title,
                                int temperature, bool enabled,
                                const char *timer_text);

#ifdef __cplusplus
}
#endif

#endif
