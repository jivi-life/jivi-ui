#ifndef UI_STYLE_H
#define UI_STYLE_H

#include <lvgl.h>

namespace ui_style {

constexpr uint32_t kScreenBgHex = 0x303030;

constexpr uint32_t kWidgetCardBgHex = 0x000000;
constexpr lv_opa_t kWidgetCardBgOpa = LV_OPA_50;
constexpr int32_t kWidgetCardRadius = 16;

constexpr uint32_t kSwitchMainOffHex = 0xA3A3A3;
constexpr uint32_t kSwitchIndicatorOnHex = 0xB24DFF;
constexpr int32_t kSwitchCompactWidth = 52;
constexpr int32_t kSwitchCompactHeight = 30;
constexpr int32_t kSwitchDefaultWidth = 66;
constexpr int32_t kSwitchDefaultHeight = 38;

constexpr int32_t kHomeContainerPadLeft = 20;
constexpr int32_t kHomeContainerPadRight = 20;
constexpr int32_t kHomeContainerPadTop = 16;
constexpr int32_t kHomeContainerPadBottom = 16;

constexpr uint32_t kGridBoxBgHex = 0xFFFFFF;
constexpr lv_opa_t kGridBoxBgOpa = 64; // ~25%
constexpr int32_t kGridBoxRadius = 16;
constexpr int32_t kGridBoxPad = 12;
constexpr int32_t kGridGap = 12;

} // namespace ui_style

#endif
