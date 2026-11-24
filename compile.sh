clang-20 \
  -std=gnu23 \
  -Werror -Wstrict-prototypes -Wall -Wextra -Wmissing-prototypes \
  -DREVERSE_NAMES \
  -o wheelofnames \
  src/main.c \
  src/raylib/libraylib.a \
  -lm -lX11 \
  # -g -O0 -fsanitize=undefined,address
