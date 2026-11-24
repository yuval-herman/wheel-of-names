clang-20 \
  -std=gnu23 \
  -Wstrict-prototypes -Wall -Wextra \
  -DREVERSE_NAMES \
  -o wheelofnames \
  main.c \
  ./raylib/libraylib.a \
  -lm -lX11 \
  -g -O0 -fsanitize=undefined,address
