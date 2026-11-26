SRC_DIR := src
BUILD_DIR := build
TARGET := wheelofnames

SRCS := $(wildcard $(SRC_DIR)/*.c)
OBJS := $(SRCS:$(SRC_DIR)/%.c=$(BUILD_DIR)/%.o)
COMP_DB_FRAGS := $(OBJS:.o=.frag)

CC := clang-20
CFLAGS := -std=gnu23 \
          -Werror -Wstrict-prototypes -Wall -Wextra -Wmissing-prototypes \
          -DREVERSE_NAMES \
          -I$(SRC_DIR) \
          -MMD -MP

.PHONY: all clean

all: $(BUILD_DIR)/$(TARGET) compile_commands.json

clean:
	rm -rf $(BUILD_DIR)

# Rule to create the build directory
$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

# Pattern rule for compiling source files
$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@ -MJ $(@:.o=.frag)

# Generate clangd compilation database
compile_commands.json: $(OBJS)
	@echo [ > compile_commands.json
	cat $(COMP_DB_FRAGS) >> compile_commands.json
	@echo ] >> compile_commands.json

# Linking the final executable
$(BUILD_DIR)/$(TARGET): $(OBJS)
	$(CC) $(OBJS) -o $@ src/raylib/libraylib.a -lm -lX11

# Include automatically generated dependency files
-include $(OBJS:.o=.d)
