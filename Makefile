CC ?= clang
CFLAGS ?= -Wall -Wextra -O2
LDFLAGS ?= -lcurl

TARGET = my_crawler
SRC = source/main.c source/network.c source/parser.c source/process.c source/cJSON.c

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) $(SRC) $(LDFLAGS) -o $(TARGET)

clean:
	rm -f $(TARGET)
