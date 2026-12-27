#include "configs.h"
#include "pcg.h"
#include "text.h"
#include "utils.h"

#include "raylib/raylib.h"
#include "raylib/raymath.h"

#include <math.h>
#include <stdio.h>
#include <time.h>

static const unsigned char tick_sound_data[] = {
#embed "../assets/ding.mp3"
};

static const Color colors[] = {
    DARKPURPLE, VIOLET,    YELLOW,    BROWN,    GOLD,  SKYBLUE, BLUE,
    DARKBROWN,  DARKGREEN, PURPLE,    DARKGRAY, PINK,  RED,     LIME,
    BEIGE,      GRAY,      LIGHTGRAY, DARKBLUE, GREEN, ORANGE,  MAROON,
};

static const unsigned colors_count = ARR_SIZE(colors);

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

// Does not take into account alpha
static float get_color_luma(Color c) {
  return c.r * 0.3f + c.g * 0.59f + c.b * 0.11f;
}

// Returns a color that would be readable on bg
static Color get_text_color_for_bg(Color bg) {
  return get_color_luma(bg) > 138 ? BLACK : WHITE;
}

// Reverse the direction for strings with RTL characters so the appear correctly
// in UI
static void fix_rtl_strings(char **strings, unsigned strings_count) {
  for (unsigned str_idx = 0; str_idx < strings_count; str_idx++) {
    char *str = strings[str_idx];
    int codepoint_size = 0;
    int codepoint = GetCodepointNext(str, &codepoint_size);
    // If the first codepoint is in RTL range, reverse the whole string. We
    // don't handle mixed RTL, it's too complex and rether pointless for the
    // scope of this program.
    // NOTE: We only support Hebrew RTL, we don't need anything else right now.
    if ((codepoint >= 0x0590 && codepoint <= 0x05FF) ||
        (codepoint >= 0xFB1D && codepoint <= 0xFB4F)) {
      reverse_string(str);
    }
  }
}

int main(int argc, char **argv) {
  conf = parse_args(argc, argv);

  if (conf.names_count < 1) {
    fprintf(stderr, "At least one name is required.\n");
    usage();
    return 1;
  }

  // init and set constants
  SetTraceLogLevel(LOG_WARNING);

  pcg32_random_t rng;
  pcg32_srandom_r(&rng, time(NULL) ^ (intptr_t)&printf,
                  ~time(NULL) ^ (intptr_t)&pcg32_random_r);

  const double angle_fraction = 360.0f / conf.names_count;

  const float traingle_width = 20;
  const float traingle_height = 20;

  fix_rtl_strings(conf.names, conf.names_count);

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
      char *text = conf.names[i];
      // TODO save the names length somewhere
      const int font_size =
          get_font_size_for_rect(text, radius, radius / conf.names_count);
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
      const int w_font_size = get_font_size_for_rect(
          winner_name, winner_rect.width, winner_rect.height);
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
