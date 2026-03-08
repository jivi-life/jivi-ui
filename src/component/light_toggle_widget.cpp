#include "light_toggle_widget.h"

#include "ui_style.h"
#include <cstring>

namespace {

constexpr lv_style_selector_t kIndicatorCheckedSelector =
    static_cast<lv_style_selector_t>(LV_PART_INDICATOR) |
    static_cast<lv_style_selector_t>(LV_STATE_CHECKED);

void set_font_if_present(lv_obj_t *obj, const lv_font_t *font) {
  if (obj && font) {
    lv_obj_set_style_text_font(obj, font, 0);
  }
}

} // namespace

extern "C" void light_toggle_widget_create(light_toggle_widget_t *widget,
                                             lv_obj_t *parent,
                                             const lv_font_t *font,
                                             const char *title,
                                             bool enabled) {
  if (!widget || !parent) {
    return;
  }

  std::memset(widget, 0, sizeof(*widget));
  widget->font = font;

  widget->card = lv_obj_create(parent);
  lv_obj_remove_style_all(widget->card);
  lv_obj_set_size(widget->card, lv_pct(100), 128);
  lv_obj_set_style_bg_color(widget->card, lv_color_hex(ui_style::kWidgetCardBgHex), 0);
  lv_obj_set_style_bg_opa(widget->card, ui_style::kWidgetCardBgOpa, 0);
  lv_obj_set_style_radius(widget->card, ui_style::kWidgetCardRadius, 0);
  lv_obj_set_style_border_width(widget->card, 0, 0);
  lv_obj_set_style_pad_left(widget->card, 48, 0);
  lv_obj_set_style_pad_right(widget->card, 48, 0);
  lv_obj_set_style_pad_top(widget->card, 28, 0);
  lv_obj_set_style_pad_bottom(widget->card, 28, 0);
  lv_obj_set_layout(widget->card, LV_LAYOUT_FLEX);
  lv_obj_set_flex_flow(widget->card, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(widget->card, LV_FLEX_ALIGN_SPACE_BETWEEN,
                        LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

  lv_obj_t *title_label = lv_label_create(widget->card);
  lv_label_set_text(title_label, title ? title : "조명");
  set_font_if_present(title_label, font);
  lv_obj_set_style_text_color(title_label, lv_color_white(), 0);

  widget->switch_obj = lv_switch_create(widget->card);
  lv_obj_set_size(widget->switch_obj, ui_style::kSwitchDefaultWidth,
                  ui_style::kSwitchDefaultHeight);
  lv_obj_set_style_bg_color(widget->switch_obj,
                            lv_color_hex(ui_style::kSwitchMainOffHex), LV_PART_MAIN);
  lv_obj_set_style_bg_opa(widget->switch_obj, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_set_style_bg_color(widget->switch_obj,
                            lv_color_hex(ui_style::kSwitchIndicatorOnHex),
                            kIndicatorCheckedSelector);
  lv_obj_set_style_bg_opa(widget->switch_obj, LV_OPA_COVER,
                          kIndicatorCheckedSelector);
  lv_obj_set_style_bg_color(widget->switch_obj, lv_color_white(), LV_PART_KNOB);
  lv_obj_set_style_bg_opa(widget->switch_obj, LV_OPA_COVER, LV_PART_KNOB);
  lv_obj_set_style_border_width(widget->switch_obj, 0, LV_PART_MAIN);
  lv_obj_set_style_border_width(widget->switch_obj, 0, LV_PART_INDICATOR);
  lv_obj_set_style_border_width(widget->switch_obj, 0, LV_PART_KNOB);

  if (enabled) {
    lv_obj_add_state(widget->switch_obj, LV_STATE_CHECKED);
  }
}
