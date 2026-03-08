#ifndef UI_STYLE_H
#define UI_STYLE_H

#include <lvgl.h>

namespace ui_style {

constexpr uint32_t kScreenBgHex = 0x303030;

constexpr uint32_t kWidgetCardBgHex = 0x000000;
constexpr lv_opa_t kWidgetCardBgOpa = LV_OPA_50;
constexpr int32_t kWidgetCardRadius = 16;
constexpr uint32_t kWidgetCardBgGradHex = 0x3A3C42;
constexpr lv_opa_t kWidgetCardBgGradOpa = LV_OPA_20;
constexpr uint32_t kWidgetCardBorderHex = 0x9FA3AA;
constexpr lv_opa_t kWidgetCardBorderOpa = LV_OPA_20;
constexpr int32_t kWidgetCardBorderWidth = 1;
constexpr int32_t kWidgetCardShadowWidth = 18;
constexpr lv_opa_t kWidgetCardShadowOpa = LV_OPA_20;
constexpr uint32_t kWidgetCardShadowHex = 0x8C8F95;
constexpr int32_t kWidgetCardPadHorizontal = 24;
constexpr int32_t kWidgetCardPadVertical = 18;
constexpr int32_t kWidgetCardRowGap = 16;
constexpr int32_t kWidgetTopTitleWidthPct = 66;

constexpr uint8_t kTextScalePrimary = 216;   // 256 = 100%
constexpr uint8_t kTextScaleSecondary = 210; // 256 = 100%

constexpr uint32_t kSwitchMainOffHex = 0xA3A3A3;
constexpr uint32_t kSwitchIndicatorOnHex = 0xB24DFF;
constexpr uint32_t kSwitchKnobHex = 0xF7F7F7;
constexpr int32_t kSwitchCompactWidth = 48;
constexpr int32_t kSwitchCompactHeight = 28;
constexpr int32_t kSwitchDefaultWidth = 56;
constexpr int32_t kSwitchDefaultHeight = 32;

constexpr uint32_t kTextPrimaryHex = 0xF2F2F3;
constexpr uint32_t kTextSecondaryHex = 0xC8C9CD;

constexpr uint32_t kNavPanelBgHex = 0x0C0D10;
constexpr uint32_t kNavPanelBgGradHex = 0x13151A;
constexpr uint32_t kNavPanelBorderHex = 0x3A3D44;
constexpr uint32_t kNavShadowHex = 0x858A93;
constexpr uint32_t kNavTabInactiveTextHex = 0xF3F4F6;
constexpr uint32_t kNavNotifyDotHex = 0xFF7A2F;
constexpr uint32_t kNavTabActiveBgHex = 0xB9BBC1;
constexpr int32_t kNavHeight = 94;
constexpr int32_t kNavRadius = 19;
constexpr int32_t kNavPad = 8;
constexpr int32_t kNavButtonWidth = 109;
constexpr int32_t kNavButtonHeight = 46;
constexpr int32_t kNavButtonRadius = 13;
constexpr int32_t kNavRowPadLeft = 45;
constexpr int32_t kNavRowPadRight = 45;
constexpr int32_t kNavRowPadTop = 16;
constexpr int32_t kNavRowPadBottom = 6;
constexpr int32_t kNavPanelWidth = 536;
constexpr int32_t kNavPanelHeight = 66;
constexpr int32_t kNavSideSpacerSize = 66;
constexpr int32_t kNotifyButtonSize = 66;
constexpr int32_t kNotifyButtonRadius = 14;
constexpr int32_t kNotifyDotSize = 10;
constexpr int32_t kNotifyDotOffsetX = -16;
constexpr int32_t kNotifyDotOffsetY = 13;
constexpr uint8_t kNavTextScale = 220;
constexpr uint8_t kNavIconScale = 235;

constexpr int32_t kHomeContainerPadLeft = 20;
constexpr int32_t kHomeContainerPadRight = 20;
constexpr int32_t kHomeContainerPadTop = 16;
constexpr int32_t kHomeContainerPadBottom = 16;

constexpr uint32_t kGridBoxBgHex = 0xFFFFFF;
constexpr lv_opa_t kGridBoxBgOpa = 64; // ~25%
constexpr int32_t kGridBoxRadius = 16;
constexpr int32_t kGridBoxPad = 12;
constexpr int32_t kGridGap = 12;

constexpr int32_t kSliderHeight = 7;
constexpr int32_t kSliderKnobBorderWidth = 2;
constexpr int32_t kSliderKnobPad = 3;
constexpr int32_t kWidgetBottomGap = 10;
constexpr int32_t kBrightnessLabelWidth = 40;
constexpr int32_t kValueLabelWidth = 44;

constexpr int32_t kDetailArrowButtonSize = 46;
constexpr int32_t kDetailArrowButtonRadius = 12;
constexpr int32_t kDetailArrowGap = 12;
constexpr int32_t kDetailTimerPillWidth = 120;
constexpr int32_t kDetailTimerPillHeight = 40;
constexpr int32_t kDetailTimerPillRadius = 12;

} // namespace ui_style

#endif
