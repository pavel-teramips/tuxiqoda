CC     ?= gcc
CFLAGS = $(shell pkg-config --cflags gtk4) \
         -I3rdparty/header-only \
         -O2 -Wall -Wextra
LIBS   = $(shell pkg-config --libs gtk4) -lm -lpthread -ldl

TARGET = tuxiqoda
SRC    = src/main.c

SQLITE_VERSION = 3460100
SQLITE_YEAR    = 2024
SQLITE_DIR     = 3rdparty/header-only/sqlite3
SQLITE_URL     = https://www.sqlite.org/$(SQLITE_YEAR)/sqlite-amalgamation-$(SQLITE_VERSION).zip

# SQLite is not our code: built apart, without warnings (-w).
SQLITE_CFLAGS  = -O2 -w -DSQLITE_ENABLE_FTS5 -DSQLITE_THREADSAFE=0 -DSQLITE_DEFAULT_MEMSTATUS=0

all: $(TARGET)

$(TARGET): $(SQLITE_DIR)/sqlite3.o $(SRC)
	$(CC) $(CFLAGS) $(SRC) $(SQLITE_DIR)/sqlite3.o -o $(TARGET) $(LIBS)

$(SQLITE_DIR)/sqlite3.o: $(SQLITE_DIR)/sqlite3.c
	$(CC) $(SQLITE_CFLAGS) -c $< -o $@

$(SQLITE_DIR)/sqlite3.c:
	mkdir -p $(SQLITE_DIR)
	curl -L $(SQLITE_URL) -o /tmp/sqlite-amalgamation.zip
	python3 -m zipfile -e /tmp/sqlite-amalgamation.zip /tmp/sqlite-amalgamation
	mv /tmp/sqlite-amalgamation/*/sqlite3.h /tmp/sqlite-amalgamation/*/sqlite3.c $(SQLITE_DIR)
	rm -r /tmp/sqlite-amalgamation.zip /tmp/sqlite-amalgamation

clean:
	rm -f $(TARGET) $(SQLITE_DIR)/sqlite3.o

install: $(TARGET)
	install -Dm755 $(TARGET) $(HOME)/.local/bin/$(TARGET)

db:
	python3 generate_db.py
