#include "name_editor.h"

#include <string.h>

#define HANGUL_BASE 0xAC00
#define HANGUL_END 0xD7A3

static const char * const NAME_EDITOR_KB_MAP_LC[] = {
    "한/영", "1#", "q", "w", "e", "r", "t", "y", "u", "i", "o", "p", "지움", "\n",
    "ABC", "a", "s", "d", "f", "g", "h", "j", "k", "l", "완료", "\n",
    "-", "_", "z", "x", "c", "v", "b", "n", "m", ".", ",", "/", "\n",
    "취소", "<", "공백", ">", "완료", ""
};

static const char * const NAME_EDITOR_KB_MAP_UC[] = {
    "한/영", "1#", "Q", "W", "E", "R", "T", "Y", "U", "I", "O", "P", "지움", "\n",
    "abc", "A", "S", "D", "F", "G", "H", "J", "K", "L", "완료", "\n",
    "-", "_", "Z", "X", "C", "V", "B", "N", "M", ".", ",", "/", "\n",
    "취소", "<", "공백", ">", "완료", ""
};

static const char * const NAME_EDITOR_KB_MAP_SPEC[] = {
    "한/영", "abc", "1", "2", "3", "4", "5", "6", "7", "8", "9", "0", "지움", "\n",
    "ABC", "+", "&", "/", "*", "=", "%", "!", "?", "#", "@", "완료", "\n",
    "\\", "$", "(", ")", "{", "}", "[", "]", ";", "\"", "'", "-", "\n",
    "취소", "<", "공백", ">", "완료", ""
};

static const char * const NAME_EDITOR_KB_MAP_KO[] = {
    "한/영", "1#", "ㅂ", "ㅈ", "ㄷ", "ㄱ", "ㅅ", "ㅛ", "ㅕ", "ㅑ", "ㅐ", "ㅔ", "지움", "\n",
    "ABC", "ㅁ", "ㄴ", "ㅇ", "ㄹ", "ㅎ", "ㅗ", "ㅓ", "ㅏ", "ㅣ", "완료", "\n",
    "ㅋ", "ㅌ", "ㅊ", "ㅍ", "ㅠ", "ㅜ", "ㅡ", ".", ",", "?", "/", "\n",
    "취소", "<", "공백", ">", "완료", ""
};

static lv_buttonmatrix_ctrl_t ctrl_for_key(const char *txt) {
  if (!txt) {
    return (lv_buttonmatrix_ctrl_t)(LV_BUTTONMATRIX_CTRL_POPOVER | 1);
  }
  if (strcmp(txt, "한/영") == 0 || strcmp(txt, "ABC") == 0 ||
      strcmp(txt, "abc") == 0 || strcmp(txt, "1#") == 0 ||
      strcmp(txt, "취소") == 0 || strcmp(txt, "완료") == 0) {
    return (lv_buttonmatrix_ctrl_t)(LV_KEYBOARD_CTRL_BUTTON_FLAGS | 2);
  }
  if (strcmp(txt, "공백") == 0) {
    return (lv_buttonmatrix_ctrl_t)6;
  }
  if (strcmp(txt, "지움") == 0) {
    return (lv_buttonmatrix_ctrl_t)(LV_BUTTONMATRIX_CTRL_CHECKED | 2);
  }
  if (strcmp(txt, "<") == 0 || strcmp(txt, ">") == 0) {
    return (lv_buttonmatrix_ctrl_t)(LV_BUTTONMATRIX_CTRL_CHECKED | 2);
  }
  return (lv_buttonmatrix_ctrl_t)(LV_BUTTONMATRIX_CTRL_POPOVER | 1);
}

static void build_keyboard_ctrl_map(const char * const map[],
                                    lv_buttonmatrix_ctrl_t *out_ctrl,
                                    size_t max_count) {
  if (!map || !out_ctrl || max_count == 0) {
    return;
  }

  size_t index = 0;
  for (size_t i = 0; map[i] && map[i][0] != '\0'; i++) {
    if (strcmp(map[i], "\n") == 0) {
      continue;
    }
    if (index >= max_count) {
      break;
    }
    out_ctrl[index++] = ctrl_for_key(map[i]);
  }
}

static const uint32_t CHOSEONG_TABLE[19] = {
    0x3131, 0x3132, 0x3134, 0x3137, 0x3138, 0x3139, 0x3141, 0x3142, 0x3143,
    0x3145, 0x3146, 0x3147, 0x3148, 0x3149, 0x314A, 0x314B, 0x314C, 0x314D,
    0x314E};

static const uint32_t JUNGSEONG_TABLE[21] = {
    0x314F, 0x3150, 0x3151, 0x3152, 0x3153, 0x3154, 0x3155,
    0x3156, 0x3157, 0x3158, 0x3159, 0x315A, 0x315B, 0x315C,
    0x315D, 0x315E, 0x315F, 0x3160, 0x3161, 0x3162, 0x3163};

static const uint32_t JONGSEONG_TABLE[28] = {
    0x0000, 0x3131, 0x3132, 0x3133, 0x3134, 0x3135, 0x3136, 0x3137, 0x3139,
    0x313A, 0x313B, 0x313C, 0x313D, 0x313E, 0x313F, 0x3140, 0x3141, 0x3142,
    0x3144, 0x3145, 0x3146, 0x3147, 0x3148, 0x314A, 0x314B, 0x314C, 0x314D,
    0x314E};

static bool utf8_decode_one(const char *s, uint32_t *cp, int *byte_len) {
  if (!s || !s[0]) {
    return false;
  }

  unsigned char c0 = (unsigned char)s[0];
  if (c0 < 0x80) {
    *cp = c0;
    *byte_len = 1;
    return true;
  }
  if ((c0 & 0xE0) == 0xC0 && s[1]) {
    *cp = ((uint32_t)(c0 & 0x1F) << 6) | (uint32_t)(s[1] & 0x3F);
    *byte_len = 2;
    return true;
  }
  if ((c0 & 0xF0) == 0xE0 && s[1] && s[2]) {
    *cp = ((uint32_t)(c0 & 0x0F) << 12) | ((uint32_t)(s[1] & 0x3F) << 6) |
          (uint32_t)(s[2] & 0x3F);
    *byte_len = 3;
    return true;
  }
  if ((c0 & 0xF8) == 0xF0 && s[1] && s[2] && s[3]) {
    *cp = ((uint32_t)(c0 & 0x07) << 18) | ((uint32_t)(s[1] & 0x3F) << 12) |
          ((uint32_t)(s[2] & 0x3F) << 6) | (uint32_t)(s[3] & 0x3F);
    *byte_len = 4;
    return true;
  }
  return false;
}

static int utf8_encode_one(uint32_t cp, char *out) {
  if (cp <= 0x7F) {
    out[0] = (char)cp;
    return 1;
  }
  if (cp <= 0x7FF) {
    out[0] = (char)(0xC0 | ((cp >> 6) & 0x1F));
    out[1] = (char)(0x80 | (cp & 0x3F));
    return 2;
  }
  if (cp <= 0xFFFF) {
    out[0] = (char)(0xE0 | ((cp >> 12) & 0x0F));
    out[1] = (char)(0x80 | ((cp >> 6) & 0x3F));
    out[2] = (char)(0x80 | (cp & 0x3F));
    return 3;
  }
  out[0] = (char)(0xF0 | ((cp >> 18) & 0x07));
  out[1] = (char)(0x80 | ((cp >> 12) & 0x3F));
  out[2] = (char)(0x80 | ((cp >> 6) & 0x3F));
  out[3] = (char)(0x80 | (cp & 0x3F));
  return 4;
}

static int utf8_to_codepoints(const char *text, uint32_t *cps, int max_count) {
  if (!text || !cps || max_count <= 0) {
    return 0;
  }

  int count = 0;
  const char *p = text;
  while (*p && count < max_count) {
    uint32_t cp = 0;
    int len = 0;
    if (!utf8_decode_one(p, &cp, &len) || len <= 0) {
      break;
    }
    cps[count++] = cp;
    p += len;
  }
  return count;
}

static void codepoints_to_utf8(const uint32_t *cps, int count, char *out,
                               size_t out_size) {
  if (!out || out_size == 0) {
    return;
  }
  out[0] = '\0';

  if (!cps || count <= 0) {
    return;
  }

  size_t pos = 0;
  for (int i = 0; i < count; i++) {
    char bytes[4];
    int n = utf8_encode_one(cps[i], bytes);
    if (pos + (size_t)n >= out_size) {
      break;
    }
    for (int j = 0; j < n; j++) {
      out[pos++] = bytes[j];
    }
  }
  out[pos] = '\0';
}

static bool is_hangul_syllable(uint32_t cp) {
  return cp >= HANGUL_BASE && cp <= HANGUL_END;
}

static int index_in_table(const uint32_t *table, int count, uint32_t cp) {
  for (int i = 0; i < count; i++) {
    if (table[i] == cp) {
      return i;
    }
  }
  return -1;
}

static int compat_to_l(uint32_t cp) { return index_in_table(CHOSEONG_TABLE, 19, cp); }
static int compat_to_v(uint32_t cp) {
  return index_in_table(JUNGSEONG_TABLE, 21, cp);
}
static int compat_to_t(uint32_t cp) {
  return index_in_table(JONGSEONG_TABLE, 28, cp);
}

static uint32_t compose_syllable(int l, int v, int t) {
  return (uint32_t)(HANGUL_BASE + ((l * 21 + v) * 28 + t));
}

static void decompose_syllable(uint32_t cp, int *l, int *v, int *t) {
  int s_index = (int)(cp - HANGUL_BASE);
  *l = s_index / (21 * 28);
  *v = (s_index % (21 * 28)) / 28;
  *t = s_index % 28;
}

static int combine_vowel(int v1, int v2) {
  if (v1 == 8 && v2 == 0) return 9;
  if (v1 == 8 && v2 == 1) return 10;
  if (v1 == 8 && v2 == 20) return 11;
  if (v1 == 13 && v2 == 4) return 14;
  if (v1 == 13 && v2 == 5) return 15;
  if (v1 == 13 && v2 == 20) return 16;
  if (v1 == 18 && v2 == 20) return 19;
  return -1;
}

static int combine_initial(uint32_t c1, uint32_t c2) {
  if (c1 == 0x3131 && c2 == 0x3131) return 0x3132;
  if (c1 == 0x3137 && c2 == 0x3137) return 0x3138;
  if (c1 == 0x3142 && c2 == 0x3142) return 0x3143;
  if (c1 == 0x3145 && c2 == 0x3145) return 0x3146;
  if (c1 == 0x3148 && c2 == 0x3148) return 0x3149;
  return 0;
}

static int combine_final(int t1, uint32_t c2) {
  if (t1 == 1 && c2 == 0x3145) return 3;
  if (t1 == 4 && c2 == 0x3148) return 5;
  if (t1 == 4 && c2 == 0x314E) return 6;
  if (t1 == 8 && c2 == 0x3131) return 9;
  if (t1 == 8 && c2 == 0x3141) return 10;
  if (t1 == 8 && c2 == 0x3142) return 11;
  if (t1 == 8 && c2 == 0x3145) return 12;
  if (t1 == 8 && c2 == 0x314C) return 13;
  if (t1 == 8 && c2 == 0x314D) return 14;
  if (t1 == 8 && c2 == 0x314E) return 15;
  if (t1 == 17 && c2 == 0x3145) return 18;
  if (t1 == 1 && c2 == 0x3131) return 2;
  if (t1 == 19 && c2 == 0x3145) return 20;
  return -1;
}

static bool split_final(int t, int *t_first, int *t_second) {
  switch (t) {
  case 3: *t_first = 1; *t_second = 19; return true;
  case 5: *t_first = 4; *t_second = 22; return true;
  case 6: *t_first = 4; *t_second = 27; return true;
  case 9: *t_first = 8; *t_second = 1; return true;
  case 10: *t_first = 8; *t_second = 16; return true;
  case 11: *t_first = 8; *t_second = 17; return true;
  case 12: *t_first = 8; *t_second = 19; return true;
  case 13: *t_first = 8; *t_second = 25; return true;
  case 14: *t_first = 8; *t_second = 26; return true;
  case 15: *t_first = 8; *t_second = 27; return true;
  case 18: *t_first = 17; *t_second = 19; return true;
  default: return false;
  }
}

static void apply_hangul_composition(lv_obj_t *textarea, uint32_t key_cp) {
  const char *text = lv_textarea_get_text(textarea);
  uint32_t cps[256];
  char new_text[1024];
  int count = utf8_to_codepoints(text, cps, 256);

  int key_v = compat_to_v(key_cp);
  int key_l = compat_to_l(key_cp);
  int key_t = compat_to_t(key_cp);

  if (count <= 0) {
    cps[count++] = (uint32_t)key_cp;
    codepoints_to_utf8(cps, count, new_text, sizeof(new_text));
    lv_textarea_set_text(textarea, new_text);
    lv_textarea_set_cursor_pos(textarea, LV_TEXTAREA_CURSOR_LAST);
    return;
  }

  uint32_t last = cps[count - 1];

  if (is_hangul_syllable(last)) {
    int l, v, t;
    decompose_syllable(last, &l, &v, &t);

    if (key_v >= 0) {
      if (t == 0) {
        int v2 = combine_vowel(v, key_v);
        if (v2 >= 0) {
          cps[count - 1] = compose_syllable(l, v2, 0);
        } else {
          cps[count++] = compose_syllable(11, key_v, 0);
        }
      } else {
        int t_first = 0, t_second = 0;
        if (split_final(t, &t_first, &t_second)) {
          cps[count - 1] = compose_syllable(l, v, t_first);
          int new_l = compat_to_l(JONGSEONG_TABLE[t_second]);
          cps[count++] = compose_syllable(new_l >= 0 ? new_l : 11, key_v, 0);
        } else {
          int new_l = compat_to_l(JONGSEONG_TABLE[t]);
          cps[count - 1] = compose_syllable(l, v, 0);
          cps[count++] = compose_syllable(new_l >= 0 ? new_l : 11, key_v, 0);
        }
      }
    } else if (key_l >= 0 && key_t > 0) {
      if (t == 0) {
        cps[count - 1] = compose_syllable(l, v, key_t);
      } else {
        int t2 = combine_final(t, key_cp);
        if (t2 > 0) {
          cps[count - 1] = compose_syllable(l, v, t2);
        } else {
          cps[count++] = key_cp;
        }
      }
    } else {
      cps[count++] = key_cp;
    }
  } else {
    int last_l = compat_to_l(last);
    int last_v = compat_to_v(last);

    if (last_l >= 0 && key_v >= 0) {
      cps[count - 1] = compose_syllable(last_l, key_v, 0);
    } else if (last_l >= 0 && key_l >= 0) {
      int doubled = combine_initial(last, key_cp);
      if (doubled != 0) {
        cps[count - 1] = (uint32_t)doubled;
      } else {
        cps[count++] = key_cp;
      }
    } else if (last_v >= 0 && key_v >= 0) {
      int v2 = combine_vowel(last_v, key_v);
      if (v2 >= 0) {
        cps[count - 1] = JUNGSEONG_TABLE[v2];
      } else {
        cps[count++] = compose_syllable(11, key_v, 0);
      }
    } else {
      cps[count++] = key_cp;
    }
  }

  codepoints_to_utf8(cps, count, new_text, sizeof(new_text));
  lv_textarea_set_text(textarea, new_text);
  lv_textarea_set_cursor_pos(textarea, LV_TEXTAREA_CURSOR_LAST);
}

static void name_editor_keyboard_value_changed_cb(lv_event_t *event) {
  if (!event) {
    return;
  }

  name_editor_t *editor = (name_editor_t *)lv_event_get_user_data(event);
  lv_obj_t *keyboard = (lv_obj_t *)lv_event_get_current_target(event);
  if (!editor || !keyboard) {
    return;
  }

  uint32_t btn_id = lv_keyboard_get_selected_button(keyboard);
  if (btn_id == LV_BUTTONMATRIX_BUTTON_NONE) {
    return;
  }

  const char *txt = lv_keyboard_get_button_text(keyboard, btn_id);
  if (!txt) {
    return;
  }

  if (strcmp(txt, "한/영") == 0) {
    lv_keyboard_mode_t current_mode = lv_keyboard_get_mode(keyboard);
    lv_keyboard_set_mode(keyboard, current_mode == LV_KEYBOARD_MODE_USER_1
                                       ? LV_KEYBOARD_MODE_TEXT_LOWER
                                       : LV_KEYBOARD_MODE_USER_1);
    return;
  }
  if (strcmp(txt, "ABC") == 0) {
    lv_keyboard_set_mode(keyboard, LV_KEYBOARD_MODE_TEXT_UPPER);
    return;
  }
  if (strcmp(txt, "abc") == 0) {
    lv_keyboard_set_mode(keyboard, LV_KEYBOARD_MODE_TEXT_LOWER);
    return;
  }
  if (strcmp(txt, "1#") == 0) {
    lv_keyboard_set_mode(keyboard, LV_KEYBOARD_MODE_SPECIAL);
    return;
  }
  if (strcmp(txt, "취소") == 0) {
    lv_obj_send_event(keyboard, LV_EVENT_CANCEL, NULL);
    return;
  }
  if (strcmp(txt, "완료") == 0) {
    lv_obj_send_event(keyboard, LV_EVENT_READY, NULL);
    return;
  }

  if (!editor->active_input) {
    return;
  }
  if (strcmp(txt, "지움") == 0) {
    lv_textarea_delete_char(editor->active_input);
    return;
  }
  if (strcmp(txt, "<") == 0) {
    lv_textarea_cursor_left(editor->active_input);
    return;
  }
  if (strcmp(txt, ">") == 0) {
    lv_textarea_cursor_right(editor->active_input);
    return;
  }
  if (strcmp(txt, "공백") == 0) {
    lv_textarea_add_char(editor->active_input, ' ');
    return;
  }

  if (lv_keyboard_get_mode(keyboard) == LV_KEYBOARD_MODE_USER_1) {
    uint32_t key_cp = 0;
    int key_len = 0;
    if (utf8_decode_one(txt, &key_cp, &key_len) && key_len > 0) {
      apply_hangul_composition(editor->active_input, key_cp);
      return;
    }
  }

  lv_textarea_add_text(editor->active_input, txt);
}

static void name_editor_keyboard_event_cb(lv_event_t *event) {
  if (!event) {
    return;
  }

  name_editor_t *editor = (name_editor_t *)lv_event_get_user_data(event);
  if (!editor || !editor->active_input) {
    return;
  }

  lv_event_code_t code = lv_event_get_code(event);
  if (code == LV_EVENT_READY) {
    if (editor->on_submit) {
      editor->on_submit(lv_textarea_get_text(editor->active_input),
                        editor->user_data);
    }
    name_editor_stop(editor);
  } else if (code == LV_EVENT_CANCEL) {
    if (editor->on_cancel) {
      editor->on_cancel(editor->user_data);
    }
    name_editor_stop(editor);
  }
}

void name_editor_create(name_editor_t *editor, lv_obj_t *parent,
                        const lv_font_t *font) {
  if (!editor || !parent) {
    return;
  }

  memset(editor, 0, sizeof(*editor));
  editor->font = font;

  editor->keyboard = lv_keyboard_create(parent);
  lv_obj_set_size(editor->keyboard, lv_pct(100), 280);
  lv_obj_align(editor->keyboard, LV_ALIGN_BOTTOM_MID, 0, 0);
  lv_obj_add_flag(editor->keyboard, LV_OBJ_FLAG_HIDDEN);

  memset(editor->kb_ctrl_lc, 0, sizeof(editor->kb_ctrl_lc));
  memset(editor->kb_ctrl_uc, 0, sizeof(editor->kb_ctrl_uc));
  memset(editor->kb_ctrl_spec, 0, sizeof(editor->kb_ctrl_spec));
  memset(editor->kb_ctrl_ko, 0, sizeof(editor->kb_ctrl_ko));
  build_keyboard_ctrl_map(NAME_EDITOR_KB_MAP_LC, editor->kb_ctrl_lc,
                          NAME_EDITOR_KB_CTRL_MAX);
  build_keyboard_ctrl_map(NAME_EDITOR_KB_MAP_UC, editor->kb_ctrl_uc,
                          NAME_EDITOR_KB_CTRL_MAX);
  build_keyboard_ctrl_map(NAME_EDITOR_KB_MAP_SPEC, editor->kb_ctrl_spec,
                          NAME_EDITOR_KB_CTRL_MAX);
  build_keyboard_ctrl_map(NAME_EDITOR_KB_MAP_KO, editor->kb_ctrl_ko,
                          NAME_EDITOR_KB_CTRL_MAX);

  lv_keyboard_set_map(editor->keyboard, LV_KEYBOARD_MODE_TEXT_LOWER,
                      NAME_EDITOR_KB_MAP_LC, editor->kb_ctrl_lc);
  lv_keyboard_set_map(editor->keyboard, LV_KEYBOARD_MODE_TEXT_UPPER,
                      NAME_EDITOR_KB_MAP_UC, editor->kb_ctrl_uc);
  lv_keyboard_set_map(editor->keyboard, LV_KEYBOARD_MODE_SPECIAL,
                      NAME_EDITOR_KB_MAP_SPEC, editor->kb_ctrl_spec);
  lv_keyboard_set_map(editor->keyboard, LV_KEYBOARD_MODE_USER_1,
                      NAME_EDITOR_KB_MAP_KO, editor->kb_ctrl_ko);
  lv_keyboard_set_mode(editor->keyboard, LV_KEYBOARD_MODE_TEXT_LOWER);

  lv_obj_remove_event_cb(editor->keyboard, lv_keyboard_def_event_cb);
  lv_obj_add_event_cb(editor->keyboard, name_editor_keyboard_value_changed_cb,
                      LV_EVENT_VALUE_CHANGED, editor);

  lv_obj_add_event_cb(editor->keyboard, name_editor_keyboard_event_cb,
                      LV_EVENT_READY, editor);
  lv_obj_add_event_cb(editor->keyboard, name_editor_keyboard_event_cb,
                      LV_EVENT_CANCEL, editor);
  if (editor->font) {
    lv_obj_set_style_text_font(editor->keyboard, editor->font, 0);
  }
}

lv_obj_t *name_editor_create_input(name_editor_t *editor, lv_obj_t *parent) {
  if (!editor || !parent) {
    return NULL;
  }

  lv_obj_t *input = lv_textarea_create(parent);
  lv_obj_set_width(input, lv_pct(100));
  lv_textarea_set_one_line(input, true);
  lv_textarea_set_max_length(input, 128);
  lv_textarea_set_placeholder_text(input, "기기 이름 입력");
  lv_obj_add_flag(input, LV_OBJ_FLAG_HIDDEN);
  if (editor->font) {
    lv_obj_set_style_text_font(input, editor->font, 0);
    lv_obj_t *input_label = lv_textarea_get_label(input);
    if (input_label) {
      lv_obj_set_style_text_font(input_label, editor->font, 0);
    }
  }
  return input;
}

void name_editor_start(name_editor_t *editor, lv_obj_t *input,
                       const char *initial_text,
                       name_editor_submit_cb_t on_submit,
                       name_editor_cancel_cb_t on_cancel, void *user_data) {
  if (!editor || !editor->keyboard || !input) {
    return;
  }

  if (editor->active_input && editor->active_input != input) {
    lv_obj_add_flag(editor->active_input, LV_OBJ_FLAG_HIDDEN);
  }

  editor->active_input = input;
  editor->on_submit = on_submit;
  editor->on_cancel = on_cancel;
  editor->user_data = user_data;

  lv_textarea_set_text(input, initial_text ? initial_text : "");
  lv_textarea_set_cursor_pos(input, LV_TEXTAREA_CURSOR_LAST);
  lv_obj_clear_flag(input, LV_OBJ_FLAG_HIDDEN);

  lv_keyboard_set_textarea(editor->keyboard, input);
  lv_keyboard_set_mode(editor->keyboard, LV_KEYBOARD_MODE_TEXT_LOWER);
  lv_obj_move_foreground(editor->keyboard);
  lv_obj_clear_flag(editor->keyboard, LV_OBJ_FLAG_HIDDEN);
  lv_obj_add_state(input, LV_STATE_FOCUSED);
  lv_group_focus_obj(input);
  lv_obj_scroll_to_view(input, LV_ANIM_ON);
}

void name_editor_stop(name_editor_t *editor) {
  if (!editor || !editor->keyboard) {
    return;
  }

  if (editor->active_input) {
    lv_obj_add_flag(editor->active_input, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_state(editor->active_input, LV_STATE_FOCUSED);
  }

  lv_keyboard_set_textarea(editor->keyboard, NULL);
  lv_obj_add_flag(editor->keyboard, LV_OBJ_FLAG_HIDDEN);

  editor->active_input = NULL;
  editor->on_submit = NULL;
  editor->on_cancel = NULL;
  editor->user_data = NULL;
}
