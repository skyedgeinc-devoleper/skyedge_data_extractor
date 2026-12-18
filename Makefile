CC ?= gcc
PKG_CONFIG ?= pkg-config
override TARGET = sk-data-ext
BUILD_DIR ?= build
CPPFLAGS += -Iinclude
CFLAGS ?= -O2 -std=c11 -Wall -Wextra -Wpedantic
GTK_CFLAGS := $(shell $(PKG_CONFIG) --cflags gtk+-3.0)
GTK_LIBS := $(shell $(PKG_CONFIG) --libs gtk+-3.0)
ARCHIVE_CFLAGS := $(shell $(PKG_CONFIG) --cflags libarchive)
ARCHIVE_LIBS := $(shell $(PKG_CONFIG) --libs libarchive)
ZLIB_LIBS := -lz
SOURCES := src/main.c src/extract.c src/extractors.c
OBJECTS := $(SOURCES:src/%.c=$(BUILD_DIR)/%.o)

.PHONY: all clean check
all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CC) $(OBJECTS) -o $@ $(GTK_LIBS) $(ARCHIVE_LIBS) $(ZLIB_LIBS)

$(BUILD_DIR)/%.o: src/%.c include/app.h include/extractors.h
	mkdir -p $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(GTK_CFLAGS) $(ARCHIVE_CFLAGS) -c $< -o $@

check:
	$(CC) $(CPPFLAGS) $(CFLAGS) $(GTK_CFLAGS) $(ARCHIVE_CFLAGS) -fsyntax-only $(SOURCES)

clean:
	rm -rf $(BUILD_DIR) $(TARGET) $(TARGET).exe
