#include "home_screen.h"

#include "src/util/dbus_jivi_api.h"
#include "src/util/log.h"
#include <cctype>
#include <cstdio>
#include <cstring>

static const char *LOG_TAG = "home_screen";

namespace {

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

void resolve_widget_state_from_endpoints(const char *device_id,
                                         int *out_brightness_percent,
                                         bool *out_enabled) {
  if (!device_id || !out_brightness_percent || !out_enabled) {
    return;
  }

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

  bool found_power = false;
  bool found_brightness = false;

  for (int i = 0; i < endpoint_count; i++) {
    char endpoint_path[JIVI_DBUS_ITEM_TEXT_LEN * 2];
    std::snprintf(endpoint_path, sizeof(endpoint_path),
                  "/com/jivi/DeviceManager/Device/%s/%s", device_id,
                  endpoint_ids[i]);

    char state_reply[JIVI_DBUS_REPLY_MAX];
    if (jivi_dbus_endpoint_get_state(endpoint_path, state_reply,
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

    for (const char *key : kPowerKeys) {
      if (found_power) {
        break;
      }
      char token[128];
      if (json_extract_value_token(state_obj, key, token, sizeof(token))) {
        bool enabled = true;
        if (parse_bool_from_token(token, &enabled)) {
          *out_enabled = enabled;
          found_power = true;
        }
      }
    }

    for (const char *key : kBrightnessKeys) {
      if (found_brightness) {
        break;
      }
      char token[128];
      if (json_extract_value_token(state_obj, key, token, sizeof(token))) {
        int brightness = 68;
        if (parse_int_from_token(token, &brightness)) {
          *out_brightness_percent = brightness;
          found_brightness = true;
        }
      }
    }

    if (found_power && found_brightness) {
      break;
    }
  }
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
  lv_obj_set_style_pad_left(home->container, 20, 0);
  lv_obj_set_style_pad_right(home->container, 20, 0);
  lv_obj_set_style_pad_top(home->container, 16, 0);
  lv_obj_set_style_pad_bottom(home->container, 16, 0);
  lv_obj_set_layout(home->container, LV_LAYOUT_FLEX);
  lv_obj_set_flex_flow(home->container, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(home->container, LV_FLEX_ALIGN_START,
                        LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);

  home->widget_list = lv_obj_create(home->container);
  lv_obj_set_size(home->widget_list, lv_pct(100), lv_pct(100));
  lv_obj_set_style_border_width(home->widget_list, 0, 0);
  lv_obj_set_style_bg_opa(home->widget_list, LV_OPA_TRANSP, 0);
  lv_obj_set_style_pad_all(home->widget_list, 0, 0);
  lv_obj_set_style_pad_row(home->widget_list, 12, 0);
  lv_obj_set_layout(home->widget_list, LV_LAYOUT_FLEX);
  lv_obj_set_flex_flow(home->widget_list, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(home->widget_list, LV_FLEX_ALIGN_START,
                        LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
  lv_obj_set_scroll_dir(home->widget_list, LV_DIR_VER);
  lv_obj_set_scrollbar_mode(home->widget_list, LV_SCROLLBAR_MODE_AUTO);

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
    char device_name[JIVI_DBUS_ITEM_TEXT_LEN];
    char info_reply[JIVI_DBUS_REPLY_MAX];
    int brightness_percent = 68;
    bool enabled = true;

    if (jivi_dbus_device_get_info(devices[i], info_reply, sizeof(info_reply)) == 0) {
      extract_device_name(info_reply, devices[i], device_name, sizeof(device_name));
    } else {
      std::snprintf(device_name, sizeof(device_name), "%s", devices[i]);
    }

    resolve_widget_state_from_endpoints(devices[i], &brightness_percent, &enabled);

    light_widget_create(&home->device_widgets[home->device_widget_count],
                        home->widget_list, home->font, device_name,
                        brightness_percent, enabled);
    home->device_widget_count++;
  }

  LOG_INFO(LOG_TAG, "Rendered %u light widgets from %d devices",
           home->device_widget_count, device_count);
}
