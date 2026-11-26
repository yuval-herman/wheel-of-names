#ifndef CONFIG_H
#define CONFIG_H

#define FPS 60

// X-macro for args, defines X as (long_name, short_name, has_arg, default,
// description)
#define ARGS                                                                   \
  X(help, h, no_argument, false, "Show help")                                  \
  X(max_speed, m, required_argument, 15, "Max speed the wheel reaches")        \
  X(spin_time, t, required_argument, 10,                                       \
    "Time in seconds the wheel will spin before stopping")

typedef struct {
  bool help;
  unsigned max_speed;
  unsigned spin_time;
  char **names;
  unsigned names_count;
} Configs;

extern Configs conf;

Configs parse_args(int argc, char **argv);
void usage();
#endif
