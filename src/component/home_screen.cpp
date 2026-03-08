#include "home_screen.h"

#include "src/util/dbus_jivi_api.h"
#include "src/util/log.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *LOG_TAG = "home_screen";

typedef struct {
  home_screen_t *home;
  char device_id[JIVI_DBUS_ITEM_TEXT_LEN];
  lv_obj_t *name_label;
  lv_obj_t *name_input;
} home_device_card_ctx_t;

static void on_refresh_button_clicked(lv_event_t *event) {
  home_screen_t *home = (home_screen_t *)lv_event_get_user_data(event);
  if (!home) {
    return;
  }
  home_screen_refresh(home);
}

static void unescape_json_string_inplace(char *s) {
  if (!s) {
    return;
  }

  char *src = s;
  char *dst = s;
  while (*src) {
    if (src[0] == '\\' && src[1] != '\0') {
      src++;
      switch (*src) {
      case 'n':
        *dst++ = '\n';
        break;
      case 'r':
        *dst++ = '\r';
        break;
      case 't':
        *dst++ = '\t';
        break;
      default:
        *dst++ = *src;
        break;
      }
      src++;
      continue;
    }
    *dst++ = *src++;
  }
  *dst = '\0';
}

static bool extract_json_payload(const char *reply, char *json, size_t json_size) {
  if (!reply || !json || json_size == 0) {
    return false;
  }

  const char *start = strchr(reply, '{');
  const char *end = strrchr(reply, '}');
  if (!start || !end || end < start) {
    return false;
  }

  size_t len = (size_t)(end - start + 1);
  if (len >= json_size) {
    len = json_size - 1;
  }
  memcpy(json, start, len);
  json[len] = '\0';
  unescape_json_string_inplace(json);
  return true;
}

static bool json_extract_string(const char *json, const char *key, char *out,
                                size_t out_size) {
  if (!json || !key || !out || out_size == 0) {
    return false;
  }

  char pattern[96];
  snprintf(pattern, sizeof(pattern), "\"%s\":\"", key);
  const char *p = strstr(json, pattern);
  if (!p) {
    return false;
  }
  p += strlen(pattern);

  size_t n = 0;
  while (p[n] && p[n] != '"') {
    if (p[n] == '\\' && p[n + 1] != '\0') {
      n++;
    }
    n++;
  }
  if (p[n] != '"') {
    return false;
  }
  if (n >= out_size) {
    n = out_size - 1;
  }
  memcpy(out, p, n);
  out[n] = '\0';
  unescape_json_string_inplace(out);
  return true;
}

static void extract_device_card_data(const char *reply, const char *fallback_name,
                                     char *name, size_t name_size,
                                     const char **protocol_icon) {
  char json[4096];
  char protocol[64];

  if (!name || name_size == 0 || !protocol_icon) {
    return;
  }
  snprintf(name, name_size, "%s", fallback_name ? fallback_name : "Unknown");
  *protocol_icon = LV_SYMBOL_WARNING;

  if (!reply || reply[0] == '\0') {
    return;
  }
  if (!extract_json_payload(reply, json, sizeof(json))) {
    return;
  }

  if (json_extract_string(json, "name", name, name_size)) {
    if (name[0] == '\0' && fallback_name) {
      snprintf(name, name_size, "%s", fallback_name);
    }
  }

  if (!json_extract_string(json, "protocolType", protocol, sizeof(protocol))) {
    return;
  }

  if (strcmp(protocol, "Zigbee") == 0) {
    *protocol_icon = LV_SYMBOL_WIFI;
    return;
  }
  if (strcmp(protocol, "Matter") == 0) {
    *protocol_icon = LV_SYMBOL_HOME;
    return;
  }
  if (strcmp(protocol, "Z-Wave") == 0) {
    *protocol_icon = LV_SYMBOL_SETTINGS;
    return;
  }

  *protocol_icon = LV_SYMBOL_DIRECTORY;
}

static void set_card_edit_mode(home_device_card_ctx_t *ctx, bool editing) {
  if (!ctx || !ctx->name_label || !ctx->name_input) {
    return;
  }

  if (editing) {
    lv_obj_add_flag(ctx->name_label, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(ctx->name_input, LV_OBJ_FLAG_HIDDEN);
  } else {
    lv_obj_clear_flag(ctx->name_label, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(ctx->name_input, LV_OBJ_FLAG_HIDDEN);
  }
}

static void on_card_delete_event(lv_event_t *event) {
  home_device_card_ctx_t *ctx =
      (home_device_card_ctx_t *)lv_event_get_user_data(event);
  if (!ctx) {
    return;
  }

  if (ctx->home && ctx->home->editing_card_ctx == ctx) {
    ctx->home->editing_card_ctx = NULL;
  }
  free(ctx);
}

static void on_name_edit_submit(const char *new_name, void *user_data) {
  home_device_card_ctx_t *ctx = (home_device_card_ctx_t *)user_data;
  if (!ctx || !ctx->home) {
    return;
  }

  if (new_name && new_name[0] != '\0') {
    char reply[JIVI_DBUS_REPLY_MAX];
    if (jivi_dbus_device_set_name(ctx->device_id, new_name, reply, sizeof(reply)) ==
        0) {
      lv_label_set_text(ctx->name_label, new_name);
      LOG_INFO(LOG_TAG, "Renamed device: %s -> %s", ctx->device_id, new_name);
    } else {
      LOG_ERROR(LOG_TAG, "Failed to rename device: %s", ctx->device_id);
    }
  }

  set_card_edit_mode(ctx, false);
  ctx->home->editing_card_ctx = NULL;
}

static void on_name_edit_cancel(void *user_data) {
  home_device_card_ctx_t *ctx = (home_device_card_ctx_t *)user_data;
  if (!ctx || !ctx->home) {
    return;
  }

  set_card_edit_mode(ctx, false);
  ctx->home->editing_card_ctx = NULL;
}

static void on_edit_button_clicked(lv_event_t *event) {
  home_device_card_ctx_t *ctx =
      (home_device_card_ctx_t *)lv_event_get_user_data(event);
  if (!ctx || !ctx->home) {
    return;
  }

  home_screen_t *home = ctx->home;
  if (home->editing_card_ctx && home->editing_card_ctx != ctx) {
    home_device_card_ctx_t *prev =
        (home_device_card_ctx_t *)home->editing_card_ctx;
    set_card_edit_mode(prev, false);
  }

  home->editing_card_ctx = ctx;
  set_card_edit_mode(ctx, true);
  name_editor_start(&home->name_editor, ctx->name_input,
                    lv_label_get_text(ctx->name_label), on_name_edit_submit,
                    on_name_edit_cancel, ctx);
}

static lv_obj_t *create_device_card(home_screen_t *home, const char *device_id,
                                    const char *device_name,
                                    const char *protocol_icon, bool is_error) {
  home_device_card_ctx_t *ctx = (home_device_card_ctx_t *)calloc(1, sizeof(*ctx));
  if (!ctx) {
    return NULL;
  }
  ctx->home = home;
  snprintf(ctx->device_id, sizeof(ctx->device_id), "%s",
           device_id ? device_id : "");

  lv_obj_t *card = lv_obj_create(home->list);
  lv_obj_remove_style_all(card);
  lv_obj_set_width(card, lv_pct(100));
  lv_obj_set_height(card, LV_SIZE_CONTENT);
  lv_obj_set_style_bg_color(card, lv_color_hex(0x1F2937), 0);
  lv_obj_set_style_bg_opa(card, LV_OPA_COVER, 0);
  lv_obj_set_style_radius(card, 12, 0);
  lv_obj_set_style_border_width(card, 1, 0);
  lv_obj_set_style_border_color(card, lv_color_hex(0x374151), 0);
  lv_obj_set_style_pad_left(card, 14, 0);
  lv_obj_set_style_pad_right(card, 14, 0);
  lv_obj_set_style_pad_top(card, 12, 0);
  lv_obj_set_style_pad_bottom(card, 12, 0);

  lv_obj_set_layout(card, LV_LAYOUT_FLEX);
  lv_obj_set_flex_flow(card, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(card, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER,
                        LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_column(card, 10, 0);
  lv_obj_add_event_cb(card, on_card_delete_event, LV_EVENT_DELETE, ctx);

  lv_obj_t *icon_label = lv_label_create(card);
  lv_label_set_text(icon_label, protocol_icon);
  lv_obj_set_style_text_font(icon_label, LV_FONT_DEFAULT, 0);
  lv_obj_set_style_text_color(icon_label,
                              is_error ? lv_palette_main(LV_PALETTE_RED)
                                       : lv_color_hex(0x93C5FD),
                              0);

  lv_obj_t *name_label = lv_label_create(card);
  lv_label_set_text(name_label, device_name);
  lv_obj_set_width(name_label, lv_pct(100));
  lv_obj_set_flex_grow(name_label, 1);
  lv_label_set_long_mode(name_label, LV_LABEL_LONG_WRAP);
  if (home->font) {
    lv_obj_set_style_text_font(name_label, home->font, 0);
  }
  lv_obj_set_style_text_color(name_label, lv_color_white(), 0);
  ctx->name_label = name_label;

  lv_obj_t *name_input = name_editor_create_input(&home->name_editor, card);
  lv_obj_set_flex_grow(name_input, 1);
  ctx->name_input = name_input;

  lv_obj_t *edit_button = lv_button_create(card);
  lv_obj_set_size(edit_button, 96, 34);
  lv_obj_set_style_radius(edit_button, 8, 0);
  lv_obj_set_style_border_width(edit_button, 0, 0);
  lv_obj_set_style_bg_color(edit_button, lv_color_hex(0x2563EB), 0);
  lv_obj_set_style_bg_color(edit_button, lv_color_hex(0x1D4ED8), LV_STATE_PRESSED);
  lv_obj_add_event_cb(edit_button, on_edit_button_clicked, LV_EVENT_CLICKED, ctx);

  lv_obj_t *edit_label = lv_label_create(edit_button);
  lv_label_set_text(edit_label, "이름 수정");
  if (home->font) {
    lv_obj_set_style_text_font(edit_label, home->font, 0);
  }
  lv_obj_center(edit_label);

  set_card_edit_mode(ctx, false);

  return card;
}

void home_screen_create(home_screen_t *home, lv_obj_t *parent,
                        const lv_font_t *font) {
  if (!home || !parent) {
    LOG_ERROR(LOG_TAG, "home_screen_create called with invalid arguments");
    return;
  }

  memset(home, 0, sizeof(*home));
  home->font = font;

  home->container = lv_obj_create(parent);
  lv_obj_set_size(home->container, lv_pct(100), lv_pct(100));
  lv_obj_set_style_border_width(home->container, 0, 0);
  lv_obj_set_style_bg_opa(home->container, LV_OPA_TRANSP, 0);
  lv_obj_set_style_pad_left(home->container, 20, 0);
  lv_obj_set_style_pad_right(home->container, 20, 0);
  lv_obj_set_style_pad_top(home->container, 16, 0);
  lv_obj_set_style_pad_bottom(home->container, 16, 0);
  lv_obj_set_layout(home->container, LV_LAYOUT_FLEX);
  lv_obj_set_flex_flow(home->container, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(home->container, LV_FLEX_ALIGN_START,
                        LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
  lv_obj_set_style_pad_row(home->container, 12, 0);

  light_widget_create(&home->living_room_light_widget, home->container, home->font,
                      "거실 조명", 68, true);
  light_toggle_widget_create(&home->living_room_toggle_widget, home->container,
                             home->font, "거실 조명", true);
  light_detail_widget_create(&home->living_room_detail_widget, home->container,
                             home->font, "거실 조명", 18, true, "4:00 AM");

  home->summary_label = lv_label_create(home->container);
  lv_label_set_text(home->summary_label, "연결된 기기 목록");
  if (home->font) {
    lv_obj_set_style_text_font(home->summary_label, home->font, 0);
  }

  lv_obj_t *refresh_button = lv_button_create(home->container);
  lv_obj_set_size(refresh_button, 44, 36);
  lv_obj_set_style_radius(refresh_button, 8, 0);
  lv_obj_set_style_border_width(refresh_button, 0, 0);
  lv_obj_set_style_bg_color(refresh_button, lv_color_hex(0x2563EB), 0);
  lv_obj_set_style_bg_color(refresh_button, lv_color_hex(0x1D4ED8),
                            LV_STATE_PRESSED);
  lv_obj_add_event_cb(refresh_button, on_refresh_button_clicked,
                      LV_EVENT_CLICKED, home);

  lv_obj_t *refresh_label = lv_label_create(refresh_button);
  lv_label_set_text(refresh_label, LV_SYMBOL_REFRESH);
  lv_obj_set_style_text_font(refresh_label, LV_FONT_DEFAULT, 0);
  lv_obj_center(refresh_label);

  home->list = lv_obj_create(home->container);
  lv_obj_set_size(home->list, lv_pct(100), lv_pct(100));
  lv_obj_set_style_border_width(home->list, 0, 0);
  lv_obj_set_style_bg_opa(home->list, LV_OPA_TRANSP, 0);
  lv_obj_set_style_pad_all(home->list, 0, 0);
  lv_obj_set_style_pad_row(home->list, 10, 0);
  lv_obj_set_layout(home->list, LV_LAYOUT_FLEX);
  lv_obj_set_flex_flow(home->list, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(home->list, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START,
                        LV_FLEX_ALIGN_START);
  lv_obj_set_scroll_dir(home->list, LV_DIR_VER);
  lv_obj_set_scrollbar_mode(home->list, LV_SCROLLBAR_MODE_AUTO);

  lv_obj_t *initial_label = lv_label_create(home->list);
  lv_label_set_text(initial_label, "상단의 재조회 버튼으로 기기 목록을 불러오세요.");
  if (home->font) {
    lv_obj_set_style_text_font(initial_label, home->font, 0);
  }
  lv_obj_set_style_text_color(initial_label, lv_color_hex(0x9CA3AF), 0);

  name_editor_create(&home->name_editor, parent, font);

  LOG_DEBUG(LOG_TAG, "Home screen created");
}

void home_screen_show(home_screen_t *home, bool visible) {
  if (!home || !home->container) {
    return;
  }

  if (visible) {
    lv_obj_clear_flag(home->container, LV_OBJ_FLAG_HIDDEN);
  } else {
    lv_obj_add_flag(home->container, LV_OBJ_FLAG_HIDDEN);
  }
}

void home_screen_refresh(home_screen_t *home) {
  if (!home || !home->summary_label || !home->list) {
    LOG_ERROR(LOG_TAG, "home_screen_refresh called before initialization");
    return;
  }

  char devices[JIVI_DBUS_LIST_MAX_COUNT][JIVI_DBUS_ITEM_TEXT_LEN];
  int device_count =
      jivi_dbus_get_device_id_path_list(devices, JIVI_DBUS_LIST_MAX_COUNT);

  name_editor_stop(&home->name_editor);
  home->editing_card_ctx = NULL;
  lv_obj_clean(home->list);
  if (home->font) {
    lv_obj_set_style_text_font(home->list, home->font, 0);
  }

  if (device_count < 0) {
    LOG_ERROR(LOG_TAG, "Failed to fetch device list from D-Bus");
    lv_label_set_text(home->summary_label, "기기 목록을 불러오지 못했습니다.");
    if (home->font) {
      lv_obj_set_style_text_font(home->summary_label, home->font, 0);
    }
    lv_obj_t *label = lv_label_create(home->list);
    lv_label_set_text(label, "dbus-send 실행에 실패했습니다.");
    if (home->font) {
      lv_obj_set_style_text_font(label, home->font, 0);
    }
    lv_obj_set_style_text_color(label, lv_palette_main(LV_PALETTE_RED), 0);
    return;
  }

  lv_label_set_text_fmt(home->summary_label, "연결된 기기 %d대", device_count);
  LOG_INFO(LOG_TAG, "Device list refreshed: %d devices", device_count);
  if (home->font) {
    lv_obj_set_style_text_font(home->summary_label, home->font, 0);
  }

  if (device_count == 0) {
    lv_obj_t *label = lv_label_create(home->list);
    lv_label_set_text(label, "연결된 기기가 없습니다.");
    if (home->font) {
      lv_obj_set_style_text_font(label, home->font, 0);
    }
    return;
  }

  for (int i = 0; i < device_count; i++) {
    char info_reply[JIVI_DBUS_REPLY_MAX];
    char device_name[JIVI_DBUS_ITEM_TEXT_LEN];
    const char *protocol_icon = LV_SYMBOL_WARNING;
    bool info_error = false;

    if (jivi_dbus_device_get_info(devices[i], info_reply, sizeof(info_reply)) == 0) {
      extract_device_card_data(info_reply, devices[i], device_name,
                               sizeof(device_name), &protocol_icon);
    } else {
      snprintf(device_name, sizeof(device_name), "%s", devices[i]);
      info_error = true;
    }

    create_device_card(home, devices[i], device_name, protocol_icon, info_error);
  }
}
