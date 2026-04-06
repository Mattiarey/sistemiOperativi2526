# == DIRECTORIES ==
SRC_DIR    := src
TEST_DIR   := test
BUILD_DIR  := build
BIN_DIR    := bin
INCLUDE_DIR := -Iinclude 

#  == FLAGS ==
CC         := gcc
CFLAGS     := -g -Wall -Wextra -Wvla -Wpedantic -Wconversion -O0 -I$(SRC_DIR) -D_GNU_SOURCE

# === Liste dei file sorgente ===
SRCS := $(wildcard $(SRC_DIR)/*.c)


# === File oggetto ===
OBJS := $(SRCS:$(SRC_DIR)/%.c=$(BUILD_DIR)/src/%.o)

# aggiungere a questo gli altri main possibili
OBJS_SRC_NO_MAIN := $(filter-out $(BUILD_DIR)/src/resp_mensa.o, $(OBJS))

# servono almeno due 'endpoint', quindi almeno due main diversi
all: $(BIN_DIR)/responsabile_mensa


# === Compilazione ===

# Compilazione oggetti SRC
$(BUILD_DIR)/src/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(INCLUDE_DIR) -c $< -o $@


# === Linking ===

# programma principale
$(BIN_DIR)/responsabile_mensa: $(OBJS)
	@mkdir -p $(BIN_DIR)
	$(CC) $(OBJS) -o $@ 


clean:
	rm -rf $(BUILD_DIR)/* $(BIN_DIR)/*

.PHONY: all clean 