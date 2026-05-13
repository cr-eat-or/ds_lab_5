CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -Iinclude
# Отладка: make DEBUG=1 all   (или: make DEBUG=1)
ifeq ($(DEBUG),1)
CFLAGS += -g -O0
endif
LDFLAGS =
BUILD = build

# Общие модули для всех целей (компиляция и линковка за один вызов gcc).
SRCS = \
	src/bs_tree_common.c \
	src/tree_stats.c \
	src/avl_tree.c \
	src/rb_tree.c

.PHONY: all clean bs_tree_test text_censor unit_tests tests

all: $(BUILD)/bs_tree_test $(BUILD)/text_censor $(BUILD)/unit_tests

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/bs_tree_test: apps/bs_tree_test.c $(SRCS) | $(BUILD)
	$(CC) $(CFLAGS) -o $@ apps/bs_tree_test.c $(SRCS) $(LDFLAGS)

$(BUILD)/text_censor: apps/text_censor.c $(SRCS) | $(BUILD)
	$(CC) $(CFLAGS) -o $@ apps/text_censor.c $(SRCS) $(LDFLAGS)

$(BUILD)/unit_tests: \
		tests/test_main.c \
		tests/test_avl_basic.c \
		tests/test_rb_basic.c \
		$(SRCS) | $(BUILD)
	$(CC) $(CFLAGS) -o $@ \
		tests/test_main.c \
		tests/test_avl_basic.c \
		tests/test_rb_basic.c \
		$(SRCS) $(LDFLAGS)

bs_tree_test: $(BUILD)/bs_tree_test
text_censor: $(BUILD)/text_censor
unit_tests: $(BUILD)/unit_tests
tests: unit_tests

clean:
	rm -f $(BUILD)/bs_tree_test $(BUILD)/text_censor $(BUILD)/unit_tests
	rm -f $(BUILD)/bs_tree_test.exe $(BUILD)/text_censor.exe $(BUILD)/unit_tests.exe
