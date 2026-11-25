#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "raylib/raylib.h"

static const unsigned char arimo_font_data[] = {
#embed "../assets/Arimo-VariableFont_wght.ttf"
};

static int *code_points_from_unicode_str_arr(char **str_arr, unsigned arr_size,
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
  merged_string = malloc(merged_string_length);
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

static Font load_font_for_words(int word_count, char **words, int font_size) {
  int codepointCount = 0;
  int *codepointsNoDups =
      code_points_from_unicode_str_arr(words, word_count, &codepointCount);

  // Load font containing all the provided codepoint glyphs
  // A texture font atlas is automatically generated
  Font font =
      LoadFontFromMemory(".ttf", arimo_font_data, ARR_SIZE(arimo_font_data),
                         font_size, codepointsNoDups, codepointCount);

  free(codepointsNoDups);

  // Set bilinear scale filter for better font scaling
  SetTextureFilter(font.texture, TEXTURE_FILTER_BILINEAR);

  return font;
}

Font *fonts = NULL;
unsigned fonts_count = 0;

// calculate the maximum font size for a given text length and container width
static int get_best_font_size(unsigned base_font_size, unsigned text_length,
                              float width) {
  // Not actuall character width, just a random number that works in place of
  // actually checking the width for every font which would be costly.
  const int character_width = 12;
  return width / (character_width * text_length) * base_font_size;
}

static Font get_font(int font_size) {
  for (unsigned i = 0; i < fonts_count; i++) {
    if (fonts[i].baseSize == font_size)
      return fonts[i];
  }

  fonts = realloc(fonts, sizeof *fonts * (fonts_count + 1));

  fonts[fonts_count] =
      load_font_for_words(conf.names_count, conf.names, font_size);

  return fonts[fonts_count++];
}

static void reverse_string(char **strings, unsigned str_count) {
  for (unsigned i = 0; i < str_count; i++) {
    int len;
    int *name_codepoints = LoadCodepoints(strings[i], &len);

    for (int c_idx = 0; c_idx < len / 2; c_idx++) {
      const int temp = name_codepoints[c_idx];
      name_codepoints[c_idx] = name_codepoints[len - 1 - c_idx];
      name_codepoints[len - 1 - c_idx] = temp;
    }
    char *name_utf = LoadUTF8(name_codepoints, len);

    memcpy(strings[i], name_utf, strlen(name_utf));

    free(name_codepoints);
    free(name_utf);
  }
}
