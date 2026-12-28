#ifndef CONFIG_H
#define CONFIG_H

#define FPS 60u

// X-macro for args, defines X as (type, long_name, short_name, has_arg,
// default, description)
#define ARGS                                                                   \
  X(bool, help, h, no_argument, false, "Show help")                            \
  X(unsigned, max_speed, m, required_argument, 15,                             \
    "Max speed the wheel reaches")                                             \
  X(unsigned, spin_time, t, required_argument, 10,                             \
    "Time in seconds the wheel will spin before stopping")

typedef struct {
#define X(type, long_name, short_name, has_arg, default, description)          \
  type long_name;
  ARGS
#undef X

  char **names;
  unsigned names_count;
} Configs;

extern Configs conf;

Configs parse_args(int argc, char **argv);
void usage();
#endif
