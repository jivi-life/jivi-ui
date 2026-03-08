#include "home_screen.h"

#include "ui_style.h"
#include "src/util/dbus_jivi_api.h"
#include "src/util/log.h"
#include <cctype>
#include <cstdlib>
#include <cstdio>
#include <cstring>

static const char *LOG_TAG = "home_screen";

namespace {

constexpr uint32_t kGridCols = 3;
constexpr uint32_t kGridRows = 5;

void unescape_json_string_inplace(char *s) {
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

bool extract_json_payload(const char *reply, char *json, size_t json_size) {
  if (!reply || !json || json_size == 0) {
    return false;
  }

  const char *start = strchr(reply, '{');
  const char *end = strrchr(reply, '}');
  if (!start || !end || end < start) {
    return false;
  }

  size_t len = static_cast<size_t>(end - start + 1);
  if (len >= json_size) {
    len = json_size - 1;
  }
  memcpy(json, start, len);
  json[len] = '\0';
  unescape_json_string_inplace(json);
  return true;
}

bool json_extract_string(const char *json, const char *key, char *out,
                         size_t out_size) {
  if (!json || !key || !out || out_size == 0) {
    return false;
  }

  char pattern[96];
  std::snprintf(pattern, sizeof(pattern), "\"%s\":\"", key);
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

bool json_extract_object(const char *json, const char *key, char *out,
                         size_t out_size) {
  if (!json || !key || !out || out_size == 0) {
    return false;
  }

  char pattern[96];
  std::snprintf(pattern, sizeof(pattern), "\"%s\":{", key);
  const char *p = strstr(json, pattern);
  if (!p) {
    return false;
  }

  const char *obj_start = strchr(p, '{');
  if (!obj_start) {
    return false;
  }

  int depth = 0;
  const char *cur = obj_start;
  while (*cur) {
    if (*cur == '{') {
      depth++;
    } else if (*cur == '}') {
      depth--;
      if (depth == 0) {
        size_t len = static_cast<size_t>(cur - obj_start + 1);
        if (len >= out_size) {
          len = out_size - 1;
        }
        memcpy(out, obj_start, len);
        out[len] = '\0';
        return true;
      }
    }
    cur++;
  }

  return false;
}

bool json_extract_value_token(const char *json_obj, const char *key, char *out,
                              size_t out_size) {
  if (!json_obj || !key || !out || out_size == 0) {
    return false;
  }

  char pattern[96];
  std::snprintf(pattern, sizeof(pattern), "\"%s\":", key);
  const char *p = strstr(json_obj, pattern);
  if (!p) {
    return false;
  }
  p += strlen(pattern);

  while (*p && std::isspace(static_cast<unsigned char>(*p)) != 0) {
    p++;
  }
  if (!*p) {
    return false;
  }

  size_t n = 0;
  if (*p == '"') {
    out[n++] = *p++;
    while (*p && n + 1 < out_size) {
      out[n++] = *p;
      if (*p == '"' && *(p - 1) != '\\') {
        p++;
        break;
      }
      p++;
    }
  } else {
    while (*p && *p != ',' && *p != '}' && n + 1 < out_size) {
      out[n++] = *p++;
    }
  }
  out[n] = '\0';
  return n > 0;
}

void trim_token(char *s) {
  if (!s) {
    return;
  }

  size_t len = strlen(s);
  size_t start = 0;
  while (start < len && std::isspace(static_cast<unsigned char>(s[start])) != 0) {
    start++;
  }
  size_t end = len;
  while (end > start &&
         std::isspace(static_cast<unsigned char>(s[end - 1])) != 0) {
    end--;
  }

  if (start > 0) {
    memmove(s, s + start, end - start);
  }
  s[end - start] = '\0';
}

bool parse_bool_from_token(const char *token, bool *out_enabled) {
  if (!token || !out_enabled) {
    return false;
  }

  char value[64];
  std::snprintf(value, sizeof(value), "%s", token);
  trim_token(value);
  unescape_json_string_inplace(value);

  const size_t len = strlen(value);
  char normalized[64] = {0};
  size_t j = 0;
  size_t begin = (len >= 2 && value[0] == '"' && value[len - 1] == '"') ? 1 : 0;
  size_t end = (begin == 1) ? len - 1 : len;
  for (size_t i = begin; i < end && j + 1 < sizeof(normalized); i++) {
    normalized[j++] =
        static_cast<char>(std::tolower(static_cast<unsigned char>(value[i])));
  }
  normalized[j] = '\0';

  if (strcmp(normalized, "true") == 0 || strcmp(normalized, "on") == 0 ||
      strcmp(normalized, "1") == 0) {
    *out_enabled = true;
    return true;
  }
  if (strcmp(normalized, "false") == 0 || strcmp(normalized, "off") == 0 ||
      strcmp(normalized, "0") == 0) {
    *out_enabled = false;
    return true;
  }

  return false;
}

bool parse_int_from_token(const char *token, int *out_value) {
  if (!token || !out_value) {
    return false;
  }

  char value[64];
  std::snprintf(value, sizeof(value), "%s", token);
  trim_token(value);
  unescape_json_string_inplace(value);

  size_t len = strlen(value);
  if (len >= 2 && value[0] == '"' && value[len - 1] == '"') {
    value[len - 1] = '\0';
    memmove(value, value + 1, len - 1);
  }

  char *end_ptr = nullptr;
  double parsed = std::strtod(value, &end_ptr);
  if (end_ptr == value || *end_ptr != '\0') {
    return false;
  }

  int result = static_cast<int>(parsed + (parsed >= 0 ? 0.5 : -0.5));
  if (result > 100) {
    // Zigbee 계열 밝기(0~254/255) 보정.
    result = static_cast<int>((parsed * 100.0) / 255.0 + 0.5);
  }
  if (result < 0) {
    result = 0;
  }
  if (result > 100) {
    result = 100;
  }
  *out_value = result;
  return true;
}

bool parse_raw_int_from_token(const char *token, int *out_value) {
  if (!token || !out_value) {
    return false;
  }

  char value[64];
  std::snprintf(value, sizeof(value), "%s", token);
  trim_token(value);
  unescape_json_string_inplace(value);

  size_t len = strlen(value);
  if (len >= 2 && value[0] == '"' && value[len - 1] == '"') {
    value[len - 1] = '\0';
    memmove(value, value + 1, len - 1);
  }

  char *end_ptr = nullptr;
  long parsed = std::strtol(value, &end_ptr, 10);
  if (end_ptr == value || *end_ptr != '\0') {
    return false;
  }
  if (parsed < 0) {
    parsed = 0;
  }
  *out_value = static_cast<int>(parsed);
  return true;
}

void extract_device_name(const char *reply, const char *fallback_name, char *name,
                         size_t name_size) {
  if (!name || name_size == 0) {
    return;
  }

  std::snprintf(name, name_size, "%s", fallback_name ? fallback_name : "조명");
  if (!reply || reply[0] == '\0') {
    return;
  }

  char json[4096];
  if (!extract_json_payload(reply, json, sizeof(json))) {
    return;
  }

  if (json_extract_string(json, "name", name, name_size) && name[0] == '\0') {
    std::snprintf(name, name_size, "%s", fallback_name ? fallback_name : "조명");
  }
}

bool key_prefers_boolean_value(const char *key) {
  return key && strcmp(key, "on") == 0;
}

bool send_endpoint_state_string(const home_widget_binding_t *binding, const char *key,
                                const char *value) {
  if (!binding || !binding->valid || !key || key[0] == '\0' || !value) {
    return false;
  }

  char state_json[256];
  std::snprintf(state_json, sizeof(state_json), "{\"%s\":\"%s\"}", key, value);

  char reply[JIVI_DBUS_REPLY_MAX];
  int rc = jivi_dbus_endpoint_set_state(binding->endpoint_path, state_json, reply,
                                        sizeof(reply));
  if (rc != 0) {
    LOG_ERROR(LOG_TAG, "Endpoint set state failed: endpoint=%s payload=%s",
              binding->endpoint_path, state_json);
    return false;
  }
  return true;
}

bool send_endpoint_state_bool(const home_widget_binding_t *binding, const char *key,
                              bool value) {
  if (!binding || !binding->valid || !key || key[0] == '\0') {
    return false;
  }

  char state_json[256];
  std::snprintf(state_json, sizeof(state_json), "{\"%s\":%s}", key,
                value ? "true" : "false");

  char reply[JIVI_DBUS_REPLY_MAX];
  int rc = jivi_dbus_endpoint_set_state(binding->endpoint_path, state_json, reply,
                                        sizeof(reply));
  if (rc != 0) {
    LOG_ERROR(LOG_TAG, "Endpoint set state failed: endpoint=%s payload=%s",
              binding->endpoint_path, state_json);
    return false;
  }
  return true;
}

bool send_endpoint_state_int(const home_widget_binding_t *binding, const char *key,
                             int value_percent) {
  if (!binding || !binding->valid || !key || key[0] == '\0') {
    return false;
  }

  int max_value = binding->brightness_max_value > 100 ? binding->brightness_max_value
                                                       : 100;
  int raw_value = value_percent;
  if (max_value > 100) {
    raw_value = (value_percent * max_value + 50) / 100;
  }

  char state_json[256];
  std::snprintf(state_json, sizeof(state_json), "{\"%s\":%d}", key, raw_value);

  char reply[JIVI_DBUS_REPLY_MAX];
  int rc = jivi_dbus_endpoint_set_state(binding->endpoint_path, state_json, reply,
                                        sizeof(reply));
  if (rc != 0) {
    LOG_ERROR(LOG_TAG, "Endpoint set state failed: endpoint=%s payload=%s",
              binding->endpoint_path, state_json);
    return false;
  }
  return true;
}

void resolve_widget_state_from_endpoints(const char *device_id,
                                         home_widget_binding_t *out_binding,
                                         int *out_brightness_percent,
                                         bool *out_enabled) {
  if (!device_id || !out_binding || !out_brightness_percent || !out_enabled) {
    return;
  }

  std::memset(out_binding, 0, sizeof(*out_binding));
  std::snprintf(out_binding->device_id, sizeof(out_binding->device_id), "%s",
                device_id);
  out_binding->brightness_max_value = 100;
  *out_brightness_percent = 68;
  *out_enabled = true;

  char endpoint_ids[JIVI_DBUS_LIST_MAX_COUNT][JIVI_DBUS_ITEM_TEXT_LEN];
  int endpoint_count = jivi_dbus_device_get_endpoint_id_path_list(
      device_id, endpoint_ids, JIVI_DBUS_LIST_MAX_COUNT);
  if (endpoint_count <= 0) {
    return;
  }

  static const char *kPowerKeys[] = {"state", "power", "on", "switch",
                                     "state_left", "state_right"};
  static const char *kBrightnessKeys[] = {"brightness", "level", "dimmer",
                                          "brightness_left", "brightness_right"};

  home_widget_binding_t best_binding = {};
  int best_brightness = *out_brightness_percent;
  bool best_enabled = *out_enabled;
  int best_score = -1;

  for (int i = 0; i < endpoint_count; i++) {
    home_widget_binding_t candidate = {};
    std::snprintf(candidate.endpoint_path, sizeof(candidate.endpoint_path),
                  "/com/jivi/DeviceManager/Device/%s/%s", device_id,
                  endpoint_ids[i]);
    candidate.valid = true;
    candidate.brightness_max_value = 100;

    char state_reply[JIVI_DBUS_REPLY_MAX];
    if (jivi_dbus_endpoint_get_state(candidate.endpoint_path, state_reply,
                                     sizeof(state_reply)) != 0) {
      continue;
    }

    char json[4096];
    if (!extract_json_payload(state_reply, json, sizeof(json))) {
      continue;
    }

    char state_obj[2048];
    if (!json_extract_object(json, "state", state_obj, sizeof(state_obj))) {
      continue;
    }

    bool found_power = false;
    bool found_brightness = false;
    bool candidate_enabled = *out_enabled;
    int candidate_brightness = *out_brightness_percent;

    for (const char *key : kPowerKeys) {
      char token[128];
      if (json_extract_value_token(state_obj, key, token, sizeof(token))) {
        bool enabled = true;
        if (parse_bool_from_token(token, &enabled)) {
          std::snprintf(candidate.power_key, sizeof(candidate.power_key), "%s", key);
          candidate_enabled = enabled;
          found_power = true;
          break;
        }
      }
    }

    for (const char *key : kBrightnessKeys) {
      char token[128];
      if (json_extract_value_token(state_obj, key, token, sizeof(token))) {
        int brightness = 68;
        if (parse_int_from_token(token, &brightness)) {
          std::snprintf(candidate.brightness_key, sizeof(candidate.brightness_key),
                        "%s", key);
          candidate_brightness = brightness;
          found_brightness = true;

          int raw_value = 0;
          if (parse_raw_int_from_token(token, &raw_value) && raw_value > 100) {
            candidate.brightness_max_value = raw_value > 255 ? raw_value : 255;
          }
          break;
        }
      }
    }

    int score = static_cast<int>(found_power) + static_cast<int>(found_brightness);
    if (score > best_score) {
      best_score = score;
      best_binding = candidate;
      best_enabled = candidate_enabled;
      best_brightness = candidate_brightness;
    }

    if (score == 2) {
      break;
    }
  }

  if (best_score >= 0 && best_binding.valid) {
    *out_binding = best_binding;
    std::snprintf(out_binding->device_id, sizeof(out_binding->device_id), "%s",
                  device_id);
    out_binding->resolved = true;
    *out_enabled = best_enabled;
    *out_brightness_percent = best_brightness;
    return;
  }

  if (endpoint_count > 0) {
    std::snprintf(out_binding->endpoint_path, sizeof(out_binding->endpoint_path),
                  "/com/jivi/DeviceManager/Device/%s/%s", device_id,
                  endpoint_ids[0]);
    out_binding->valid = true;
    out_binding->resolved = true;
  }
}

bool can_place_widget(const bool occupied[kGridRows][kGridCols], int row, int col,
                      int row_span) {
  if (row < 0 || col < 0 || row_span <= 0) {
    return false;
  }
  if (col >= (int)kGridCols || row + row_span > (int)kGridRows) {
    return false;
  }

  for (int r = row; r < row + row_span; r++) {
    if (occupied[r][col]) {
      return false;
    }
  }
  return true;
}

void occupy_widget_slots(bool occupied[kGridRows][kGridCols], int row, int col,
                         int row_span) {
  for (int r = row; r < row + row_span; r++) {
    occupied[r][col] = true;
  }
}

bool has_any_free_cell(const bool occupied[kGridRows][kGridCols]) {
  for (uint32_t r = 0; r < kGridRows; r++) {
    for (uint32_t c = 0; c < kGridCols; c++) {
      if (!occupied[r][c]) {
        return true;
      }
    }
  }
  return false;
}

void on_widget_switch_changed(lv_event_t *event) {
  if (!event || lv_event_get_code(event) != LV_EVENT_VALUE_CHANGED) {
    return;
  }

  auto *ctx = static_cast<home_widget_event_ctx_t *>(lv_event_get_user_data(event));
  if (!ctx || !ctx->home || ctx->index >= ctx->home->device_widget_count) {
    return;
  }

  home_widget_binding_t *binding = &ctx->home->bindings[ctx->index];
  light_widget_t *widget = &ctx->home->device_widgets[ctx->index];
  if (!widget->switch_obj) {
    return;
  }

  if (!binding->valid && !binding->resolved && binding->device_id[0] != '\0') {
    int brightness = widget->slider ? lv_slider_get_value(widget->slider) : 68;
    bool enabled_state = lv_obj_has_state(widget->switch_obj, LV_STATE_CHECKED);
    resolve_widget_state_from_endpoints(binding->device_id, binding, &brightness,
                                        &enabled_state);
  }

  if (!binding->valid) {
    return;
  }

  const bool enabled = lv_obj_has_state(widget->switch_obj, LV_STATE_CHECKED);
  if (binding->power_key[0] == '\0') {
    return;
  }

  if (key_prefers_boolean_value(binding->power_key)) {
    send_endpoint_state_bool(binding, binding->power_key, enabled);
  } else {
    send_endpoint_state_string(binding, binding->power_key, enabled ? "on" : "off");
  }
}

void on_widget_slider_released(lv_event_t *event) {
  if (!event || lv_event_get_code(event) != LV_EVENT_RELEASED) {
    return;
  }

  auto *ctx = static_cast<home_widget_event_ctx_t *>(lv_event_get_user_data(event));
  if (!ctx || !ctx->home || ctx->index >= ctx->home->device_widget_count) {
    return;
  }

  home_widget_binding_t *binding = &ctx->home->bindings[ctx->index];
  light_widget_t *widget = &ctx->home->device_widgets[ctx->index];
  if (!binding->resolved && binding->device_id[0] != '\0') {
    int brightness = lv_slider_get_value(widget->slider);
    bool enabled_state = widget->switch_obj &&
                         lv_obj_has_state(widget->switch_obj, LV_STATE_CHECKED);
    resolve_widget_state_from_endpoints(binding->device_id, binding, &brightness,
                                        &enabled_state);
  }

  if (!binding->valid || !widget->slider || binding->brightness_key[0] == '\0') {
    return;
  }

  int brightness = lv_slider_get_value(widget->slider);
  send_endpoint_state_int(binding, binding->brightness_key, brightness);
}

} // namespace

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
  lv_obj_set_style_pad_left(home->container, ui_style::kHomeContainerPadLeft, 0);
  lv_obj_set_style_pad_right(home->container, ui_style::kHomeContainerPadRight, 0);
  lv_obj_set_style_pad_top(home->container, ui_style::kHomeContainerPadTop, 0);
  lv_obj_set_style_pad_bottom(home->container, ui_style::kHomeContainerPadBottom, 0);
  lv_obj_set_layout(home->container, LV_LAYOUT_FLEX);
  lv_obj_set_flex_flow(home->container, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(home->container, LV_FLEX_ALIGN_START,
                        LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);

  home->widget_box = lv_obj_create(home->container);
  lv_obj_set_size(home->widget_box, lv_pct(100), lv_pct(100));
  lv_obj_set_flex_grow(home->widget_box, 1);
  lv_obj_set_style_border_width(home->widget_box, 0, 0);
  lv_obj_set_style_bg_color(home->widget_box, lv_color_hex(ui_style::kGridBoxBgHex), 0);
  lv_obj_set_style_bg_opa(home->widget_box, ui_style::kGridBoxBgOpa, 0);
  lv_obj_set_style_radius(home->widget_box, ui_style::kGridBoxRadius, 0);
  lv_obj_set_style_pad_left(home->widget_box, ui_style::kGridBoxPad, 0);
  lv_obj_set_style_pad_right(home->widget_box, ui_style::kGridBoxPad, 0);
  lv_obj_set_style_pad_top(home->widget_box, ui_style::kGridBoxPad, 0);
  lv_obj_set_style_pad_bottom(home->widget_box, ui_style::kGridBoxPad, 0);
  lv_obj_set_layout(home->widget_box, LV_LAYOUT_FLEX);
  lv_obj_set_flex_flow(home->widget_box, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(home->widget_box, LV_FLEX_ALIGN_START,
                        LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);

  home->widget_list = lv_obj_create(home->widget_box);
  lv_obj_set_size(home->widget_list, lv_pct(100), lv_pct(100));
  lv_obj_set_flex_grow(home->widget_list, 1);
  lv_obj_set_style_border_width(home->widget_list, 0, 0);
  lv_obj_set_style_bg_opa(home->widget_list, LV_OPA_TRANSP, 0);
  lv_obj_set_style_pad_left(home->widget_list, 0, 0);
  lv_obj_set_style_pad_right(home->widget_list, 0, 0);
  lv_obj_set_style_pad_top(home->widget_list, 0, 0);
  lv_obj_set_style_pad_bottom(home->widget_list, 0, 0);
  lv_obj_set_style_pad_row(home->widget_list, ui_style::kGridGap, 0);
  lv_obj_set_style_pad_column(home->widget_list, ui_style::kGridGap, 0);
  lv_obj_set_scrollbar_mode(home->widget_list, LV_SCROLLBAR_MODE_OFF);
  lv_obj_set_layout(home->widget_list, LV_LAYOUT_GRID);

  static int32_t col_dsc[] = {LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_FR(1),
                              LV_GRID_TEMPLATE_LAST};
  static int32_t row_dsc[] = {LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_FR(1),
                              LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST};
  lv_obj_set_grid_dsc_array(home->widget_list, col_dsc, row_dsc);

  home_screen_refresh(home);
  LOG_DEBUG(LOG_TAG, "Home screen created (light widgets from device list)");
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
  if (!home || !home->widget_list) {
    return;
  }

  char devices[JIVI_DBUS_LIST_MAX_COUNT][JIVI_DBUS_ITEM_TEXT_LEN];
  int device_count =
      jivi_dbus_get_device_id_path_list(devices, JIVI_DBUS_LIST_MAX_COUNT);
  bool occupied[kGridRows][kGridCols] = {{false}};
  const int max_visible_widgets = (int)(kGridCols * kGridRows);

  home->device_widget_count = 0;
  lv_obj_clean(home->widget_list);

  if (device_count < 0) {
    LOG_ERROR(LOG_TAG, "Failed to fetch device list");
    lv_obj_t *label = lv_label_create(home->widget_list);
    lv_label_set_text(label, "기기 목록을 불러오지 못했습니다.");
    if (home->font) {
      lv_obj_set_style_text_font(label, home->font, 0);
    }
    lv_obj_set_style_text_color(label, lv_palette_main(LV_PALETTE_RED), 0);
    return;
  }

  if (device_count == 0) {
    lv_obj_t *label = lv_label_create(home->widget_list);
    lv_label_set_text(label, "연결된 기기가 없습니다.");
    if (home->font) {
      lv_obj_set_style_text_font(label, home->font, 0);
    }
    return;
  }

  for (int i = 0; i < device_count && i < JIVI_DBUS_LIST_MAX_COUNT; i++) {
    if (!has_any_free_cell(occupied)) {
      break;
    }
    if ((int)home->device_widget_count >= max_visible_widgets) {
      break;
    }

    char device_name[JIVI_DBUS_ITEM_TEXT_LEN];
    int brightness_percent = 68;
    bool enabled = true;
    home_widget_binding_t binding = {};
    std::snprintf(device_name, sizeof(device_name), "%s", devices[i]);
    std::snprintf(binding.device_id, sizeof(binding.device_id), "%s", devices[i]);
    binding.resolved = false;
    binding.valid = false;

    int row_span = 1;

    int chosen_row = -1;
    int chosen_col = -1;
    for (int r = 0; r < (int)kGridRows; r++) {
      for (int c = 0; c < (int)kGridCols; c++) {
        if (can_place_widget(occupied, r, c, row_span)) {
          chosen_row = r;
          chosen_col = c;
          break;
        }
      }
      if (chosen_row >= 0) {
        break;
      }
    }

    if (chosen_row < 0) {
      continue;
    }

    uint32_t index = home->device_widget_count;
    light_widget_create(&home->device_widgets[index], home->widget_list, home->font,
                        device_name, brightness_percent, enabled);
    home->bindings[index] = binding;
    home->event_ctx[index].home = home;
    home->event_ctx[index].index = index;

    if (home->device_widgets[index].switch_obj) {
      lv_obj_add_event_cb(home->device_widgets[index].switch_obj,
                          on_widget_switch_changed, LV_EVENT_VALUE_CHANGED,
                          &home->event_ctx[index]);
    }
    if (home->device_widgets[index].slider) {
      lv_obj_add_event_cb(home->device_widgets[index].slider,
                          on_widget_slider_released, LV_EVENT_RELEASED,
                          &home->event_ctx[index]);
    }

    lv_obj_clear_flag(home->device_widgets[index].card, LV_OBJ_FLAG_HIDDEN);
    lv_obj_set_size(home->device_widgets[index].card, lv_pct(100), lv_pct(100));
    lv_obj_set_grid_cell(home->device_widgets[index].card, LV_GRID_ALIGN_STRETCH,
                         chosen_col, 1, LV_GRID_ALIGN_STRETCH, chosen_row,
                         row_span);
    occupy_widget_slots(occupied, chosen_row, chosen_col, row_span);

    home->device_widget_count = index + 1;
  }

  LOG_INFO(LOG_TAG, "Rendered %u light widgets from %d devices",
           home->device_widget_count, device_count);
}
