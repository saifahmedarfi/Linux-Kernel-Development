# SPDX-License-Identifier: GPL-2.0
#
# Makefile for the KernelSnake user-space ncurses client.

CC      ?= gcc
CFLAGS  ?= -Wall -Wextra -O2 -std=gnu11
LDLIBS  := -lncurses

TARGET  := snake_client
SRCS    := snake_client.c

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(SRCS)
	$(CC) $(CFLAGS) -o $(TARGET) $(SRCS) $(LDLIBS)

clean:
	rm -f $(TARGET)
