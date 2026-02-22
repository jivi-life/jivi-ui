#ifndef NAME_EDITOR_H
#define NAME_EDITOR_H

#include <lvgl.h>

#define NAME_EDITOR_KB_CTRL_MAX 64

typedef void (*name_editor_submit_cb_t)(const char *new_name, void *user_data);
typedef void (*name_editor_cancel_cb_t)(void *user_data);

typedef struct {
  lv_obj_t *keyboard;
  lv_obj_t *active_input;
  name_editor_submit_cb_t on_submit;
  name_editor_cancel_cb_t on_cancel;
  void *user_data;
  const lv_font_t *font;
  lv_buttonmatrix_ctrl_t kb_ctrl_lc[NAME_EDITOR_KB_CTRL_MAX];
  lv_buttonmatrix_ctrl_t kb_ctrl_uc[NAME_EDITOR_KB_CTRL_MAX];
  lv_buttonmatrix_ctrl_t kb_ctrl_spec[NAME_EDITOR_KB_CTRL_MAX];
  lv_buttonmatrix_ctrl_t kb_ctrl_ko[NAME_EDITOR_KB_CTRL_MAX];
} name_editor_t;

void name_editor_create(name_editor_t *editor, lv_obj_t *parent,
                        const lv_font_t *font);
lv_obj_t *name_editor_create_input(name_editor_t *editor, lv_obj_t *parent);
void name_editor_start(name_editor_t *editor, lv_obj_t *input,
                       const char *initial_text,
                       name_editor_submit_cb_t on_submit,
                       name_editor_cancel_cb_t on_cancel, void *user_data);
void name_editor_stop(name_editor_t *editor);

#endif
