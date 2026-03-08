#ifndef APP_LOG_H
#define APP_LOG_H

#include <stdarg.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
  LOG_LEVEL_ERROR = 0,
  LOG_LEVEL_WARN,
  LOG_LEVEL_INFO,
  LOG_LEVEL_DEBUG
} log_level_t;

void log_set_level(log_level_t level);
log_level_t log_get_level(void);
void log_set_level_from_env(void);
void log_write(log_level_t level, const char *tag, const char *fmt, ...);
void log_vwrite(log_level_t level, const char *tag, const char *fmt, va_list args);

#define LOG_ERROR(tag, fmt, ...) \
  log_write(LOG_LEVEL_ERROR, (tag), (fmt), ##__VA_ARGS__)
#define LOG_WARN(tag, fmt, ...) \
  log_write(LOG_LEVEL_WARN, (tag), (fmt), ##__VA_ARGS__)
#define LOG_INFO(tag, fmt, ...) \
  log_write(LOG_LEVEL_INFO, (tag), (fmt), ##__VA_ARGS__)
#define LOG_DEBUG(tag, fmt, ...) \
  log_write(LOG_LEVEL_DEBUG, (tag), (fmt), ##__VA_ARGS__)

#ifdef __cplusplus
}
#endif

#endif
