#ifndef NAV_BAR_H
#define NAV_BAR_H

#include <lvgl.h>

typedef struct {
  int32_t nav_height;
  int32_t nav_radius;
  int32_t nav_padding;
  uint32_t nav_bg_color;
  lv_flex_align_t flex_main_align;
  lv_flex_align_t flex_cross_align;
  lv_flex_align_t flex_track_align;
  int32_t button_width;
  int32_t button_height;
  int32_t button_radius;
  uint32_t button_bg_color;
  uint32_t button_pressed_bg_color;
  const char **tabs;
  uint32_t tab_count;
} nav_bar_style_t;

typedef void (*nav_tab_changed_cb_t)(uint32_t tab_index, const char *tab_name,
                                     void *user_data);

extern const nav_bar_style_t NAV_BAR_STYLE_DEFAULT;

lv_obj_t *create_bottom_nav_bar(lv_obj_t *parent, lv_obj_t *content_label,
                                const lv_font_t *font);
lv_obj_t *create_bottom_nav_bar_with_callback(lv_obj_t *parent,
                                              lv_obj_t *content_label,
                                              const lv_font_t *font,
                                              nav_tab_changed_cb_t on_tab_changed,
                                              void *user_data);
lv_obj_t *create_bottom_nav_bar_with_style(lv_obj_t *parent,
                                           lv_obj_t *content_label,
                                           const lv_font_t *font,
                                           const nav_bar_style_t *style);

#endif
