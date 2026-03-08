#ifndef DBUS_JIVI_API_H
#define DBUS_JIVI_API_H

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define JIVI_DBUS_REPLY_MAX 8192
#define JIVI_DBUS_ITEM_TEXT_LEN 256
#define JIVI_DBUS_LIST_MAX_COUNT 128

int jivi_dbus_get_device_id_path_list(
    char items[][JIVI_DBUS_ITEM_TEXT_LEN], int max_count);
int jivi_dbus_request_set_device_name(const char *device_id, const char *name,
                                      char *reply, size_t reply_size);
int jivi_dbus_request_device_remove(const char *device_id, bool remove_cloud,
                                    bool force_remove, char *reply,
                                    size_t reply_size);

int jivi_dbus_start_zigbee_pairing(int timeout_sec, char *reply,
                                   size_t reply_size);
int jivi_dbus_stop_zigbee_pairing(char *reply, size_t reply_size);
int jivi_dbus_start_matter_pairing(int timeout_sec, char *reply,
                                   size_t reply_size);
int jivi_dbus_stop_matter_pairing(char *reply, size_t reply_size);

int jivi_dbus_device_get_info(const char *device_id, char *reply,
                              size_t reply_size);
int jivi_dbus_device_get_endpoint_id_path_list(
    const char *device_id, char items[][JIVI_DBUS_ITEM_TEXT_LEN], int max_count);
int jivi_dbus_device_set_name(const char *device_id, const char *name,
                              char *reply, size_t reply_size);
int jivi_dbus_device_get_name(const char *device_id, char *name,
                              size_t name_size, char *reply, size_t reply_size);

int jivi_dbus_endpoint_get_info(const char *endpoint_path, char *reply,
                                size_t reply_size);
int jivi_dbus_endpoint_get_state(const char *endpoint_path, char *reply,
                                 size_t reply_size);
int jivi_dbus_endpoint_set_state(const char *endpoint_path, const char *json_state,
                                 char *reply, size_t reply_size);

int jivi_dbus_automation_get_all_rules(char *reply, size_t reply_size);
int jivi_dbus_automation_request_insert_rule(const char *tx_id,
                                             const char *rule_json, char *reply,
                                             size_t reply_size);
int jivi_dbus_automation_request_update_rule(const char *tx_id,
                                             const char *rule_json, char *reply,
                                             size_t reply_size);
int jivi_dbus_automation_request_delete_rule(const char *tx_id, int32_t rule_id,
                                             char *reply, size_t reply_size);

#ifdef __cplusplus
}
#endif

#endif
