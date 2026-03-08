#include "light_widget.h"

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

void set_compact_label_style(lv_obj_t *label, const lv_font_t *font) {
  if (!label) {
    return;
  }

  set_font_if_present(label, font);
  lv_obj_set_style_transform_scale_x(label, 224, 0); // 256 = 100%
  lv_obj_set_style_transform_scale_y(label, 224, 0); // ~87.5%
}

void set_interactive_state(light_widget_t *widget, bool enabled) {
  if (!widget || !widget->slider) {
    return;
  }

  if (enabled) {
    lv_obj_clear_state(widget->slider, LV_STATE_DISABLED);
    lv_obj_set_style_opa(widget->slider, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_opa(widget->slider, LV_OPA_COVER, LV_PART_INDICATOR);
    lv_obj_set_style_opa(widget->slider, LV_OPA_COVER, LV_PART_KNOB);
  } else {
    lv_obj_add_state(widget->slider, LV_STATE_DISABLED);
    lv_obj_set_style_opa(widget->slider, LV_OPA_50, LV_PART_MAIN);
    lv_obj_set_style_opa(widget->slider, LV_OPA_50, LV_PART_INDICATOR);
    lv_obj_set_style_opa(widget->slider, LV_OPA_50, LV_PART_KNOB);
  }
}

void on_slider_changed(lv_event_t *event) {
  light_widget_t *widget =
      static_cast<light_widget_t *>(lv_event_get_user_data(event));
  if (!widget || !widget->slider || !widget->value_label) {
    return;
  }

  int value = lv_slider_get_value(widget->slider);
  lv_label_set_text_fmt(widget->value_label, "%d%%", value);
  set_font_if_present(widget->value_label, widget->font);
}

void on_switch_changed(lv_event_t *event) {
  light_widget_t *widget =
      static_cast<light_widget_t *>(lv_event_get_user_data(event));
  if (!widget || !widget->switch_obj) {
    return;
  }

  bool is_on = lv_obj_has_state(widget->switch_obj, LV_STATE_CHECKED);
  set_interactive_state(widget, is_on);
}

} // namespace

extern "C" void light_widget_create(light_widget_t *widget, lv_obj_t *parent,
                                      const lv_font_t *font, const char *title,
                                      int brightness_percent, bool enabled) {
  if (!widget || !parent) {
    return;
  }

  std::memset(widget, 0, sizeof(*widget));
  widget->font = font;

  if (brightness_percent < 0) {
    brightness_percent = 0;
  }
  if (brightness_percent > 100) {
    brightness_percent = 100;
  }

  widget->card = lv_obj_create(parent);
  lv_obj_remove_style_all(widget->card);
  lv_obj_set_size(widget->card, lv_pct(100), 190);
  lv_obj_set_style_bg_color(widget->card, lv_color_hex(ui_style::kWidgetCardBgHex), 0);
  lv_obj_set_style_bg_opa(widget->card, ui_style::kWidgetCardBgOpa, 0);
  lv_obj_set_style_radius(widget->card, ui_style::kWidgetCardRadius, 0);
  lv_obj_set_style_pad_left(widget->card, 28, 0);
  lv_obj_set_style_pad_right(widget->card, 28, 0);
  lv_obj_set_style_pad_top(widget->card, 20, 0);
  lv_obj_set_style_pad_bottom(widget->card, 20, 0);
  lv_obj_set_style_pad_row(widget->card, 20, 0);
  lv_obj_set_style_border_width(widget->card, 0, 0);
  lv_obj_set_layout(widget->card, LV_LAYOUT_FLEX);
  lv_obj_set_flex_flow(widget->card, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(widget->card, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START,
                        LV_FLEX_ALIGN_START);

  lv_obj_t *top_row = lv_obj_create(widget->card);
  lv_obj_remove_style_all(top_row);
  lv_obj_set_size(top_row, lv_pct(100), LV_SIZE_CONTENT);
  lv_obj_set_style_bg_opa(top_row, LV_OPA_TRANSP, 0);
  lv_obj_set_style_border_width(top_row, 0, 0);
  lv_obj_set_layout(top_row, LV_LAYOUT_FLEX);
  lv_obj_set_flex_flow(top_row, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(top_row, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER,
                        LV_FLEX_ALIGN_CENTER);

  lv_obj_t *title_label = lv_label_create(top_row);
  lv_label_set_text(title_label, title ? title : "조명");
  lv_obj_set_width(title_label, lv_pct(68));
  lv_label_set_long_mode(title_label, LV_LABEL_LONG_DOT);
  set_compact_label_style(title_label, font);
  lv_obj_set_style_text_color(title_label, lv_color_white(), 0);

  widget->switch_obj = lv_switch_create(top_row);
  lv_obj_set_size(widget->switch_obj, ui_style::kSwitchCompactWidth,
                  ui_style::kSwitchCompactHeight);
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

  lv_obj_t *bottom_row = lv_obj_create(widget->card);
  lv_obj_remove_style_all(bottom_row);
  lv_obj_set_size(bottom_row, lv_pct(100), LV_SIZE_CONTENT);
  lv_obj_set_style_bg_opa(bottom_row, LV_OPA_TRANSP, 0);
  lv_obj_set_style_border_width(bottom_row, 0, 0);
  lv_obj_set_layout(bottom_row, LV_LAYOUT_FLEX);
  lv_obj_set_flex_flow(bottom_row, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(bottom_row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER,
                        LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_column(bottom_row, 12, 0);

  lv_obj_t *brightness_label = lv_label_create(bottom_row);
  lv_label_set_text(brightness_label, "밝기");
  lv_obj_set_width(brightness_label, 42);
  lv_label_set_long_mode(brightness_label, LV_LABEL_LONG_DOT);
  set_compact_label_style(brightness_label, font);
  lv_obj_set_style_text_color(brightness_label, lv_color_hex(0xE5E7EB), 0);

  widget->slider = lv_slider_create(bottom_row);
  lv_obj_set_height(widget->slider, 8);
  lv_obj_set_flex_grow(widget->slider, 1);
  lv_slider_set_range(widget->slider, 0, 100);
  lv_slider_set_value(widget->slider, brightness_percent, LV_ANIM_OFF);
  lv_obj_set_style_bg_color(widget->slider, lv_color_hex(0xB0B3B8), LV_PART_MAIN);
  lv_obj_set_style_bg_opa(widget->slider, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_set_style_radius(widget->slider, LV_RADIUS_CIRCLE, LV_PART_MAIN);
  lv_obj_set_style_bg_color(widget->slider, lv_color_hex(0xFF6B35), LV_PART_INDICATOR);
  lv_obj_set_style_bg_grad_color(widget->slider, lv_color_hex(0xB24DFF),
                                 LV_PART_INDICATOR);
  lv_obj_set_style_bg_grad_dir(widget->slider, LV_GRAD_DIR_HOR, LV_PART_INDICATOR);
  lv_obj_set_style_radius(widget->slider, LV_RADIUS_CIRCLE, LV_PART_INDICATOR);
  lv_obj_set_style_bg_color(widget->slider, lv_color_white(), LV_PART_KNOB);
  lv_obj_set_style_border_width(widget->slider, 3, LV_PART_KNOB);
  lv_obj_set_style_border_color(widget->slider,
                                lv_color_hex(ui_style::kSwitchIndicatorOnHex),
                                LV_PART_KNOB);
  lv_obj_set_style_pad_all(widget->slider, 4, LV_PART_KNOB);

  widget->value_label = lv_label_create(bottom_row);
  lv_label_set_text_fmt(widget->value_label, "%d%%", brightness_percent);
  lv_obj_set_width(widget->value_label, 48);
  lv_label_set_long_mode(widget->value_label, LV_LABEL_LONG_DOT);
  set_compact_label_style(widget->value_label, font);
  lv_obj_set_style_text_color(widget->value_label, lv_color_hex(0xF3F4F6), 0);

  if (enabled) {
    lv_obj_add_state(widget->switch_obj, LV_STATE_CHECKED);
  }
  set_interactive_state(widget, enabled);

  lv_obj_add_event_cb(widget->slider, on_slider_changed, LV_EVENT_VALUE_CHANGED,
                      widget);
  lv_obj_add_event_cb(widget->switch_obj, on_switch_changed, LV_EVENT_VALUE_CHANGED,
                      widget);
}
