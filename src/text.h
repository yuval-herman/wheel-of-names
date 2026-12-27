#ifndef TEXT_H
#define TEXT_H
#include "raylib/raylib.h"

int *code_points_from_unicode_str_arr(char **str_arr, unsigned arr_size,
                                      int *result_count);
Font load_font_for_words(int word_count, char **words, int font_size);
// Calculate the optimal font size so the given text will fill the rectangle
int get_font_size_for_rect(char *text, float width,float height);
Font get_font(int font_size);
// Reverse the order for a utf-8 encoded string
void reverse_string(char *string);
#endif
