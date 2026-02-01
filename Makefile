CC = gcc
AR = ar

CFLAGS = -std=c99 -Wall -Wextra
RELEASE_FLAGS = -O2
DEBUG_FLAGS = -O0 -g

TARGET = libmiso.a
SRCS = miso.c
OBJS = $(SRCS:.c=.o)

DEBUG_SERVER = debug_server
DEBUG_CLIENT = debug_client


DEBUG_SERVER_SRCS = debug_server.c
DEBUG_CLIENT_SRCS = debug_client.c

DEBUG_SERVER_OBJS = $(DEBUG_SERVER_SRCS:.c=.o)
DEBUG_CLIENT_OBJS = $(DEBUG_CLIENT_SRCS:.c=.o)
DEBUG_CLIENT_OBJS += $(OBJS)
DEBUG_SERVER_OBJS += $(OBJS)
	
LIBLIST = 
# remove when you need libs!
LDLIBS = #$(shell pkg-config --libs $(LIBLIST))
CFLAGS += #$(shell pkg-config --cflags $(LIBLIST))

.PHONY: all release debug clean

all: release

release: CFLAGS += $(RELEASE_FLAGS)
release: $(TARGET)

debug: CFLAGS += $(DEBUG_FLAGS)
debug: clean $(DEBUG_SERVER) $(DEBUG_CLIENT)

$(TARGET): $(OBJS)
	$(AR) rcs $@ $^

$(DEBUG_SERVER): $(DEBUG_SERVER_OBJS) $(TARGET)
	$(CC) $(CFLAGS) $^ -o $@

$(DEBUG_CLIENT): $(DEBUG_CLIENT_OBJS) $(TARGET)
	$(CC) $(CFLAGS) $^ -o $@

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET) $(DEBUG_SERVER) $(DEBUG_CLIENT) $(DEBUG_CLIENT_OBJS) $(DEBUG_SERVER_OBJS)

