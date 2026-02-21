#include "dbus_jivi_api.h"
#include "log.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *LOG_TAG = "dbus_api";
static const size_t DBUS_REPLY_LOG_PREVIEW_MAX = 512;

#define JIVI_DM_DEST "com.jivi.DeviceManager"
#define JIVI_DM_ROOT_PATH "/com/jivi/DeviceManager"
#define JIVI_ZIGBEE_PATH "/com/jivi/DeviceManager/ZigbeeController"
#define JIVI_MATTER_PATH "/com/jivi/DeviceManager/MatterController"
#define JIVI_AUTOMATION_DEST "com.jivi.AutomationService"
#define JIVI_AUTOMATION_PATH "/com/jivi/AutomationService"

#ifndef JIVI_DBUS_USE_SSH_DEFAULT
#define JIVI_DBUS_USE_SSH_DEFAULT 0
#endif

#ifndef JIVI_DBUS_SSH_TARGET_DEFAULT
#define JIVI_DBUS_SSH_TARGET_DEFAULT ""
#endif

static int parse_bool_text(const char *text, int default_value) {
  if (!text || text[0] == '\0') {
    return default_value;
  }

  char lower[16];
  size_t i = 0;
  while (text[i] != '\0' && i + 1 < sizeof(lower)) {
    lower[i] = (char)tolower((unsigned char)text[i]);
    i++;
  }
  lower[i] = '\0';

  if (strcmp(lower, "1") == 0 || strcmp(lower, "true") == 0 ||
      strcmp(lower, "yes") == 0 || strcmp(lower, "on") == 0) {
    return 1;
  }
  if (strcmp(lower, "0") == 0 || strcmp(lower, "false") == 0 ||
      strcmp(lower, "no") == 0 || strcmp(lower, "off") == 0) {
    return 0;
  }

  return default_value;
}

static const char *resolve_ssh_target(void) {
  const char *env_target = getenv("JIVI_DBUS_SSH_TARGET");
  if (env_target && env_target[0] != '\0') {
    return env_target;
  }
  if (JIVI_DBUS_SSH_TARGET_DEFAULT[0] != '\0') {
    return JIVI_DBUS_SSH_TARGET_DEFAULT;
  }
  return NULL;
}

static int should_use_ssh(void) {
  const char *env_toggle = getenv("JIVI_DBUS_USE_SSH");
  if (env_toggle && env_toggle[0] != '\0') {
    return parse_bool_text(env_toggle, JIVI_DBUS_USE_SSH_DEFAULT);
  }

  /* If a target is explicitly provided at runtime, prefer remote execution. */
  const char *env_target = getenv("JIVI_DBUS_SSH_TARGET");
  if (env_target && env_target[0] != '\0') {
    return 1;
  }

  return JIVI_DBUS_USE_SSH_DEFAULT;
}

static int escape_shell_single_quotes(const char *src, char *dst, size_t dst_size) {
  if (!src || !dst || dst_size == 0) {
    return -1;
  }

  size_t out = 0;
  for (size_t i = 0; src[i] != '\0'; i++) {
    if (src[i] == '\'') {
      const char *escaped = "'\\''";
      size_t escaped_len = 4;
      if (out + escaped_len >= dst_size) {
        return -1;
      }
      memcpy(dst + out, escaped, escaped_len);
      out += escaped_len;
      continue;
    }

    if (out + 1 >= dst_size) {
      return -1;
    }
    dst[out++] = src[i];
  }

  dst[out] = '\0';
  return 0;
}

static int build_exec_command(const char *dbus_cmd, char *exec_cmd,
                              size_t exec_cmd_size) {
  if (!dbus_cmd || !exec_cmd || exec_cmd_size == 0) {
    LOG_ERROR(LOG_TAG, "build_exec_command called with invalid arguments");
    return -1;
  }

  if (!should_use_ssh()) {
    snprintf(exec_cmd, exec_cmd_size, "%s", dbus_cmd);
    return 0;
  }

  const char *target = resolve_ssh_target();
  if (!target || target[0] == '\0') {
    LOG_ERROR(LOG_TAG, "SSH mode enabled but no SSH target configured");
    return -1;
  }

  char escaped_target[256];
  char escaped_remote_cmd[4096];
  if (escape_shell_single_quotes(target, escaped_target, sizeof(escaped_target)) !=
      0) {
    LOG_ERROR(LOG_TAG, "Failed to escape SSH target");
    return -1;
  }
  if (escape_shell_single_quotes(dbus_cmd, escaped_remote_cmd,
                                 sizeof(escaped_remote_cmd)) != 0) {
    LOG_ERROR(LOG_TAG, "Failed to escape remote D-Bus command");
    return -1;
  }

  snprintf(exec_cmd, exec_cmd_size, "ssh '%s' '%s'", escaped_target,
           escaped_remote_cmd);
  return 0;
}

static int run_dbus_command(const char *cmd, char *reply, size_t reply_size) {
  if (!cmd) {
    LOG_ERROR(LOG_TAG, "run_dbus_command called with null command");
    return -1;
  }

  char exec_cmd[8192];
  if (build_exec_command(cmd, exec_cmd, sizeof(exec_cmd)) != 0) {
    LOG_ERROR(LOG_TAG, "Failed to build executable command");
    return -1;
  }
  LOG_INFO(LOG_TAG, "Command: %s", exec_cmd);

  FILE *fp = popen(exec_cmd, "r");
  if (!fp) {
    LOG_ERROR(LOG_TAG, "popen failed for command");
    return -1;
  }

  if (reply && reply_size > 0) {
    reply[0] = '\0';
  }

  char line[512];
  size_t used = 0;
  while (fgets(line, sizeof(line), fp) != NULL) {
    if (!reply || reply_size == 0 || used + 1 >= reply_size) {
      continue;
    }

    size_t line_len = strlen(line);
    size_t to_copy = line_len;
    if (used + to_copy + 1 > reply_size) {
      to_copy = (reply_size - 1) - used;
    }
    memcpy(reply + used, line, to_copy);
    used += to_copy;
    reply[used] = '\0';
  }

  int rc = pclose(fp);
  if (rc != 0) {
    if (reply && reply[0] != '\0') {
      LOG_INFO(LOG_TAG, "Result(rc=%d): %.512s%s", rc, reply,
               strlen(reply) > DBUS_REPLY_LOG_PREVIEW_MAX ? "..." : "");
    } else {
      LOG_INFO(LOG_TAG, "Result(rc=%d): <empty>", rc);
    }
    LOG_ERROR(LOG_TAG, "Command failed with rc=%d: %s", rc, exec_cmd);
  } else if (reply && reply[0] != '\0') {
    LOG_INFO(LOG_TAG, "Result: %.512s%s", reply,
             strlen(reply) > DBUS_REPLY_LOG_PREVIEW_MAX ? "..." : "");
  } else {
    LOG_INFO(LOG_TAG, "Result: <empty>");
  }
  return rc == 0 ? 0 : -1;
}

static int parse_quoted_items(const char *reply,
                              char items[][JIVI_DBUS_ITEM_TEXT_LEN],
                              int max_count) {
  if (!reply || !items || max_count <= 0) {
    LOG_ERROR(LOG_TAG, "parse_quoted_items called with invalid arguments");
    return -1;
  }

  int count = 0;
  const char *p = reply;
  while (count < max_count) {
    const char *start = strchr(p, '"');
    if (!start) {
      break;
    }
    const char *end = strchr(start + 1, '"');
    if (!end) {
      break;
    }

    size_t len = (size_t)(end - (start + 1));
    if (len >= JIVI_DBUS_ITEM_TEXT_LEN) {
      len = JIVI_DBUS_ITEM_TEXT_LEN - 1;
    }

    memcpy(items[count], start + 1, len);
    items[count][len] = '\0';
    count++;
    p = end + 1;
  }

  LOG_DEBUG(LOG_TAG, "Parsed quoted item count: %d", count);
  return count;
}

static int parse_dict_entry_keys(const char *reply,
                                 char items[][JIVI_DBUS_ITEM_TEXT_LEN],
                                 int max_count) {
  if (!reply || !items || max_count <= 0) {
    LOG_ERROR(LOG_TAG, "parse_dict_entry_keys called with invalid arguments");
    return -1;
  }

  int count = 0;
  const char *p = reply;
  while (count < max_count) {
    const char *entry = strstr(p, "dict entry(");
    if (!entry) {
      break;
    }

    const char *start = strchr(entry, '"');
    if (!start) {
      break;
    }
    const char *end = strchr(start + 1, '"');
    if (!end) {
      break;
    }

    size_t len = (size_t)(end - (start + 1));
    if (len >= JIVI_DBUS_ITEM_TEXT_LEN) {
      len = JIVI_DBUS_ITEM_TEXT_LEN - 1;
    }

    memcpy(items[count], start + 1, len);
    items[count][len] = '\0';
    count++;
    p = end + 1;
  }

  LOG_DEBUG(LOG_TAG, "Parsed dict-entry key count: %d", count);
  return count;
}

int jivi_dbus_get_device_id_path_list(
    char items[][JIVI_DBUS_ITEM_TEXT_LEN], int max_count) {
  char reply[JIVI_DBUS_REPLY_MAX];
  const char *cmd =
      "dbus-send --session --print-reply --dest=" JIVI_DM_DEST " " JIVI_DM_ROOT_PATH
      " com.jivi.DeviceManager.GetDeviceIdPathList 2>/dev/null";
  if (run_dbus_command(cmd, reply, sizeof(reply)) != 0) {
    return -1;
  }
  if (strstr(reply, "dict entry(") != NULL) {
    return parse_dict_entry_keys(reply, items, max_count);
  }
  return parse_quoted_items(reply, items, max_count);
}

int jivi_dbus_request_set_device_name(const char *device_id, const char *name,
                                      char *reply, size_t reply_size) {
  char escaped_id[256];
  char escaped_name[512];
  char cmd[1400];

  if (!device_id || !name) {
    return -1;
  }
  if (escape_shell_single_quotes(device_id, escaped_id, sizeof(escaped_id)) != 0) {
    return -1;
  }
  if (escape_shell_single_quotes(name, escaped_name, sizeof(escaped_name)) != 0) {
    return -1;
  }

  snprintf(cmd, sizeof(cmd),
           "dbus-send --session --print-reply --dest=%s %s "
           "com.jivi.DeviceManager.RequestSetDeviceName string:'%s' string:'%s' "
           "2>/dev/null",
           JIVI_DM_DEST, JIVI_DM_ROOT_PATH, escaped_id, escaped_name);
  return run_dbus_command(cmd, reply, reply_size);
}

int jivi_dbus_request_device_remove(const char *device_id, bool remove_cloud,
                                    bool force_remove, char *reply,
                                    size_t reply_size) {
  char escaped_id[256];
  char cmd[1400];

  if (!device_id) {
    return -1;
  }
  if (escape_shell_single_quotes(device_id, escaped_id, sizeof(escaped_id)) != 0) {
    return -1;
  }

  snprintf(cmd, sizeof(cmd),
           "dbus-send --session --print-reply --dest=%s %s "
           "com.jivi.DeviceManager.RequestDeviceRemove string:'%s' boolean:%s "
           "boolean:%s 2>/dev/null",
           JIVI_DM_DEST, JIVI_DM_ROOT_PATH, escaped_id,
           remove_cloud ? "true" : "false", force_remove ? "true" : "false");
  return run_dbus_command(cmd, reply, reply_size);
}

int jivi_dbus_start_zigbee_pairing(int timeout_sec, char *reply,
                                   size_t reply_size) {
  char cmd[512];
  snprintf(cmd, sizeof(cmd),
           "dbus-send --session --print-reply --dest=%s %s "
           "com.jivi.DeviceManager.Controller.StartPairing int32:%d 2>/dev/null",
           JIVI_DM_DEST, JIVI_ZIGBEE_PATH, timeout_sec);
  return run_dbus_command(cmd, reply, reply_size);
}

int jivi_dbus_stop_zigbee_pairing(char *reply, size_t reply_size) {
  const char *cmd =
      "dbus-send --session --print-reply --dest=" JIVI_DM_DEST " " JIVI_ZIGBEE_PATH
      " com.jivi.DeviceManager.Controller.StopPairing 2>/dev/null";
  return run_dbus_command(cmd, reply, reply_size);
}

int jivi_dbus_start_matter_pairing(int timeout_sec, char *reply,
                                   size_t reply_size) {
  char cmd[512];
  snprintf(cmd, sizeof(cmd),
           "dbus-send --session --print-reply --dest=%s %s "
           "com.jivi.DeviceManager.Controller.StartPairing int32:%d 2>/dev/null",
           JIVI_DM_DEST, JIVI_MATTER_PATH, timeout_sec);
  return run_dbus_command(cmd, reply, reply_size);
}

int jivi_dbus_stop_matter_pairing(char *reply, size_t reply_size) {
  const char *cmd =
      "dbus-send --session --print-reply --dest=" JIVI_DM_DEST " " JIVI_MATTER_PATH
      " com.jivi.DeviceManager.Controller.StopPairing 2>/dev/null";
  return run_dbus_command(cmd, reply, reply_size);
}

int jivi_dbus_device_get_info(const char *device_id, char *reply,
                              size_t reply_size) {
  char escaped_id[256];
  char cmd[1024];

  if (!device_id) {
    return -1;
  }
  if (escape_shell_single_quotes(device_id, escaped_id, sizeof(escaped_id)) != 0) {
    return -1;
  }

  snprintf(cmd, sizeof(cmd),
           "dbus-send --session --print-reply --dest=%s "
           "/com/jivi/DeviceManager/Device/%s com.jivi.DeviceManager.Device.GetInfo "
           "2>/dev/null",
           JIVI_DM_DEST, escaped_id);
  return run_dbus_command(cmd, reply, reply_size);
}

int jivi_dbus_device_get_endpoint_id_path_list(
    const char *device_id, char items[][JIVI_DBUS_ITEM_TEXT_LEN], int max_count) {
  char escaped_id[256];
  char cmd[1024];
  char reply[JIVI_DBUS_REPLY_MAX];

  if (!device_id) {
    return -1;
  }
  if (escape_shell_single_quotes(device_id, escaped_id, sizeof(escaped_id)) != 0) {
    return -1;
  }

  snprintf(cmd, sizeof(cmd),
           "dbus-send --session --print-reply --dest=%s "
           "/com/jivi/DeviceManager/Device/%s "
           "com.jivi.DeviceManager.Device.GetEndpointIdPathList 2>/dev/null",
           JIVI_DM_DEST, escaped_id);
  if (run_dbus_command(cmd, reply, sizeof(reply)) != 0) {
    return -1;
  }
  if (strstr(reply, "dict entry(") != NULL) {
    return parse_dict_entry_keys(reply, items, max_count);
  }
  return parse_quoted_items(reply, items, max_count);
}

int jivi_dbus_device_set_name(const char *device_id, const char *name,
                              char *reply, size_t reply_size) {
  char escaped_id[256];
  char escaped_name[512];
  char cmd[1400];

  if (!device_id || !name) {
    return -1;
  }
  if (escape_shell_single_quotes(device_id, escaped_id, sizeof(escaped_id)) != 0) {
    return -1;
  }
  if (escape_shell_single_quotes(name, escaped_name, sizeof(escaped_name)) != 0) {
    return -1;
  }

  snprintf(cmd, sizeof(cmd),
           "dbus-send --session --print-reply --dest=%s "
           "/com/jivi/DeviceManager/Device/%s com.jivi.DeviceManager.Device.SetName "
           "string:'%s' 2>/dev/null",
           JIVI_DM_DEST, escaped_id, escaped_name);
  return run_dbus_command(cmd, reply, reply_size);
}

int jivi_dbus_device_get_name(const char *device_id, char *name,
                              size_t name_size, char *reply, size_t reply_size) {
  char escaped_id[256];
  char cmd[1024];
  char local_reply[JIVI_DBUS_REPLY_MAX];
  char item[JIVI_DBUS_ITEM_TEXT_LEN];
  char items[1][JIVI_DBUS_ITEM_TEXT_LEN];

  if (!device_id) {
    return -1;
  }
  if (escape_shell_single_quotes(device_id, escaped_id, sizeof(escaped_id)) != 0) {
    return -1;
  }

  snprintf(cmd, sizeof(cmd),
           "dbus-send --session --print-reply --dest=%s "
           "/com/jivi/DeviceManager/Device/%s com.jivi.DeviceManager.Device.GetName "
           "2>/dev/null",
           JIVI_DM_DEST, escaped_id);

  if (run_dbus_command(cmd, local_reply, sizeof(local_reply)) != 0) {
    return -1;
  }

  if (reply && reply_size > 0) {
    snprintf(reply, reply_size, "%s", local_reply);
  }

  if (parse_quoted_items(local_reply, items, 1) <= 0) {
    return -1;
  }
  snprintf(item, sizeof(item), "%s", items[0]);
  if (name && name_size > 0) {
    snprintf(name, name_size, "%s", item);
  }

  return 0;
}

int jivi_dbus_endpoint_get_info(const char *endpoint_path, char *reply,
                                size_t reply_size) {
  char cmd[1024];
  if (!endpoint_path) {
    return -1;
  }

  snprintf(cmd, sizeof(cmd),
           "dbus-send --session --print-reply --dest=%s %s "
           "com.jivi.DeviceManager.Endpoint.GetInfo 2>/dev/null",
           JIVI_DM_DEST, endpoint_path);
  return run_dbus_command(cmd, reply, reply_size);
}

int jivi_dbus_endpoint_get_state(const char *endpoint_path, char *reply,
                                 size_t reply_size) {
  char cmd[1024];
  if (!endpoint_path) {
    return -1;
  }

  snprintf(cmd, sizeof(cmd),
           "dbus-send --session --print-reply --dest=%s %s "
           "com.jivi.DeviceManager.Endpoint.GetState 2>/dev/null",
           JIVI_DM_DEST, endpoint_path);
  return run_dbus_command(cmd, reply, reply_size);
}

int jivi_dbus_endpoint_set_state(const char *endpoint_path, const char *json_state,
                                 char *reply, size_t reply_size) {
  char escaped_json[1024];
  char cmd[2048];

  if (!endpoint_path || !json_state) {
    return -1;
  }
  if (escape_shell_single_quotes(json_state, escaped_json, sizeof(escaped_json)) !=
      0) {
    return -1;
  }

  snprintf(cmd, sizeof(cmd),
           "dbus-send --session --print-reply --dest=%s %s "
           "com.jivi.DeviceManager.Endpoint.SetState string:'%s' 2>/dev/null",
           JIVI_DM_DEST, endpoint_path, escaped_json);
  return run_dbus_command(cmd, reply, reply_size);
}

int jivi_dbus_automation_get_all_rules(char *reply, size_t reply_size) {
  const char *cmd =
      "dbus-send --session --print-reply --dest=" JIVI_AUTOMATION_DEST " "
      JIVI_AUTOMATION_PATH " com.jivi.AutomationService.GetAllRules 2>/dev/null";
  return run_dbus_command(cmd, reply, reply_size);
}

int jivi_dbus_automation_request_insert_rule(const char *tx_id,
                                             const char *rule_json, char *reply,
                                             size_t reply_size) {
  char escaped_tx_id[256];
  char escaped_json[2048];
  char cmd[4096];

  if (!tx_id || !rule_json) {
    return -1;
  }
  if (escape_shell_single_quotes(tx_id, escaped_tx_id, sizeof(escaped_tx_id)) != 0) {
    return -1;
  }
  if (escape_shell_single_quotes(rule_json, escaped_json, sizeof(escaped_json)) !=
      0) {
    return -1;
  }

  snprintf(cmd, sizeof(cmd),
           "dbus-send --session --print-reply --dest=%s %s "
           "com.jivi.AutomationService.RequestInsertRule string:'%s' string:'%s' "
           "2>/dev/null",
           JIVI_AUTOMATION_DEST, JIVI_AUTOMATION_PATH, escaped_tx_id, escaped_json);
  return run_dbus_command(cmd, reply, reply_size);
}

int jivi_dbus_automation_request_update_rule(const char *tx_id,
                                             const char *rule_json, char *reply,
                                             size_t reply_size) {
  char escaped_tx_id[256];
  char escaped_json[2048];
  char cmd[4096];

  if (!tx_id || !rule_json) {
    return -1;
  }
  if (escape_shell_single_quotes(tx_id, escaped_tx_id, sizeof(escaped_tx_id)) != 0) {
    return -1;
  }
  if (escape_shell_single_quotes(rule_json, escaped_json, sizeof(escaped_json)) !=
      0) {
    return -1;
  }

  snprintf(cmd, sizeof(cmd),
           "dbus-send --session --print-reply --dest=%s %s "
           "com.jivi.AutomationService.RequestUpdateRule string:'%s' string:'%s' "
           "2>/dev/null",
           JIVI_AUTOMATION_DEST, JIVI_AUTOMATION_PATH, escaped_tx_id, escaped_json);
  return run_dbus_command(cmd, reply, reply_size);
}

int jivi_dbus_automation_request_delete_rule(const char *tx_id, int32_t rule_id,
                                             char *reply, size_t reply_size) {
  char escaped_tx_id[256];
  char cmd[1024];

  if (!tx_id) {
    return -1;
  }
  if (escape_shell_single_quotes(tx_id, escaped_tx_id, sizeof(escaped_tx_id)) != 0) {
    return -1;
  }

  snprintf(cmd, sizeof(cmd),
           "dbus-send --session --print-reply --dest=%s %s "
           "com.jivi.AutomationService.RequestDeleteRule string:'%s' int32:%d "
           "2>/dev/null",
           JIVI_AUTOMATION_DEST, JIVI_AUTOMATION_PATH, escaped_tx_id, rule_id);
  return run_dbus_command(cmd, reply, reply_size);
}
