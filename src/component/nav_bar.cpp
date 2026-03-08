#include "nav_bar.h"

#include "ui_style.h"
#include "src/util/log.h"
#include <cstdlib>
#include <cstring>

static const char *LOG_TAG = "nav_bar";

static const char *DEFAULT_TABS_KO[] = {"홈", "기기", "자동화", "설정"};
static const char *DEFAULT_TABS_EN[] = {"Home", "Device", "Automation", "Settings"};
static constexpr uint32_t MAX_TAB_COUNT = 8;

typedef struct {
  lv_obj_t *content_label;
  nav_tab_changed_cb_t on_tab_changed;
  void *user_data;
  const char **tabs;
  uint32_t tab_count;
  uint32_t active_index;
  lv_obj_t *buttons[MAX_TAB_COUNT];
  lv_obj_t *labels[MAX_TAB_COUNT];
  const lv_font_t *font;
} nav_bar_ctx_t;

const nav_bar_style_t NAV_BAR_STYLE_DEFAULT = {
    .nav_height = ui_style::kNavHeight,
    .nav_radius = ui_style::kNavRadius,
    .nav_padding = ui_style::kNavPad,
    .nav_bg_color = 0x0B0E14,
    .flex_main_align = LV_FLEX_ALIGN_SPACE_BETWEEN,
    .flex_cross_align = LV_FLEX_ALIGN_CENTER,
    .flex_track_align = LV_FLEX_ALIGN_CENTER,
    .button_width = ui_style::kNavButtonWidth,
    .button_height = ui_style::kNavButtonHeight,
    .button_radius = ui_style::kNavButtonRadius,
    .button_bg_color = ui_style::kNavTabActiveBgHex,
    .button_pressed_bg_color = 0xA9ABB1,
    .tabs = DEFAULT_TABS_KO,
    .tab_count = 4,
};

static void apply_glass_surface(lv_obj_t *obj, int32_t radius) {
  if (!obj) {
    return;
  }

  lv_obj_set_style_radius(obj, radius, 0);
  lv_obj_set_style_border_width(obj, 1, 0);
  lv_obj_set_style_border_color(obj, lv_color_hex(ui_style::kNavPanelBorderHex), 0);
  lv_obj_set_style_border_opa(obj, LV_OPA_20, 0);
  lv_obj_set_style_bg_color(obj, lv_color_hex(ui_style::kNavPanelBgHex), 0);
  lv_obj_set_style_bg_grad_color(obj, lv_color_hex(ui_style::kNavPanelBgGradHex), 0);
  lv_obj_set_style_bg_grad_dir(obj, LV_GRAD_DIR_HOR, 0);
  lv_obj_set_style_bg_opa(obj, LV_OPA_80, 0);
  lv_obj_set_style_opa_layered(obj, LV_OPA_70, 0);
  lv_obj_set_style_clip_corner(obj, true, 0);
  lv_obj_set_style_blur_backdrop(obj, true, 0);
  lv_obj_set_style_blur_radius(obj, 22, 0);
  lv_obj_set_style_blur_quality(obj, LV_BLUR_QUALITY_PRECISION, 0);
  lv_obj_set_style_shadow_width(obj, 26, 0);
  lv_obj_set_style_shadow_spread(obj, 0, 0);
  lv_obj_set_style_shadow_color(obj, lv_color_hex(ui_style::kNavShadowHex), 0);
  lv_obj_set_style_shadow_opa(obj, 20, 0);
}

static void apply_tab_style(nav_bar_ctx_t *ctx, uint32_t index, bool active) {
  if (!ctx || index >= ctx->tab_count || !ctx->buttons[index] || !ctx->labels[index]) {
    return;
  }

  lv_obj_t *button = ctx->buttons[index];
  lv_obj_t *label = ctx->labels[index];

  lv_obj_set_style_radius(button, NAV_BAR_STYLE_DEFAULT.button_radius, 0);
  lv_obj_set_style_border_width(button, 0, 0);
  lv_obj_set_style_shadow_width(button, 0, 0);

  if (active) {
    lv_obj_set_style_bg_opa(button, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(button,
                              lv_color_hex(NAV_BAR_STYLE_DEFAULT.button_bg_color),
                              0);
    lv_obj_set_style_text_color(label, lv_color_white(), 0);
  } else {
    lv_obj_set_style_bg_opa(button, LV_OPA_TRANSP, 0);
    lv_obj_set_style_text_color(label, lv_color_hex(ui_style::kNavTabInactiveTextHex), 0);
  }
}

static void select_tab(nav_bar_ctx_t *ctx, uint32_t next_index) {
  if (!ctx || next_index >= ctx->tab_count) {
    return;
  }

  ctx->active_index = next_index;
  for (uint32_t i = 0; i < ctx->tab_count; i++) {
    apply_tab_style(ctx, i, i == next_index);
  }

  if (ctx->content_label && ctx->tabs[next_index]) {
    lv_label_set_text_fmt(ctx->content_label, "Active tab: %s", ctx->tabs[next_index]);
  }

  if (ctx->on_tab_changed && ctx->tabs[next_index]) {
    ctx->on_tab_changed(next_index, ctx->tabs[next_index], ctx->user_data);
  }
}

static void nav_button_event_cb(lv_event_t *event) {
  if (!event || lv_event_get_code(event) != LV_EVENT_CLICKED) {
    return;
  }

  nav_bar_ctx_t *ctx = (nav_bar_ctx_t *)lv_event_get_user_data(event);
  lv_obj_t *target = (lv_obj_t *)lv_event_get_target(event);
  if (!ctx || !target) {
    return;
  }

  for (uint32_t i = 0; i < ctx->tab_count; i++) {
    if (ctx->buttons[i] == target) {
      LOG_INFO(LOG_TAG, "Tab selected: index=%u name=%s", i,
               ctx->tabs[i] ? ctx->tabs[i] : "-");
      select_tab(ctx, i);
      return;
    }
  }
}

static void nav_root_delete_cb(lv_event_t *event) {
  if (!event || lv_event_get_code(event) != LV_EVENT_DELETE) {
    return;
  }

  nav_bar_ctx_t *ctx = (nav_bar_ctx_t *)lv_event_get_user_data(event);
  if (ctx) {
    free(ctx);
  }
}

lv_obj_t *create_bottom_nav_bar(lv_obj_t *parent, lv_obj_t *content_label,
                                const lv_font_t *font,
                                nav_tab_changed_cb_t on_tab_changed,
                                void *user_data) {
  const nav_bar_style_t *style = &NAV_BAR_STYLE_DEFAULT;
  const char **resolved_tabs = style->tabs;
  uint32_t resolved_tab_count = style->tab_count;

  if (!font) {
    resolved_tabs = DEFAULT_TABS_EN;
    resolved_tab_count = 4;
  } else if (!resolved_tabs || resolved_tab_count == 0) {
    resolved_tabs = DEFAULT_TABS_KO;
    resolved_tab_count = 4;
  }

  if (resolved_tab_count > MAX_TAB_COUNT) {
    resolved_tab_count = MAX_TAB_COUNT;
  }

  nav_bar_ctx_t *ctx = (nav_bar_ctx_t *)calloc(1, sizeof(*ctx));
  if (!ctx) {
    LOG_ERROR(LOG_TAG, "Failed to allocate nav context");
    return NULL;
  }

  ctx->content_label = content_label;
  ctx->on_tab_changed = on_tab_changed;
  ctx->user_data = user_data;
  ctx->tabs = resolved_tabs;
  ctx->tab_count = resolved_tab_count;
  ctx->font = font;

  lv_obj_t *nav_row = lv_obj_create(parent);
  lv_obj_remove_style_all(nav_row);
  lv_obj_set_size(nav_row, lv_pct(100), style->nav_height);
  lv_obj_set_style_pad_left(nav_row, ui_style::kNavRowPadLeft, 0);
  lv_obj_set_style_pad_right(nav_row, ui_style::kNavRowPadRight, 0);
  lv_obj_set_style_pad_top(nav_row, ui_style::kNavRowPadTop, 0);
  lv_obj_set_style_pad_bottom(nav_row, ui_style::kNavRowPadBottom, 0);
  lv_obj_set_layout(nav_row, LV_LAYOUT_FLEX);
  lv_obj_set_flex_flow(nav_row, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(nav_row, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER,
                        LV_FLEX_ALIGN_CENTER);
  lv_obj_add_event_cb(nav_row, nav_root_delete_cb, LV_EVENT_DELETE, ctx);

  lv_obj_t *left_spacer = lv_obj_create(nav_row);
  lv_obj_remove_style_all(left_spacer);
  lv_obj_set_size(left_spacer, ui_style::kNavSideSpacerSize, ui_style::kNavSideSpacerSize);

  lv_obj_t *nav_panel = lv_obj_create(nav_row);
  lv_obj_set_size(nav_panel, ui_style::kNavPanelWidth, ui_style::kNavPanelHeight);
  lv_obj_set_style_pad_all(nav_panel, style->nav_padding, 0);
  apply_glass_surface(nav_panel, style->nav_radius);
  lv_obj_set_layout(nav_panel, LV_LAYOUT_FLEX);
  lv_obj_set_flex_flow(nav_panel, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(nav_panel, LV_FLEX_ALIGN_SPACE_EVENLY, LV_FLEX_ALIGN_CENTER,
                        LV_FLEX_ALIGN_CENTER);

  for (uint32_t i = 0; i < resolved_tab_count; i++) {
    lv_obj_t *button = lv_button_create(nav_panel);
    lv_obj_set_size(button, style->button_width, style->button_height);
    lv_obj_set_style_border_width(button, 0, 0);
    lv_obj_set_style_shadow_width(button, 0, 0);

    lv_obj_t *button_label = lv_label_create(button);
    lv_label_set_text(button_label, resolved_tabs[i]);
    if (font) {
      lv_obj_set_style_text_font(button_label, font, 0);
    }
    lv_obj_set_style_transform_scale_x(button_label, ui_style::kNavTextScale, 0);
    lv_obj_set_style_transform_scale_y(button_label, ui_style::kNavTextScale, 0);
    lv_obj_center(button_label);

    ctx->buttons[i] = button;
    ctx->labels[i] = button_label;

    lv_obj_add_event_cb(button, nav_button_event_cb, LV_EVENT_CLICKED, ctx);
    apply_tab_style(ctx, i, i == 0);
  }

  lv_obj_t *notify_button = lv_button_create(nav_row);
  lv_obj_set_size(notify_button, ui_style::kNotifyButtonSize, ui_style::kNotifyButtonSize);
  apply_glass_surface(notify_button, ui_style::kNotifyButtonRadius);

  lv_obj_t *bell = lv_label_create(notify_button);
  lv_label_set_text(bell, LV_SYMBOL_BELL);
  lv_obj_set_style_text_color(bell, lv_color_hex(0xF5F7FA), 0);
  lv_obj_set_style_text_font(bell, LV_FONT_DEFAULT, 0);
  lv_obj_set_style_transform_scale_x(bell, ui_style::kNavIconScale, 0);
  lv_obj_set_style_transform_scale_y(bell, ui_style::kNavIconScale, 0);
  lv_obj_center(bell);

  lv_obj_t *dot = lv_obj_create(notify_button);
  lv_obj_remove_style_all(dot);
  lv_obj_set_size(dot, ui_style::kNotifyDotSize, ui_style::kNotifyDotSize);
  lv_obj_set_style_radius(dot, LV_RADIUS_CIRCLE, 0);
  lv_obj_set_style_bg_opa(dot, LV_OPA_COVER, 0);
  lv_obj_set_style_bg_color(dot, lv_color_hex(ui_style::kNavNotifyDotHex), 0);
  lv_obj_align(dot, LV_ALIGN_TOP_RIGHT, ui_style::kNotifyDotOffsetX,
               ui_style::kNotifyDotOffsetY);

  select_tab(ctx, 0);
  return nav_row;
}
