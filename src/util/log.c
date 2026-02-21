#include "log.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

static log_level_t g_log_level = LOG_LEVEL_INFO;

static const char *log_level_text(log_level_t level) {
  switch (level) {
    case LOG_LEVEL_ERROR:
      return "ERROR";
    case LOG_LEVEL_WARN:
      return "WARN";
    case LOG_LEVEL_INFO:
      return "INFO";
    case LOG_LEVEL_DEBUG:
      return "DEBUG";
    default:
      return "UNKNOWN";
  }
}

static int equals_ignore_case(const char *a, const char *b) {
  if (!a || !b) {
    return 0;
  }

  while (*a && *b) {
    if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) {
      return 0;
    }
    a++;
    b++;
  }
  return *a == '\0' && *b == '\0';
}

void log_set_level(log_level_t level) {
  if (level < LOG_LEVEL_ERROR) {
    g_log_level = LOG_LEVEL_ERROR;
    return;
  }
  if (level > LOG_LEVEL_DEBUG) {
    g_log_level = LOG_LEVEL_DEBUG;
    return;
  }
  g_log_level = level;
}

log_level_t log_get_level(void) { return g_log_level; }

void log_set_level_from_env(void) {
  const char *value = getenv("LOG_LEVEL");
  if (!value || value[0] == '\0') {
    return;
  }

  if (equals_ignore_case(value, "error")) {
    log_set_level(LOG_LEVEL_ERROR);
  } else if (equals_ignore_case(value, "warn") ||
             equals_ignore_case(value, "warning")) {
    log_set_level(LOG_LEVEL_WARN);
  } else if (equals_ignore_case(value, "info")) {
    log_set_level(LOG_LEVEL_INFO);
  } else if (equals_ignore_case(value, "debug")) {
    log_set_level(LOG_LEVEL_DEBUG);
  }
}

void log_vwrite(log_level_t level, const char *tag, const char *fmt, va_list args) {
  if (!fmt || level > g_log_level) {
    return;
  }

  time_t now = time(NULL);
  struct tm now_tm;
  localtime_r(&now, &now_tm);

  char timestamp[20];
  strftime(timestamp, sizeof(timestamp), "%Y-%m-%d %H:%M:%S", &now_tm);

  fprintf(stderr, "[%s] [%s] [%s] ", timestamp, log_level_text(level),
          tag ? tag : "-");
  vfprintf(stderr, fmt, args);
  fputc('\n', stderr);
}

void log_write(log_level_t level, const char *tag, const char *fmt, ...) {
  va_list args;
  va_start(args, fmt);
  log_vwrite(level, tag, fmt, args);
  va_end(args);
}
