#ifndef HOME_SCREEN_H
#define HOME_SCREEN_H

#include <stdbool.h>
#include <lvgl.h>

typedef struct {
  lv_obj_t *container;
  lv_obj_t *summary_label;
  lv_obj_t *list;
  const lv_font_t *font;
  bool has_korean_font;
} home_screen_t;

void home_screen_create(home_screen_t *home, lv_obj_t *parent,
                        const lv_font_t *font);
void home_screen_show(home_screen_t *home, bool visible);
void home_screen_refresh(home_screen_t *home);

#endif
