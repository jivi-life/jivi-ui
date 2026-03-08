#include "font_loader.h"
#include "log.h"

#include <src/libs/tiny_ttf/lv_tiny_ttf.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

static const char *LOG_TAG = "font_loader";

static uint8_t *read_file_bytes(const char *path, size_t *size_out) {
  FILE *fp = fopen(path, "rb");
  if (!fp) {
    LOG_DEBUG(LOG_TAG, "Font file open failed: %s", path ? path : "-");
    return NULL;
  }

  if (fseek(fp, 0, SEEK_END) != 0) {
    fclose(fp);
    LOG_WARN(LOG_TAG, "fseek(SEEK_END) failed: %s", path);
    return NULL;
  }

  long file_size = ftell(fp);
  if (file_size <= 0 || fseek(fp, 0, SEEK_SET) != 0) {
    fclose(fp);
    LOG_WARN(LOG_TAG, "Invalid font file size or seek failed: %s", path);
    return NULL;
  }

  uint8_t *data = (uint8_t *)malloc((size_t)file_size);
  if (!data) {
    fclose(fp);
    LOG_ERROR(LOG_TAG, "Failed to allocate %ld bytes for font: %s", file_size, path);
    return NULL;
  }

  size_t read_size = fread(data, 1, (size_t)file_size, fp);
  fclose(fp);
  if (read_size != (size_t)file_size) {
    free(data);
    LOG_WARN(LOG_TAG, "Failed to read full font file: %s", path);
    return NULL;
  }

  *size_out = (size_t)file_size;
  return data;
}

static bool font_has_codepoint(const lv_font_t *font, uint32_t codepoint) {
  lv_font_glyph_dsc_t dsc;
  return lv_font_get_glyph_dsc(font, &dsc, codepoint, 0);
}

lv_font_t *load_korean_font(const char **loaded_path) {
  static uint8_t *font_data = NULL;
  const char *font_candidates[] = {
      "resource/NanumSquareR.ttf",
      "./resource/NanumSquareR.ttf",
  };
  const size_t font_candidates_count =
      sizeof(font_candidates) / sizeof(font_candidates[0]);

  if (loaded_path) {
    *loaded_path = NULL;
  }

  for (size_t i = 0; i < font_candidates_count; i++) {
    LOG_DEBUG(LOG_TAG, "Trying font candidate: %s", font_candidates[i]);
    size_t font_data_size = 0;
    uint8_t *candidate_data = read_file_bytes(font_candidates[i], &font_data_size);
    if (!candidate_data) {
      continue;
    }

    lv_font_t *candidate_font = lv_tiny_ttf_create_data(candidate_data, font_data_size, 24);
    if (!candidate_font) {
      LOG_WARN(LOG_TAG, "Failed to parse TTF font: %s", font_candidates[i]);
      free(candidate_data);
      continue;
    }

    if (font_has_codepoint(candidate_font, 0xD648)) {
      font_data = candidate_data;
      if (loaded_path) {
        *loaded_path = font_candidates[i];
      }
      LOG_INFO(LOG_TAG, "Loaded Korean font: %s", font_candidates[i]);
      return candidate_font;
    }

    LOG_WARN(LOG_TAG, "Font missing required Korean glyph: %s",
             font_candidates[i]);
    lv_tiny_ttf_destroy(candidate_font);
    free(candidate_data);
  }

  LOG_ERROR(LOG_TAG, "No Korean-capable font could be loaded");
  return NULL;
}
