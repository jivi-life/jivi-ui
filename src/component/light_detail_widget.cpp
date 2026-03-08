#include "light_detail_widget.h"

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

lv_obj_t *create_arrow_button(lv_obj_t *parent, const char *symbol,
                              const lv_font_t *font) {
  lv_obj_t *button = lv_button_create(parent);
  lv_obj_set_size(button, ui_style::kDetailArrowButtonSize,
                  ui_style::kDetailArrowButtonSize);
  lv_obj_set_style_radius(button, ui_style::kDetailArrowButtonRadius, 0);
  lv_obj_set_style_border_width(button, 1, 0);
  lv_obj_set_style_border_color(button, lv_color_hex(0xA8A8A8), 0);
  lv_obj_set_style_bg_color(button, lv_color_hex(0xA9A9A9), 0);
  lv_obj_set_style_bg_opa(button, LV_OPA_70, 0);
  lv_obj_set_style_shadow_width(button, 0, 0);

  lv_obj_t *label = lv_label_create(button);
  lv_label_set_text(label, symbol);
  set_font_if_present(label, font);
  lv_obj_set_style_transform_scale_x(label, ui_style::kTextScaleSecondary, 0);
  lv_obj_set_style_transform_scale_y(label, ui_style::kTextScaleSecondary, 0);
  lv_obj_set_style_text_color(label, lv_color_white(), 0);
  lv_obj_center(label);

  return button;
}

} // namespace

extern "C" void light_detail_widget_create(light_detail_widget_t *widget,
                                             lv_obj_t *parent,
                                             const lv_font_t *font,
                                             const char *title,
                                             int temperature,
                                             bool enabled,
                                             const char *timer_text) {
  if (!widget || !parent) {
    return;
  }

  std::memset(widget, 0, sizeof(*widget));
  widget->font = font;

  widget->card = lv_obj_create(parent);
  lv_obj_remove_style_all(widget->card);
  lv_obj_set_size(widget->card, lv_pct(100), 520);
  lv_obj_set_style_bg_color(widget->card, lv_color_hex(ui_style::kWidgetCardBgHex), 0);
  lv_obj_set_style_bg_opa(widget->card, ui_style::kWidgetCardBgOpa, 0);
  lv_obj_set_style_bg_grad_color(widget->card,
                                 lv_color_hex(ui_style::kWidgetCardBgGradHex), 0);
  lv_obj_set_style_bg_grad_dir(widget->card, LV_GRAD_DIR_HOR, 0);
  lv_obj_set_style_radius(widget->card, ui_style::kWidgetCardRadius, 0);
  lv_obj_set_style_border_width(widget->card, ui_style::kWidgetCardBorderWidth, 0);
  lv_obj_set_style_border_color(widget->card,
                                lv_color_hex(ui_style::kWidgetCardBorderHex), 0);
  lv_obj_set_style_border_opa(widget->card, ui_style::kWidgetCardBorderOpa, 0);
  lv_obj_set_style_shadow_width(widget->card, ui_style::kWidgetCardShadowWidth, 0);
  lv_obj_set_style_shadow_color(widget->card,
                                lv_color_hex(ui_style::kWidgetCardShadowHex), 0);
  lv_obj_set_style_shadow_opa(widget->card, ui_style::kWidgetCardShadowOpa, 0);
  lv_obj_set_style_pad_left(widget->card, ui_style::kWidgetCardPadHorizontal, 0);
  lv_obj_set_style_pad_right(widget->card, ui_style::kWidgetCardPadHorizontal, 0);
  lv_obj_set_style_pad_top(widget->card, ui_style::kWidgetCardPadVertical, 0);
  lv_obj_set_style_pad_bottom(widget->card, ui_style::kWidgetCardPadVertical, 0);
  lv_obj_set_layout(widget->card, LV_LAYOUT_FLEX);
  lv_obj_set_flex_flow(widget->card, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(widget->card, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START,
                        LV_FLEX_ALIGN_START);
  lv_obj_set_style_pad_row(widget->card, ui_style::kWidgetCardRowGap, 0);

  lv_obj_t *top_row = lv_obj_create(widget->card);
  lv_obj_remove_style_all(top_row);
  lv_obj_set_size(top_row, lv_pct(100), LV_SIZE_CONTENT);
  lv_obj_set_layout(top_row, LV_LAYOUT_FLEX);
  lv_obj_set_flex_flow(top_row, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(top_row, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER,
                        LV_FLEX_ALIGN_CENTER);

  lv_obj_t *title_label = lv_label_create(top_row);
  lv_label_set_text(title_label, title ? title : "거실 조명");
  set_font_if_present(title_label, font);
  lv_obj_set_style_transform_scale_x(title_label, ui_style::kTextScalePrimary, 0);
  lv_obj_set_style_transform_scale_y(title_label, ui_style::kTextScalePrimary, 0);
  lv_obj_set_style_text_color(title_label, lv_color_hex(ui_style::kTextPrimaryHex), 0);

  widget->switch_obj = lv_switch_create(top_row);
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
  lv_obj_set_style_bg_color(widget->switch_obj,
                            lv_color_hex(ui_style::kSwitchKnobHex), LV_PART_KNOB);
  lv_obj_set_style_bg_opa(widget->switch_obj, LV_OPA_COVER, LV_PART_KNOB);
  lv_obj_set_style_border_width(widget->switch_obj, 0, LV_PART_MAIN);
  lv_obj_set_style_border_width(widget->switch_obj, 0, LV_PART_INDICATOR);
  lv_obj_set_style_border_width(widget->switch_obj, 0, LV_PART_KNOB);
  if (enabled) {
    lv_obj_add_state(widget->switch_obj, LV_STATE_CHECKED);
  }

  lv_obj_t *middle_row = lv_obj_create(widget->card);
  lv_obj_remove_style_all(middle_row);
  lv_obj_set_size(middle_row, lv_pct(100), LV_SIZE_CONTENT);
  lv_obj_set_layout(middle_row, LV_LAYOUT_FLEX);
  lv_obj_set_flex_flow(middle_row, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(middle_row, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_START,
                        LV_FLEX_ALIGN_START);

  lv_obj_t *temp_col = lv_obj_create(middle_row);
  lv_obj_remove_style_all(temp_col);
  lv_obj_set_width(temp_col, lv_pct(70));
  lv_obj_set_height(temp_col, LV_SIZE_CONTENT);
  lv_obj_set_layout(temp_col, LV_LAYOUT_FLEX);
  lv_obj_set_flex_flow(temp_col, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(temp_col, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START,
                        LV_FLEX_ALIGN_START);
  lv_obj_set_style_pad_row(temp_col, 8, 0);

  widget->temp_label = lv_label_create(temp_col);
  lv_label_set_text_fmt(widget->temp_label, "%d°C", temperature);
  set_font_if_present(widget->temp_label, font);
  lv_obj_set_style_text_color(widget->temp_label, lv_color_hex(ui_style::kTextPrimaryHex), 0);
  lv_obj_set_style_text_font(widget->temp_label, LV_FONT_DEFAULT, 0);
  if (font) {
    lv_obj_set_style_text_font(widget->temp_label, font, 0);
  }

  lv_obj_t *desc_label = lv_label_create(temp_col);
  lv_label_set_text(desc_label, "현재 밝기");
  set_font_if_present(desc_label, font);
  lv_obj_set_style_transform_scale_x(desc_label, ui_style::kTextScaleSecondary, 0);
  lv_obj_set_style_transform_scale_y(desc_label, ui_style::kTextScaleSecondary, 0);
  lv_obj_set_style_text_color(desc_label, lv_color_hex(ui_style::kTextSecondaryHex), 0);

  lv_obj_t *button_col = lv_obj_create(middle_row);
  lv_obj_remove_style_all(button_col);
  lv_obj_set_width(button_col, LV_SIZE_CONTENT);
  lv_obj_set_height(button_col, LV_SIZE_CONTENT);
  lv_obj_set_layout(button_col, LV_LAYOUT_FLEX);
  lv_obj_set_flex_flow(button_col, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(button_col, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START,
                        LV_FLEX_ALIGN_START);
  lv_obj_set_style_pad_row(button_col, ui_style::kDetailArrowGap, 0);

  widget->up_button = create_arrow_button(button_col, LV_SYMBOL_UP, font);
  widget->down_button = create_arrow_button(button_col, LV_SYMBOL_DOWN, font);

  lv_obj_t *bottom_row = lv_obj_create(widget->card);
  lv_obj_remove_style_all(bottom_row);
  lv_obj_set_size(bottom_row, lv_pct(100), LV_SIZE_CONTENT);
  lv_obj_set_layout(bottom_row, LV_LAYOUT_FLEX);
  lv_obj_set_flex_flow(bottom_row, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(bottom_row, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER,
                        LV_FLEX_ALIGN_CENTER);

  lv_obj_t *auto_label = lv_label_create(bottom_row);
  lv_label_set_text(auto_label, "Auto turn off");
  set_font_if_present(auto_label, font);
  lv_obj_set_style_transform_scale_x(auto_label, ui_style::kTextScalePrimary, 0);
  lv_obj_set_style_transform_scale_y(auto_label, ui_style::kTextScalePrimary, 0);
  lv_obj_set_style_text_color(auto_label, lv_color_hex(ui_style::kTextPrimaryHex), 0);

  lv_obj_t *timer_pill = lv_obj_create(bottom_row);
  lv_obj_remove_style_all(timer_pill);
  lv_obj_set_size(timer_pill, ui_style::kDetailTimerPillWidth,
                  ui_style::kDetailTimerPillHeight);
  lv_obj_set_style_radius(timer_pill, ui_style::kDetailTimerPillRadius, 0);
  lv_obj_set_style_border_width(timer_pill, 0, 0);
  lv_obj_set_style_bg_color(timer_pill, lv_color_hex(0xC6C6C6), 0);
  lv_obj_set_style_bg_opa(timer_pill, LV_OPA_80, 0);

  lv_obj_t *timer_label = lv_label_create(timer_pill);
  lv_label_set_text(timer_label, timer_text ? timer_text : "4:00 AM");
  set_font_if_present(timer_label, font);
  lv_obj_set_style_transform_scale_x(timer_label, ui_style::kTextScaleSecondary, 0);
  lv_obj_set_style_transform_scale_y(timer_label, ui_style::kTextScaleSecondary, 0);
  lv_obj_set_style_text_color(timer_label, lv_color_hex(0xF6F6F6), 0);
  lv_obj_center(timer_label);
}
