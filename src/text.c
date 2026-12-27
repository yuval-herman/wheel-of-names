#include "text.h"
#include "configs.h"
#include "utils.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define BASE_FONT_SIZE 10

static const unsigned char arimo_font_data[] = {
#embed "../assets/Arimo-VariableFont_wght.ttf"
};

int *code_points_from_unicode_str_arr(char **str_arr, unsigned arr_size,
                                      int *result_count) {
  if (arr_size == 0 || !str_arr) {
    fprintf(stderr,
            "attempt to load codepoints for zero length string array\n");
    return 0;
  }

  char *merged_string;
  unsigned merged_string_length = 0;
  for (unsigned arr_idx = 0; arr_idx < arr_size; arr_idx++) {
    merged_string_length += strlen(str_arr[arr_idx]);
  }
  merged_string = malloc(merged_string_length + 1);
  merged_string[merged_string_length] = '\0';
  unsigned m_idx = 0;
  for (unsigned arr_idx = 0; arr_idx < arr_size; arr_idx++) {
    const unsigned str_len = strlen(str_arr[arr_idx]);
    for (unsigned i = 0; i < str_len; i++) {
      merged_string[m_idx++] = str_arr[arr_idx][i];
    }
  }

  int codepointCount = 0;
  int *codepoints = LoadCodepoints(merged_string, &codepointCount);
  free(merged_string);

  int codepointsNoDupsCount = codepointCount;
  int *codepointsNoDups = calloc(codepointCount, sizeof(int));
  memcpy(codepointsNoDups, codepoints, codepointCount * sizeof(int));

  // TODO: I'd like to solve this with a hashmap, bitset, or any other type of
  // set at some point. But it's fast enough right now.
  // Remove duplicates
  for (int i = 0; i < codepointsNoDupsCount; i++) {
    for (int j = i + 1; j < codepointsNoDupsCount; j++) {
      if (codepointsNoDups[i] == codepointsNoDups[j]) {
        for (int k = j; k < codepointsNoDupsCount - 1; k++)
          codepointsNoDups[k] = codepointsNoDups[k + 1];

        codepointsNoDupsCount--;
        j--;
      }
    }
  }

  *result_count = codepointsNoDupsCount;

  // resize to free unneeded memory
  codepointsNoDups =
      realloc(codepointsNoDups, codepointsNoDupsCount * sizeof(int));
  return codepointsNoDups;
}

Font load_font_for_words(int word_count, char **words, int font_size) {
  int codepointCount = 0;
  int *codepointsNoDups =
      code_points_from_unicode_str_arr(words, word_count, &codepointCount);

  // Load font containing all the provided codepoint glyphs
  // A texture font atlas is automatically generated
  Font font =
      LoadFontFromMemory(".ttf", arimo_font_data, ARR_SIZE(arimo_font_data),
                         font_size, codepointsNoDups, codepointCount);

  // Set bilinear scale filter for better font scaling
  SetTextureFilter(font.texture, TEXTURE_FILTER_BILINEAR);

  free(codepointsNoDups);
  return font;
}

Font *fonts = NULL;
unsigned fonts_count = 0;

int get_font_size_for_rect(char *text, float width, float height) {
  Font font = get_font(BASE_FONT_SIZE);
  Vector2 measurements = MeasureTextEx(font, text, BASE_FONT_SIZE, 1);
  measurements.x /= BASE_FONT_SIZE;
  measurements.y /= BASE_FONT_SIZE;
  // Suggestion based on width
  float width_font = width / measurements.x;
  float height_font = height / measurements.y;
  return width_font < height_font ? width_font : height_font;
}

Font get_font(int font_size) {
  for (unsigned i = 0; i < fonts_count; i++) {
    if (fonts[i].baseSize == font_size)
      return fonts[i];
  }

  fonts = realloc(fonts, sizeof *fonts * (fonts_count + 1));

  fonts[fonts_count] =
      load_font_for_words(conf.names_count, conf.names, font_size);

  return fonts[fonts_count++];
}

void reverse_string(char *string) {
  int len;
  int *name_codepoints = LoadCodepoints(string, &len);

  for (int c_idx = 0; c_idx < len / 2; c_idx++) {
    const int temp = name_codepoints[c_idx];
    name_codepoints[c_idx] = name_codepoints[len - 1 - c_idx];
    name_codepoints[len - 1 - c_idx] = temp;
  }
  char *name_utf = LoadUTF8(name_codepoints, len);

  memcpy(string, name_utf, strlen(name_utf));

  UnloadCodepoints(name_codepoints);
  free(name_utf);
}
