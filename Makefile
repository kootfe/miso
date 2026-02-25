# Compiler / Archiver
CC = gcc
AR = ar

# Flags
CFLAGS = -std=c99 -Wall -Wextra
RELEASE_FLAGS = -O2
DEBUG_FLAGS = -O0 -g

# Library
TARGET = libmiso.a
SRCS_S = $(shell find . -type f -name '*.c')
SRCS = $(filter-out %/debug_*/%, $(SRCS_S))
OBJS = $(SRCS:.c=.o)

# Optional: external libs
LIBLIST = 
LDLIBS = #$(shell pkg-config --libs $(LIBLIST))
CFLAGS += #$(shell pkg-config --cflags $(LIBLIST))

# Phony targets
.PHONY: all release debug clean

all: release

release: CFLAGS += $(RELEASE_FLAGS)
release: $(TARGET)

$(TARGET): $(OBJS)
	$(AR) rcs $@ $^

# Generic object compilation
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# Clean
clean:
	rm -f $(OBJS) $(TARGET) $(DEBUG_SERVER) $(DEBUG_CLIENT) $(DEBUG_SERVER_OBJS) $(DEBUG_CLIENT_OBJS)

