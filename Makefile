# ft_ping — build system
#
# Targets:
#   all              Build ft_ping (default, release mode)
#   debug            Build with -O0 -g3, ASAN+UBSAN
#   utests           Compile and run unit tests (*.test.c)
#   run [ARGS=...]   Build and run ./ft_ping  e.g. make run ARGS="8.8.8.8"
#   clean            Remove build artefacts for the current mode
#   fclean           Remove all of build/ target/ and the symlink
#   re               fclean + all
#   format           Rewrite all sources in-place with clang-format
#   format-check     Verify formatting (exits non-zero if any file differs)
#
# Variables:
#   MODE=release|debug   Build mode (default: release)
#   V=1                  Verbose — print every compiler/linker command

NAME := ft_ping

CC := cc

CFLAGS_BASE := -std=c11 -Wall -Wextra -Werror -MMD -MP -Iinclude -D_DEFAULT_SOURCE
CFLAGS_RLS := -O2
CFLAGS_DBG := -O0 -g3 -DDEBUG
CFLAGS        := $(CFLAGS_BASE)

LDFLAGS := -lm

SAN_CFLAGS    := -fsanitize=address,undefined -fno-omit-frame-pointer
SAN_LDFLAGS   := -fsanitize=address,undefined

SRC_DIR := src

SYMLINK := $(NAME)

MODE ?= release

TARGET_DIR_BASE  := target
BUILD_DIR_BASE   := build
TARGET_DIR  := $(TARGET_DIR_BASE)/$(MODE)
BUILD_DIR   := $(BUILD_DIR_BASE)/$(MODE)
TARGET      := $(TARGET_DIR)/$(NAME)

ifeq ($(MODE),debug)
  CFLAGS += $(CFLAGS_DBG) $(SAN_CFLAGS)
  LDFLAGS += $(SAN_LDFLAGS)
else
  CFLAGS += $(CFLAGS_RLS)
endif

V ?= 0
ifeq ($(V),0)
  Q := @
else
  Q :=
endif

ALL_SRCS := $(shell find "$(SRC_DIR)" -name '*.c')
FMT_SRCS := $(shell find "$(SRC_DIR)" -name '*.c' -o -name '*.h') \
            $(wildcard include/*.h)
UTESTS_SRCS := $(shell find "$(SRC_DIR)" -name '*.test.c')
SRCS := $(filter-out $(UTESTS_SRCS), $(ALL_SRCS))

OBJS         := $(patsubst $(SRC_DIR)/%.c,$(BUILD_DIR)/%.o,$(SRCS))

DEPS         := $(OBJS:.o=.d)
-include $(DEPS)

.DEFAULT_GOAL := all
.DELETE_ON_ERROR:

$(TARGET): $(OBJS)
	$(Q)mkdir -p $(dir $@)
	$(Q)$(CC) -o $@ $(OBJS) $(LDFLAGS)

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c
	$(Q)mkdir -p $(dir $@)
	$(Q)$(CC) $(CFLAGS) -c $< -o $@

MUNIT_DIR = third_party
MUNIT_SRCS    := $(MUNIT_DIR)/munit.c
MUNIT_OBJS    := $(patsubst $(MUNIT_DIR)/%.c,$(BUILD_DIR)/third_party/%.o,$(MUNIT_SRCS))
TEST_BUILD_DIR := $(BUILD_DIR)/tests
TEST_BINS      := $(patsubst $(SRC_DIR)/%.test.c,$(TEST_BUILD_DIR)/%.test,$(UTESTS_SRCS))
APP_MAIN_SRC   := $(SRC_DIR)/main.c
APP_MAIN_OBJ   := $(patsubst $(SRC_DIR)/%.c,$(BUILD_DIR)/%.o,$(APP_MAIN_SRC))
CORE_OBJS      := $(filter-out $(APP_MAIN_OBJ),$(OBJS))

# Compile third-party without -Werror/-Wextra/-Wall to stay clean
MUNIT_CFLAGS := $(filter-out -Werror -Wextra -Wall,$(CFLAGS)) -w

.PRECIOUS: $(BUILD_DIR)/third_party/%.o
$(BUILD_DIR)/third_party/%.o: $(MUNIT_DIR)/%.c
	$(Q)mkdir -p $(dir $@)
	$(Q)$(CC) $(MUNIT_CFLAGS) -I$(MUNIT_DIR) -c $< -o $@

$(TEST_BUILD_DIR)/%.test: $(SRC_DIR)/%.test.c $(CORE_OBJS) $(MUNIT_OBJS)
	$(Q)mkdir -p $(dir $@)
	$(Q)$(CC) $(CFLAGS) -I$(MUNIT_DIR) $< $(CORE_OBJS) $(MUNIT_OBJS) -o $@ $(LDFLAGS)

utests: $(TEST_BINS)
	@set -e; \
	if [ -z "$(TEST_BINS)" ]; then \
	  echo "No unit tests found (searching for *.test.c under $(SRC_DIR)/)"; \
	else \
	  for t in $(TEST_BINS); do echo "$$t"; $$t; done; \
	fi

test: all
	$(Q)bash tests/integration.sh "$(TARGET)"

symlink: $(TARGET)
	$(Q)ln -sf "$(TARGET)" "$(SYMLINK)"

run: all
	$(Q)./$(SYMLINK) $(ARGS)

all: $(TARGET) symlink

debug:
	$(Q)$(MAKE) MODE=debug V=$(V)

clean:
	$(Q)$(RM) -rf $(BUILD_DIR)

fclean: clean
	$(Q)$(RM) -r $(BUILD_DIR_BASE) $(TARGET_DIR_BASE) $(SYMLINK)

re: fclean all

format:
	$(Q)clang-format -i $(FMT_SRCS)

format-check:
	$(Q)clang-format --dry-run --Werror $(FMT_SRCS)

.PHONY: all debug clean fclean re symlink utests test format format-check
