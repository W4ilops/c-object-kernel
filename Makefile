CC ?= cc
CFLAGS ?= -std=c11 -Wall -Wextra -Werror -pedantic
CPPFLAGS += -Isrc

SRC = src/object.c src/memory_object.c src/runtime.c
TEST_BIN = tests/object_kernel_test

.PHONY: test clean

test: $(TEST_BIN)
	@./$(TEST_BIN)

$(TEST_BIN): $(SRC) tests/test.c src/object.h
	$(CC) $(CPPFLAGS) $(CFLAGS) -o $(TEST_BIN) $(SRC) tests/test.c

clean:
	rm -f $(TEST_BIN)
