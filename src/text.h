#ifndef TEXT_H
#define TEXT_H
#include "raylib/raylib.h"

int *code_points_from_unicode_str_arr(char **str_arr, unsigned arr_size,
                                      int *result_count);
Font load_font_for_words(int word_count, char **words, int font_size);
int get_best_font_size(unsigned base_font_size, unsigned text_length,
                       float width);
Font get_font(int font_size);
void reverse_string(char **strings, unsigned str_count);
#endif
