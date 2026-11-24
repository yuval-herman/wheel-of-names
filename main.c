#include "raylib/raylib.h"
#include "raylib/raymath.h"
#include <errno.h>
#include <getopt.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// *Really* minimal PCG32 code / (c) 2014 M.E. O'Neill / pcg-random.org
// Licensed under Apache License 2.0 (NO WARRANTY, etc. see website)

typedef struct {
  uint64_t state;
  uint64_t inc;
} pcg32_random_t;

uint32_t pcg32_random_r(pcg32_random_t *rng) {
  uint64_t oldstate = rng->state;
  // Advance internal state
  rng->state = oldstate * 6364136223846793005ULL + (rng->inc | 1);
  // Calculate output function (XSH RR), uses old state for max ILP
  uint32_t xorshifted = ((oldstate >> 18u) ^ oldstate) >> 27u;
  uint32_t rot = oldstate >> 59u;
  return (xorshifted >> rot) | (xorshifted << ((-rot) & 31));
}

void pcg32_srandom_r(pcg32_random_t *rng, uint64_t initstate,
                     uint64_t initseq) {
  rng->state = 0U;
  rng->inc = (initseq << 1u) | 1u;
  pcg32_random_r(rng);
  rng->state += initstate;
  pcg32_random_r(rng);
}

uint32_t pcg32_boundedrand_r(pcg32_random_t *rng, uint32_t bound) {
  uint32_t threshold = -bound % bound;

  for (;;) {
    uint32_t r = pcg32_random_r(rng);
    if (r >= threshold)
      return r % bound;
  }
}

#define FPS 60
#define ARR_SIZE(arr) (sizeof(arr) / sizeof(*arr))

typedef struct {
  bool help;
  unsigned max_speed;
  unsigned spin_time;
  char **names;
  unsigned names_count;
} Configs;

static const unsigned char arimo_font_data[] = {
#embed "./Arimo-VariableFont_wght.ttf"
};

static const unsigned char tick_sound_data[] = {
#embed "./ding.mp3"
};

static const Color colors[] = {
    LIGHTGRAY, GRAY,   DARKGRAY, YELLOW,     GOLD,      ORANGE,  PINK,
    RED,       MAROON, GREEN,    LIME,       DARKGREEN, SKYBLUE, BLUE,
    DARKBLUE,  PURPLE, VIOLET,   DARKPURPLE, BEIGE,     BROWN,   DARKBROWN,
};

static const unsigned colors_count = ARR_SIZE(colors);

static Configs conf = {0};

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
int get_best_font_size(unsigned base_font_size, unsigned text_length,
                       float width) {
  // Not actuall character width, just a random number that works in place of
  // actually checking the width for every font which would be costly.
  const int character_width = 12;
  return width / (character_width * text_length) * base_font_size;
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

void reverse_string(char **strings, unsigned str_count) {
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

static double get_wheel_speed(unsigned spin_frames, unsigned spin_end_frame,
                              double max_spin_speed) {
  // Use some shorter variable names here so the formula is more readable
  // Max speed the wheel will reach
  const double h = max_spin_speed;
  // The frame at which the wheel shall reach its maximum speed
  const double m = spin_end_frame / 4.0f;
  // The smoothness of transition between speeds (the slope of the function)
  const double k = 5;
  // The frame at which the wheel reaches 0
  const double l = spin_end_frame;
  // The current frame since the wheel started spinning
  const double x = spin_frames;

  return h * pow(x / m, k * m / l) * pow((l - x) / (l - m), k * (l - m) / l);
}

/*
Options I want to support:
-h, --help      - Show help
-m, --max_speed - Max speed the wheel reaches
-t, --spin_time - Time in seconds the wheel will spin before stopping
*/

#define short_no_argument ""
#define short_required_argument ":"
#define short_optional_argument "::"

// X-macro for args, defines X as (long_name, short_name, has_arg, default,
// description)
#define ARGS                                                                   \
  X(help, h, no_argument, false, "Show help")                                  \
  X(max_speed, m, required_argument, 15, "Max speed the wheel reaches")        \
  X(spin_time, t, required_argument, 10,                                       \
    "Time in seconds the wheel will spin before stopping")

static void usage() {
  fprintf(stderr, "\nUsage:\n");
  fprintf(stderr, " wheelofnames [options] [--] [names]\n\n");
  fprintf(stderr, "Options:\n");
#define X(long_name, short_name, has_arg, default, description)                \
  fprintf(stderr, " -%c, --%-20s %s\n", *#short_name, #long_name, description);
  ARGS
#undef X
}

// Following
// https://ftp.gnu.org/old-gnu/Manuals/glibc-2.2.3/html_node/libc_516.html
Configs parse_args(int argc, char **argv) {
  Configs conf = {
#define X(long_name, short_name, has_arg, default, description)                \
  .long_name = default,
      ARGS
#undef X
  };
  int c;

  static struct option long_options[] = {
#define X(long_name, short_name, has_arg, default, description)                \
  {#long_name, has_arg, 0, *#short_name},
      ARGS
#undef X
      {0},
  };

  while (true) {
    char *endptr;
    errno = 0;
    /* getopt_long stores the option index here. */
    int option_index = 0;

#define X(long_name, short_name, has_arg, default, description)                \
  #short_name short_##has_arg
    c = getopt_long(argc, argv, ARGS, long_options, &option_index);
#undef X

    /* Detect the end of the options. */
    if (c == -1)
      break;

    switch (c) {
    case 'h':
      // We never actually return from this function if the user pass the help
      // flag. If another handling is required, changing this behaviour should
      // be trivial.
      usage();
      exit(0);
      break;

    case 'm':
      long max_speed = strtol(optarg, &endptr, 10);

      if (errno == ERANGE || *endptr != '\0' || endptr == optarg ||
          max_speed < 0) {
        fprintf(stderr, "Invalid integer for --max_speed: '%s'\n", optarg);
        exit(1);
      }

      conf.max_speed = max_speed;
      break;

    case 't':
      long spin_time = strtol(optarg, &endptr, 10);

      if (errno == ERANGE || *endptr != '\0' || endptr == optarg ||
          spin_time < 0) {
        fprintf(stderr, "Invalid integer for --spin_time: '%s'\n", optarg);
        exit(1);
      }

      conf.spin_time = spin_time;
      break;

    case '?':
      /* getopt_long already printed an error message. */
      break;

    default:
      fprintf(stderr,
              "%s encountered an unrecoverable error while parsing arguments\n",
              *argv);
      exit(1);
    }
  }

  conf.names = argv + optind;
  conf.names_count = argc - optind;
  printf("non-option ARGV-elements: ");
  for (unsigned i = 0; i < conf.names_count; i++)
    printf("%s ", conf.names[i]);
  putchar('\n');

  return conf;
}

// Does not take into account alpha
float get_color_luma(Color c) { return c.r * 0.3f + c.g * 0.59f + c.b * 0.11f; }

// Returns a color that would be readable on bg
Color get_text_color_for_bg(Color bg) {
  return get_color_luma(bg) > 138 ? BLACK : WHITE;
}

int main(int argc, char **argv) {
  conf = parse_args(argc, argv);

  if (conf.names_count < 1) {
    fprintf(stderr, "At least one name is required.\n");
    usage();
    return 1;
  }

  // init and set constants

  pcg32_random_t rng;
  pcg32_srandom_r(&rng, time(NULL) ^ (intptr_t)&printf,
                  ~time(NULL) ^ (intptr_t)&pcg32_random_r);

  const double angle_fraction = 360.0f / conf.names_count;

  const float traingle_width = 20;
  const float traingle_height = 20;

#ifdef REVERSE_NAMES
  reverse_string(conf.names, conf.names_count);
#endif

  SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT);
  InitWindow(800, 600, "Wheel of names");

  InitAudioDevice();

  Wave wave =
      LoadWaveFromMemory(".mp3", tick_sound_data, ARR_SIZE(tick_sound_data));

  Sound tick_sound = LoadSoundFromWave(wave);

  UnloadWave(wave);

  SetTargetFPS(FPS);

  double wheel_angle = 0;
  bool is_spinning = false;
  unsigned spin_frames = 0;
  char *winner_name = NULL;
  unsigned winner_idx;
  while (!WindowShouldClose()) {
    double spin_speed = 0;
    if (is_spinning) {
      spin_speed =
          get_wheel_speed(spin_frames++, conf.spin_time * FPS, conf.max_speed);
      wheel_angle += spin_speed;

      if (Wrap(wheel_angle + 0.5f * angle_fraction, 0, angle_fraction) <=
          spin_speed)
        PlaySound(tick_sound);

      if (spin_frames >= conf.spin_time * FPS) {
        is_spinning = false;
        wheel_angle = Wrap(wheel_angle, 0, 360);

        winner_idx =
            conf.names_count - (int)roundf(wheel_angle / angle_fraction);
        // In the case where the marker lands on the first half of the first
        // name in the circle, we get 0, so we need to bring it back within the
        // limits.
        if (winner_idx >= conf.names_count)
          winner_idx = 0;
        winner_name = conf.names[winner_idx];
      }
    }

    if (IsKeyPressed(KEY_SPACE)) {
      is_spinning = true;
      spin_frames = 0;
      wheel_angle = pcg32_boundedrand_r(&rng, 360);
      winner_name = NULL;
    }

    BeginDrawing();
    ClearBackground(RAYWHITE);

    const Vector2 screen_center = {GetScreenWidth() / 2.0,
                                   GetScreenHeight() / 2.0};

    const float radius = GetScreenHeight() * 0.5 * 0.8;

    DrawCircleV(screen_center, radius, LIGHTGRAY);

    // i must be an int for later calculation require negative numbers
    for (int i = 0; i < (int)conf.names_count; i++) {
      const char *text = conf.names[i];
      // TODO save the names length somewhere
      const int font_size = get_best_font_size(15, strlen(text), radius);
      Font wheel_name_font = get_font(font_size);
      const Vector2 measurements =
          MeasureTextEx(wheel_name_font, text, font_size, 1);
      const double text_angle = i * angle_fraction + wheel_angle;

      int line_thickness = 1;
      const Color name_color = colors[i % colors_count];
      DrawCircleSector(
          screen_center, radius, (i * 2 - 1) * angle_fraction / 2 + wheel_angle,
          (i * 2 + 1) * angle_fraction / 2 + wheel_angle, 0, name_color);
      DrawCircleSectorLinesEx(screen_center, radius,
                              (i * 2 - 1) * angle_fraction / 2 + wheel_angle,
                              (i * 2 + 1) * angle_fraction / 2 + wheel_angle, 0,
                              line_thickness * 0.5, BLACK);

      DrawTextPro(wheel_name_font, text, screen_center,
                  (Vector2){-(radius - measurements.x) / 2, measurements.y / 2},
                  text_angle, font_size, 1, get_text_color_for_bg(name_color));
    }

    Vector2 point = {(GetScreenWidth() + radius + radius) / 2 - traingle_width,
                     screen_center.y};
    DrawTriangle(
        point,
        (Vector2){point.x + traingle_width, point.y + traingle_height / 2},
        (Vector2){point.x + traingle_width, point.y - traingle_height / 2},
        YELLOW);

    if (winner_name) {
      const Rectangle winner_rect = {
          .width = GetScreenWidth() / 2.0f,
          .height = GetScreenHeight() / 2.0f,
          .x = GetScreenWidth() / 4.0f,
          .y = GetScreenHeight() / 4.0f,
      };

      const Color w_color = colors[winner_idx % colors_count];
      DrawRectangleRounded(winner_rect, 0.25, 0, w_color);
      DrawRectangleRoundedLines(winner_rect, 0.25, 0, BLACK);

      // TODO save the names length somewhere
      const int w_font_size =
          get_best_font_size(35, strlen(winner_name), winner_rect.width);
      Font winner_name_font = get_font(w_font_size);
      Vector2 w_meausrments =
          MeasureTextEx(winner_name_font, winner_name, w_font_size, 1);
      DrawTextEx(
          winner_name_font, winner_name,
          Vector2Subtract(screen_center, Vector2Scale(w_meausrments, 0.5f)),
          w_font_size, 1, get_text_color_for_bg(w_color));
    }
    EndDrawing();
  }

  CloseAudioDevice();
  CloseWindow();
  return 0;
}
