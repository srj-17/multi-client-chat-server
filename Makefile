CC      := gcc
CFLAGS  := -Wall -Wextra -g
LDFLAGS :=

BUILD_DIR := build
SRCS      := server.c client.c helper.c
OBJS      := $(SRCS:%.c=$(BUILD_DIR)/%.o)
BINS      := $(BUILD_DIR)/server $(BUILD_DIR)/client

.DEFAULT_GOAL := all

.PHONY: all clean

all: $(BINS)

$(BUILD_DIR)/server: $(BUILD_DIR)/server.o $(BUILD_DIR)/helper.o
	$(CC) $(LDFLAGS) -o $@ $^

$(BUILD_DIR)/client: $(BUILD_DIR)/client.o $(BUILD_DIR)/helper.o
	$(CC) $(LDFLAGS) -o $@ $^

$(BUILD_DIR)/%.o: %.c helper.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c -o $@ $<

$(BUILD_DIR):
	mkdir -p $@

clean:
	rm -rf $(BUILD_DIR)
