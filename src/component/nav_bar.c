#include "nav_bar.h"
#include <stdlib.h>

static const char *DEFAULT_TABS_KO[] = {"홈", "기기", "자동화", "설정"};
static const char *DEFAULT_TABS_EN[] = {"Home", "Device", "Automation", "Settings"};

typedef struct {
  lv_obj_t *content_label;
  nav_tab_changed_cb_t on_tab_changed;
  void *user_data;
  uint32_t tab_index;
  const char *tab_name;
} nav_button_ctx_t;

const nav_bar_style_t NAV_BAR_STYLE_DEFAULT = {
    .nav_height = 60,
    .nav_radius = 0,
    .nav_padding = 8,
    .nav_bg_color = 0x1f2937,
    .flex_main_align = LV_FLEX_ALIGN_SPACE_EVENLY,
    .flex_cross_align = LV_FLEX_ALIGN_CENTER,
    .flex_track_align = LV_FLEX_ALIGN_CENTER,
    .button_width = 130,
    .button_height = 44,
    .button_radius = 8,
    .button_bg_color = 0x374151,
    .button_pressed_bg_color = 0x4b5563,
    .tabs = DEFAULT_TABS_KO,
    .tab_count = 4,
};

static void nav_button_event_cb(lv_event_t *event) {
  if (lv_event_get_code(event) != LV_EVENT_CLICKED) {
    return;
  }

  lv_obj_t *button = lv_event_get_target_obj(event);
  const char *tab_name = (const char *)lv_event_get_user_data(event);
  lv_obj_t *content_label = lv_obj_get_user_data(button);

  if (content_label && tab_name) {
    lv_label_set_text_fmt(content_label, "Active tab: %s", tab_name);
  }
}

static void nav_button_event_cb_with_ctx(lv_event_t *event) {
  if (lv_event_get_code(event) != LV_EVENT_CLICKED) {
    return;
  }

  nav_button_ctx_t *ctx = (nav_button_ctx_t *)lv_event_get_user_data(event);
  if (!ctx) {
    return;
  }

  if (ctx->content_label && ctx->tab_name) {
    lv_label_set_text_fmt(ctx->content_label, "Active tab: %s", ctx->tab_name);
  }
  if (ctx->on_tab_changed && ctx->tab_name) {
    ctx->on_tab_changed(ctx->tab_index, ctx->tab_name, ctx->user_data);
  }
}

lv_obj_t *create_bottom_nav_bar_with_style(lv_obj_t *parent,
                                           lv_obj_t *content_label,
                                           const lv_font_t *font,
                                           const nav_bar_style_t *style) {
  const nav_bar_style_t *resolved_style =
      (style != NULL) ? style : &NAV_BAR_STYLE_DEFAULT;

  const char **resolved_tabs = resolved_style->tabs;
  uint32_t resolved_tab_count = resolved_style->tab_count;

  if ((resolved_tabs == NULL || resolved_tab_count == 0) && !font) {
    resolved_tabs = DEFAULT_TABS_EN;
    resolved_tab_count = 4;
  } else if (resolved_tabs == NULL || resolved_tab_count == 0) {
    resolved_tabs = DEFAULT_TABS_KO;
    resolved_tab_count = 4;
  }

  lv_obj_t *nav_bar = lv_obj_create(parent);
  lv_obj_set_size(nav_bar, lv_pct(100), resolved_style->nav_height);
  lv_obj_align(nav_bar, LV_ALIGN_BOTTOM_MID, 0, 0);
  lv_obj_set_style_radius(nav_bar, resolved_style->nav_radius, 0);
  lv_obj_set_style_pad_all(nav_bar, resolved_style->nav_padding, 0);
  lv_obj_set_style_border_width(nav_bar, 0, 0);
  lv_obj_set_style_bg_color(nav_bar, lv_color_hex(resolved_style->nav_bg_color),
                            0);
  lv_obj_set_layout(nav_bar, LV_LAYOUT_FLEX);
  lv_obj_set_flex_flow(nav_bar, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(nav_bar, resolved_style->flex_main_align,
                        resolved_style->flex_cross_align,
                        resolved_style->flex_track_align);

  for (uint32_t i = 0; i < resolved_tab_count; i++) {
    lv_obj_t *button = lv_button_create(nav_bar);
    lv_obj_set_size(button, resolved_style->button_width,
                    resolved_style->button_height);
    lv_obj_set_style_bg_color(button, lv_color_hex(resolved_style->button_bg_color),
                              0);
    lv_obj_set_style_bg_color(
        button, lv_color_hex(resolved_style->button_pressed_bg_color),
        LV_STATE_PRESSED);
    lv_obj_set_style_border_width(button, 0, 0);
    lv_obj_set_style_radius(button, resolved_style->button_radius, 0);
    lv_obj_set_user_data(button, content_label);

    lv_obj_t *button_label = lv_label_create(button);
    lv_label_set_text(button_label, resolved_tabs[i]);
    if (font) {
      lv_obj_set_style_text_font(button_label, font, 0);
    }
    lv_obj_center(button_label);

    lv_obj_add_event_cb(button, nav_button_event_cb, LV_EVENT_CLICKED,
                        (void *)resolved_tabs[i]);
  }

  return nav_bar;
}

lv_obj_t *create_bottom_nav_bar_with_callback(lv_obj_t *parent,
                                              lv_obj_t *content_label,
                                              const lv_font_t *font,
                                              nav_tab_changed_cb_t on_tab_changed,
                                              void *user_data) {
  nav_bar_style_t style = NAV_BAR_STYLE_DEFAULT;
  if (!font) {
    style.tabs = DEFAULT_TABS_EN;
  }

  const char **resolved_tabs = style.tabs;
  uint32_t resolved_tab_count = style.tab_count;
  lv_obj_t *nav_bar =
      create_bottom_nav_bar_with_style(parent, content_label, font, &style);

  for (uint32_t i = 0; i < resolved_tab_count; i++) {
    lv_obj_t *button = lv_obj_get_child(nav_bar, i);
    if (!button) {
      continue;
    }

    nav_button_ctx_t *ctx = malloc(sizeof(*ctx));
    if (!ctx) {
      continue;
    }
    ctx->content_label = content_label;
    ctx->on_tab_changed = on_tab_changed;
    ctx->user_data = user_data;
    ctx->tab_index = i;
    ctx->tab_name = resolved_tabs[i];

    lv_obj_remove_event_cb(button, nav_button_event_cb);
    lv_obj_add_event_cb(button, nav_button_event_cb_with_ctx, LV_EVENT_CLICKED,
                        ctx);
  }

  return nav_bar;
}

lv_obj_t *create_bottom_nav_bar(lv_obj_t *parent, lv_obj_t *content_label,
                                const lv_font_t *font) {
  return create_bottom_nav_bar_with_callback(parent, content_label, font, NULL,
                                             NULL);
}
