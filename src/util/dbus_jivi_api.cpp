#include "dbus_jivi_api.h"
#include "log.h"

#include "jivi_core/client/automationservice/AutomationServiceClient.h"
#include "jivi_core/client/devicemanager/ControllerClient.h"
#include "jivi_core/client/devicemanager/DeviceClient.h"
#include "jivi_core/client/devicemanager/DeviceManagerClient.h"
#include "jivi_core/client/devicemanager/EndpointClient.h"

#include <algorithm>
#include <cctype>
#include <cerrno>
#include <climits>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <map>
#include <memory>
#include <mutex>
#include <sstream>
#include <string>
#include <type_traits>
#include <utility>

namespace {

const char *LOG_TAG = "dbus_api";

std::mutex g_api_mutex;
std::unique_ptr<dm_client::DeviceManagerClient> g_dm_client;
std::unique_ptr<as_client::AutomationServiceClient> g_as_client;

int write_reply(char *reply, size_t reply_size, const std::string &text) {
  if (!reply || reply_size == 0) {
    return 0;
  }
  std::snprintf(reply, reply_size, "%s", text.c_str());
  return 0;
}

std::string escape_json_string(const std::string &src) {
  std::string out;
  out.reserve(src.size() + 16);
  for (char c : src) {
    switch (c) {
    case '\\':
      out += "\\\\";
      break;
    case '"':
      out += "\\\"";
      break;
    case '\b':
      out += "\\b";
      break;
    case '\f':
      out += "\\f";
      break;
    case '\n':
      out += "\\n";
      break;
    case '\r':
      out += "\\r";
      break;
    case '\t':
      out += "\\t";
      break;
    default:
      if (static_cast<unsigned char>(c) < 0x20) {
        char buf[8];
        std::snprintf(buf, sizeof(buf), "\\u%04x", static_cast<unsigned char>(c));
        out += buf;
      } else {
        out += c;
      }
      break;
    }
  }
  return out;
}

std::string state_value_to_json(const dm_client::StateValue &value) {
  return std::visit(
      [](const auto &v) -> std::string {
        using T = std::decay_t<decltype(v)>;
        if constexpr (std::is_same_v<T, bool>) {
          return v ? "true" : "false";
        } else if constexpr (std::is_same_v<T, int32_t>) {
          return std::to_string(v);
        } else if constexpr (std::is_same_v<T, double>) {
          std::ostringstream oss;
          oss << v;
          return oss.str();
        } else {
          return "\"" + escape_json_string(v) + "\"";
        }
      },
      value);
}

std::string state_map_to_json(const dm_client::StateMap &state) {
  std::ostringstream oss;
  oss << "{";
  bool first = true;
  for (const auto &[key, value] : state) {
    if (!first) {
      oss << ",";
    }
    first = false;
    oss << "\"" << escape_json_string(key) << "\":" << state_value_to_json(value);
  }
  oss << "}";
  return oss.str();
}

std::string device_info_to_json(const dm_client::DeviceInfo &info) {
  std::ostringstream oss;
  oss << "{";
  oss << "\"protocolType\":\"" << escape_json_string(info.protocolType) << "\",";
  oss << "\"deviceId\":\"" << escape_json_string(info.deviceId) << "\",";
  oss << "\"name\":\"" << escape_json_string(info.name) << "\",";
  oss << "\"type\":\"" << escape_json_string(info.type) << "\",";
  oss << "\"description\":\"" << escape_json_string(info.description) << "\",";
  oss << "\"model\":\"" << escape_json_string(info.model) << "\",";
  oss << "\"vendor\":\"" << escape_json_string(info.vendor) << "\",";
  oss << "\"powerSource\":\"" << escape_json_string(info.powerSource) << "\",";
  oss << "\"interviewCompleted\":" << (info.interviewCompleted ? "true" : "false")
      << ",";
  oss << "\"interviewing\":" << (info.interviewing ? "true" : "false") << ",";
  oss << "\"supportsOta\":" << (info.supportsOta ? "true" : "false") << ",";
  oss << "\"online\":" << (info.online ? "true" : "false") << ",";
  oss << "\"endpointIds\":[";
  for (size_t i = 0; i < info.endpointIds.size(); ++i) {
    if (i > 0) {
      oss << ",";
    }
    oss << "\"" << escape_json_string(info.endpointIds[i]) << "\"";
  }
  oss << "],";
  oss << "\"locationId\":" << info.locationId;
  oss << "}";
  return oss.str();
}

std::string endpoint_info_to_json(const dm_client::EndpointInfo &info) {
  std::ostringstream oss;
  oss << "{";
  oss << "\"protocolType\":\"" << escape_json_string(info.protocolType) << "\",";
  oss << "\"deviceId\":\"" << escape_json_string(info.deviceId) << "\",";
  oss << "\"endpointId\":\"" << escape_json_string(info.endpointId) << "\",";
  oss << "\"name\":\"" << escape_json_string(info.name) << "\",";
  oss << "\"exposes\":[";
  for (size_t i = 0; i < info.exposes.size(); ++i) {
    const auto &expose = info.exposes[i];
    if (i > 0) {
      oss << ",";
    }
    oss << "{";
    oss << "\"type\":\"" << escape_json_string(expose.type) << "\",";
    oss << "\"property\":\"" << escape_json_string(expose.property) << "\",";
    oss << "\"label\":\"" << escape_json_string(expose.label) << "\",";
    oss << "\"description\":\"" << escape_json_string(expose.description) << "\",";
    oss << "\"access\":" << expose.access << ",";
    oss << "\"attributes\":" << state_map_to_json(expose.attributes);
    oss << "}";
  }
  oss << "]";
  oss << "}";
  return oss.str();
}

std::string endpoint_state_to_json(const dm_client::EndpointState &state) {
  std::ostringstream oss;
  oss << "{";
  oss << "\"deviceId\":\"" << escape_json_string(state.deviceId) << "\",";
  oss << "\"endpointId\":\"" << escape_json_string(state.endpointId) << "\",";
  oss << "\"state\":" << state_map_to_json(state.state) << ",";
  oss << "\"lastSeen\":" << state.lastSeen << ",";
  oss << "\"linkQuality\":" << static_cast<int>(state.linkQuality);
  oss << "}";
  return oss.str();
}

void skip_ws(const std::string &s, size_t &pos) {
  while (pos < s.size() && std::isspace(static_cast<unsigned char>(s[pos])) != 0) {
    ++pos;
  }
}

bool parse_json_string_token(const std::string &s, size_t &pos, std::string &out) {
  if (pos >= s.size() || s[pos] != '"') {
    return false;
  }
  ++pos;
  out.clear();

  while (pos < s.size()) {
    char c = s[pos++];
    if (c == '"') {
      return true;
    }
    if (c == '\\') {
      if (pos >= s.size()) {
        return false;
      }
      char e = s[pos++];
      switch (e) {
      case '"':
      case '\\':
      case '/':
        out.push_back(e);
        break;
      case 'b':
        out.push_back('\b');
        break;
      case 'f':
        out.push_back('\f');
        break;
      case 'n':
        out.push_back('\n');
        break;
      case 'r':
        out.push_back('\r');
        break;
      case 't':
        out.push_back('\t');
        break;
      default:
        return false;
      }
      continue;
    }
    out.push_back(c);
  }

  return false;
}

bool parse_json_state_map(const char *json, dm_client::StateMap &out) {
  if (!json) {
    return false;
  }

  std::string s(json);
  size_t pos = 0;
  skip_ws(s, pos);
  if (pos >= s.size() || s[pos] != '{') {
    return false;
  }
  ++pos;

  out.clear();
  while (true) {
    skip_ws(s, pos);
    if (pos >= s.size()) {
      return false;
    }
    if (s[pos] == '}') {
      ++pos;
      break;
    }

    std::string key;
    if (!parse_json_string_token(s, pos, key)) {
      return false;
    }

    skip_ws(s, pos);
    if (pos >= s.size() || s[pos] != ':') {
      return false;
    }
    ++pos;

    skip_ws(s, pos);
    if (pos >= s.size()) {
      return false;
    }

    if (s[pos] == '"') {
      std::string value;
      if (!parse_json_string_token(s, pos, value)) {
        return false;
      }
      out[key] = value;
    } else if (s.compare(pos, 4, "true") == 0) {
      out[key] = true;
      pos += 4;
    } else if (s.compare(pos, 5, "false") == 0) {
      out[key] = false;
      pos += 5;
    } else {
      size_t num_end = pos;
      while (num_end < s.size() &&
             (std::isdigit(static_cast<unsigned char>(s[num_end])) != 0 ||
              s[num_end] == '-' || s[num_end] == '+' || s[num_end] == '.' ||
              s[num_end] == 'e' || s[num_end] == 'E')) {
        ++num_end;
      }
      if (num_end == pos) {
        return false;
      }
      std::string num_str = s.substr(pos, num_end - pos);
      char *end_ptr = nullptr;
      errno = 0;
      const double number = std::strtod(num_str.c_str(), &end_ptr);
      if (errno != 0 || !end_ptr || *end_ptr != '\0') {
        return false;
      }

      if (num_str.find_first_of(".eE") == std::string::npos) {
        const long value = std::strtol(num_str.c_str(), &end_ptr, 10);
        if (end_ptr && *end_ptr == '\0' && value >= INT32_MIN && value <= INT32_MAX) {
          out[key] = static_cast<int32_t>(value);
        } else {
          out[key] = number;
        }
      } else {
        out[key] = number;
      }
      pos = num_end;
    }

    skip_ws(s, pos);
    if (pos >= s.size()) {
      return false;
    }
    if (s[pos] == ',') {
      ++pos;
      continue;
    }
    if (s[pos] == '}') {
      ++pos;
      break;
    }
    return false;
  }

  skip_ws(s, pos);
  return pos == s.size();
}

std::unique_ptr<dm_client::DeviceManagerClient> &get_dm_client() {
  if (!g_dm_client) {
    g_dm_client = std::make_unique<dm_client::DeviceManagerClient>();
    g_dm_client->Connect();
  }
  return g_dm_client;
}

std::unique_ptr<as_client::AutomationServiceClient> &get_as_client() {
  if (!g_as_client) {
    g_as_client = std::make_unique<as_client::AutomationServiceClient>();
    g_as_client->Connect();
  }
  return g_as_client;
}

std::shared_ptr<dm_client::DeviceClient> get_device_by_id(const std::string &device_id) {
  auto &dm = get_dm_client();
  return dm->GetDevice(device_id);
}

std::shared_ptr<dm_client::EndpointClient>
get_endpoint_by_path(const std::string &endpoint_path) {
  auto &dm = get_dm_client();
  const auto devices = dm->GetDevices();
  for (const auto &[_, device] : devices) {
    if (!device) {
      continue;
    }
    const auto endpoints = device->GetEndpoints();
    for (const auto &[__, endpoint] : endpoints) {
      if (endpoint && endpoint->GetObjectPath() == endpoint_path) {
        return endpoint;
      }
    }
  }
  return nullptr;
}

} // namespace

extern "C" {

int jivi_dbus_get_device_id_path_list(char items[][JIVI_DBUS_ITEM_TEXT_LEN],
                                      int max_count) {
  if (!items || max_count <= 0) {
    return -1;
  }

  std::lock_guard<std::mutex> lock(g_api_mutex);
  try {
    const auto devices = get_dm_client()->GetDevices();
    int count = 0;
    for (const auto &[device_id, _] : devices) {
      if (count >= max_count) {
        break;
      }
      std::snprintf(items[count], JIVI_DBUS_ITEM_TEXT_LEN, "%s", device_id.c_str());
      ++count;
    }
    return count;
  } catch (const std::exception &e) {
    LOG_ERROR(LOG_TAG, "GetDeviceIdPathList failed: %s", e.what());
    return -1;
  }
}

int jivi_dbus_request_set_device_name(const char *device_id, const char *name,
                                      char *reply, size_t reply_size) {
  if (!device_id || !name) {
    return -1;
  }

  std::lock_guard<std::mutex> lock(g_api_mutex);
  try {
    const auto result = get_dm_client()->SetDeviceName(device_id, name);
    write_reply(reply, reply_size, core::GetResultCodeString(result));
    return 0;
  } catch (const std::exception &e) {
    LOG_ERROR(LOG_TAG, "RequestSetDeviceName failed: %s", e.what());
    return -1;
  }
}

int jivi_dbus_request_device_remove(const char *device_id, bool remove_cloud,
                                    bool force_remove, char *reply,
                                    size_t reply_size) {
  (void)remove_cloud;
  if (!device_id) {
    return -1;
  }

  std::lock_guard<std::mutex> lock(g_api_mutex);
  try {
    const auto result = get_dm_client()->RemoveDevice(device_id, force_remove, false);
    write_reply(reply, reply_size, core::GetResultCodeString(result));
    return 0;
  } catch (const std::exception &e) {
    LOG_ERROR(LOG_TAG, "RequestDeviceRemove failed: %s", e.what());
    return -1;
  }
}

int jivi_dbus_start_zigbee_pairing(int timeout_sec, char *reply,
                                   size_t reply_size) {
  std::lock_guard<std::mutex> lock(g_api_mutex);
  try {
    auto controller = get_dm_client()->GetZigbeeController();
    if (!controller) {
      return -1;
    }
    const auto result = controller->StartPairing(timeout_sec);
    write_reply(reply, reply_size, core::GetResultCodeString(result));
    return 0;
  } catch (const std::exception &e) {
    LOG_ERROR(LOG_TAG, "StartZigbeePairing failed: %s", e.what());
    return -1;
  }
}

int jivi_dbus_stop_zigbee_pairing(char *reply, size_t reply_size) {
  std::lock_guard<std::mutex> lock(g_api_mutex);
  try {
    auto controller = get_dm_client()->GetZigbeeController();
    if (!controller) {
      return -1;
    }
    const auto result = controller->StopPairing();
    write_reply(reply, reply_size, core::GetResultCodeString(result));
    return 0;
  } catch (const std::exception &e) {
    LOG_ERROR(LOG_TAG, "StopZigbeePairing failed: %s", e.what());
    return -1;
  }
}

int jivi_dbus_start_matter_pairing(int timeout_sec, char *reply,
                                   size_t reply_size) {
  std::lock_guard<std::mutex> lock(g_api_mutex);
  try {
    auto controller = get_dm_client()->GetMatterController();
    if (!controller) {
      return -1;
    }
    const auto result = controller->StartPairing(timeout_sec);
    write_reply(reply, reply_size, core::GetResultCodeString(result));
    return 0;
  } catch (const std::exception &e) {
    LOG_ERROR(LOG_TAG, "StartMatterPairing failed: %s", e.what());
    return -1;
  }
}

int jivi_dbus_stop_matter_pairing(char *reply, size_t reply_size) {
  std::lock_guard<std::mutex> lock(g_api_mutex);
  try {
    auto controller = get_dm_client()->GetMatterController();
    if (!controller) {
      return -1;
    }
    const auto result = controller->StopPairing();
    write_reply(reply, reply_size, core::GetResultCodeString(result));
    return 0;
  } catch (const std::exception &e) {
    LOG_ERROR(LOG_TAG, "StopMatterPairing failed: %s", e.what());
    return -1;
  }
}

int jivi_dbus_device_get_info(const char *device_id, char *reply,
                              size_t reply_size) {
  if (!device_id) {
    return -1;
  }

  std::lock_guard<std::mutex> lock(g_api_mutex);
  try {
    auto device = get_device_by_id(device_id);
    if (!device) {
      return -1;
    }
    return write_reply(reply, reply_size, device_info_to_json(device->GetInfo()));
  } catch (const std::exception &e) {
    LOG_ERROR(LOG_TAG, "Device.GetInfo failed: %s", e.what());
    return -1;
  }
}

int jivi_dbus_device_get_endpoint_id_path_list(
    const char *device_id, char items[][JIVI_DBUS_ITEM_TEXT_LEN], int max_count) {
  if (!device_id || !items || max_count <= 0) {
    return -1;
  }

  std::lock_guard<std::mutex> lock(g_api_mutex);
  try {
    auto device = get_device_by_id(device_id);
    if (!device) {
      return -1;
    }
    const auto endpoints = device->GetEndpoints();
    int count = 0;
    for (const auto &[endpoint_id, _] : endpoints) {
      if (count >= max_count) {
        break;
      }
      std::snprintf(items[count], JIVI_DBUS_ITEM_TEXT_LEN, "%s", endpoint_id.c_str());
      ++count;
    }
    return count;
  } catch (const std::exception &e) {
    LOG_ERROR(LOG_TAG, "GetEndpointIdPathList failed: %s", e.what());
    return -1;
  }
}

int jivi_dbus_device_set_name(const char *device_id, const char *name,
                              char *reply, size_t reply_size) {
  if (!device_id || !name) {
    return -1;
  }

  std::lock_guard<std::mutex> lock(g_api_mutex);
  try {
    auto device = get_device_by_id(device_id);
    if (!device) {
      return -1;
    }
    const auto result = device->SetName(name);
    write_reply(reply, reply_size, core::GetResultCodeString(result));
    return 0;
  } catch (const std::exception &e) {
    LOG_ERROR(LOG_TAG, "Device.SetName failed: %s", e.what());
    return -1;
  }
}

int jivi_dbus_device_get_name(const char *device_id, char *name,
                              size_t name_size, char *reply, size_t reply_size) {
  if (!device_id) {
    return -1;
  }

  std::lock_guard<std::mutex> lock(g_api_mutex);
  try {
    auto device = get_device_by_id(device_id);
    if (!device) {
      return -1;
    }
    const auto [value, result] = device->GetName();
    if (name && name_size > 0) {
      std::snprintf(name, name_size, "%s", value.c_str());
    }
    write_reply(reply, reply_size, core::GetResultCodeString(result));
    return 0;
  } catch (const std::exception &e) {
    LOG_ERROR(LOG_TAG, "Device.GetName failed: %s", e.what());
    return -1;
  }
}

int jivi_dbus_endpoint_get_info(const char *endpoint_path, char *reply,
                                size_t reply_size) {
  if (!endpoint_path) {
    return -1;
  }

  std::lock_guard<std::mutex> lock(g_api_mutex);
  try {
    auto endpoint = get_endpoint_by_path(endpoint_path);
    if (!endpoint) {
      return -1;
    }
    return write_reply(reply, reply_size,
                       endpoint_info_to_json(endpoint->GetInfo()));
  } catch (const std::exception &e) {
    LOG_ERROR(LOG_TAG, "Endpoint.GetInfo failed: %s", e.what());
    return -1;
  }
}

int jivi_dbus_endpoint_get_state(const char *endpoint_path, char *reply,
                                 size_t reply_size) {
  if (!endpoint_path) {
    return -1;
  }

  std::lock_guard<std::mutex> lock(g_api_mutex);
  try {
    auto endpoint = get_endpoint_by_path(endpoint_path);
    if (!endpoint) {
      return -1;
    }
    return write_reply(reply, reply_size,
                       endpoint_state_to_json(endpoint->GetState()));
  } catch (const std::exception &e) {
    LOG_ERROR(LOG_TAG, "Endpoint.GetState failed: %s", e.what());
    return -1;
  }
}

int jivi_dbus_endpoint_set_state(const char *endpoint_path, const char *json_state,
                                 char *reply, size_t reply_size) {
  if (!endpoint_path || !json_state) {
    return -1;
  }

  std::lock_guard<std::mutex> lock(g_api_mutex);
  try {
    dm_client::StateMap state;
    if (!parse_json_state_map(json_state, state)) {
      LOG_ERROR(LOG_TAG, "Endpoint.SetState invalid json payload: %s", json_state);
      return -1;
    }

    auto endpoint = get_endpoint_by_path(endpoint_path);
    if (!endpoint) {
      return -1;
    }
    const auto result = endpoint->SetState(state);
    write_reply(reply, reply_size, core::GetResultCodeString(result));
    return 0;
  } catch (const std::exception &e) {
    LOG_ERROR(LOG_TAG, "Endpoint.SetState failed: %s", e.what());
    return -1;
  }
}

int jivi_dbus_automation_get_all_rules(char *reply, size_t reply_size) {
  std::lock_guard<std::mutex> lock(g_api_mutex);
  try {
    const auto rules = get_as_client()->GetRules();
    std::ostringstream oss;
    oss << "[";
    bool first = true;
    for (const auto &[rule_id, rule] : rules) {
      if (!first) {
        oss << ",";
      }
      first = false;
      oss << "{\"rule_id\":" << rule_id << ",\"name\":\""
          << escape_json_string(rule.name) << "\",\"enabled\":"
          << (rule.enabled ? "true" : "false") << "}";
    }
    oss << "]";
    return write_reply(reply, reply_size, oss.str());
  } catch (const std::exception &e) {
    LOG_ERROR(LOG_TAG, "Automation.GetAllRules failed: %s", e.what());
    return -1;
  }
}

int jivi_dbus_automation_request_insert_rule(const char *tx_id,
                                             const char *rule_json, char *reply,
                                             size_t reply_size) {
  (void)tx_id;
  (void)rule_json;
  write_reply(reply, reply_size,
              "unsupported in hmi-spike: insert requires Rule struct parsing");
  return -1;
}

int jivi_dbus_automation_request_update_rule(const char *tx_id,
                                             const char *rule_json, char *reply,
                                             size_t reply_size) {
  (void)tx_id;
  (void)rule_json;
  write_reply(reply, reply_size,
              "unsupported in hmi-spike: update requires Rule struct parsing");
  return -1;
}

int jivi_dbus_automation_request_delete_rule(const char *tx_id, int32_t rule_id,
                                             char *reply, size_t reply_size) {
  if (!tx_id) {
    return -1;
  }

  std::lock_guard<std::mutex> lock(g_api_mutex);
  try {
    const auto [result, error_message] =
        get_as_client()->RequestDeleteRule(tx_id, rule_id);
    std::string payload = core::GetResultCodeString(result);
    if (!error_message.empty()) {
      payload += ":";
      payload += error_message;
    }
    write_reply(reply, reply_size, payload);
    return 0;
  } catch (const std::exception &e) {
    LOG_ERROR(LOG_TAG, "Automation.RequestDeleteRule failed: %s", e.what());
    return -1;
  }
}

} // extern "C"
