#ifndef APP_LOG_H
#define APP_LOG_H

#include "jivi_core/common/util/log.h"

#define LOG_ERROR(tag, fmt, ...) ERROR("[%s] " fmt, (tag), ##__VA_ARGS__)
#define LOG_WARN(tag, fmt, ...) WARN("[%s] " fmt, (tag), ##__VA_ARGS__)
#define LOG_INFO(tag, fmt, ...) LOG("[%s] " fmt, (tag), ##__VA_ARGS__)
#define LOG_DEBUG(tag, fmt, ...) LOG("[%s] " fmt, (tag), ##__VA_ARGS__)

#endif
