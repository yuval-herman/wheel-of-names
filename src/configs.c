#include <errno.h>
#include <getopt.h>
#include <stdio.h>
#include <stdlib.h>

#define FPS 60

typedef struct {
  bool help;
  unsigned max_speed;
  unsigned spin_time;
  char **names;
  unsigned names_count;
} Configs;

static Configs conf = {0};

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
static Configs parse_args(int argc, char **argv) {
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

  return conf;
}
