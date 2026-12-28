#include "configs.h"

#include <errno.h>
#include <getopt.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

Configs conf = {0};

#define short_no_argument ""
#define short_required_argument ":"
#define short_optional_argument "::"

void usage() {
  fprintf(stderr, "\nUsage:\n");
  fprintf(stderr, " wheelofnames [options] [--] [names]\n\n");
  fprintf(stderr, "Options:\n");
#define X(type, long_name, short_name, has_arg, default, description)          \
  fprintf(stderr, " -%c, --%-20s %s\n", *#short_name, #long_name, description);
  ARGS
#undef X
}

static char **remove_empty_string(char **strings, int strings_count,
                                  unsigned *clean_count) {
  char **clean_strings = malloc(sizeof(char *) * strings_count);
  *clean_count = 0;

  for (int i = 0; i < strings_count; i++) {
    unsigned len = strlen(strings[i]);
    if (len) {
      clean_strings[*clean_count] = malloc(len + 1);
      memcpy(clean_strings[*clean_count], strings[i], len + 1);
      (*clean_count)++;
    }
  }

  clean_strings = realloc(clean_strings, sizeof(char *) * *clean_count);
  return clean_strings;
}

// Following
// https://ftp.gnu.org/old-gnu/Manuals/glibc-2.2.3/html_node/libc_516.html
Configs parse_args(int argc, char **argv) {
  // Fill the conf struct with default values
  Configs conf = {
#define X(type, long_name, short_name, has_arg, default, description)          \
  .long_name = default,
      ARGS
#undef X
  };

  static struct option long_options[] = {
#define X(type, long_name, short_name, has_arg, default, description)          \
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

    // Here we use the X-MACRO to get the shortopts string `getopt_long` uses
#define X(type, long_name, short_name, has_arg, default, description)          \
  #short_name short_##has_arg
    int c = getopt_long(argc, argv, ARGS, long_options, &option_index);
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
          max_speed <= 0 || max_speed > UINT_MAX) {
        fprintf(stderr, "Invalid integer for --max_speed: '%s'\n", optarg);
        exit(1);
      }

      conf.max_speed = max_speed;
      break;

    case 't':
      long spin_time = strtol(optarg, &endptr, 10);

      if (errno == ERANGE || *endptr != '\0' || endptr == optarg ||
          spin_time <= 0 || spin_time > UINT_MAX) {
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

  conf.names =
      remove_empty_string(argv + optind, argc - optind, &conf.names_count);

  return conf;
}
