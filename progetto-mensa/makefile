# L'idea alla base di questo makefile è che tutti i file dentro src vengono compilati assieme e poi
# vengono esclusi i vari main e usati per fare il linking come delle specie di "endpoint"


# == DIRECTORIES ==
SRC_DIR    := src
TEST_DIR   := test
BUILD_DIR  := build
BIN_DIR    := bin
INCLUDE_DIR := -Iinclude 

#  == FLAGS ==
CC         := gcc
CFLAGS     := -g -Wall -Wextra -Werror -Wvla -Wpedantic -Wconversion -O0 -I$(SRC_DIR) -D_GNU_SOURCE # -fsanitize=address

# === Liste dei file sorgente ===
SRCS := $(wildcard $(SRC_DIR)/*.c)


# === File oggetto ===
OBJS := $(SRCS:$(SRC_DIR)/%.c=$(BUILD_DIR)/src/%.o)

EXCLUDE := $(BUILD_DIR)/src/resp_mensa.o $(BUILD_DIR)/src/operatore.o $(BUILD_DIR)/src/utente.o $(BUILD_DIR)/src/communication_disorder.o $(BUILD_DIR)/src/nuovi_utenti.o

OBJS_SRC_NO_MAIN := $(filter-out $(EXCLUDE), $(OBJS))


all: $(BIN_DIR)/responsabile_mensa $(BIN_DIR)/operatore $(BIN_DIR)/utente $(BIN_DIR)/communication_disorder $(BIN_DIR)/nuovi_utenti


# === Compilazione ===

# Compilazione oggetti SRC
$(BUILD_DIR)/src/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(INCLUDE_DIR) -c $< -o $@


# === Linking ===

# responsabile mensa
$(BIN_DIR)/responsabile_mensa: $(BUILD_DIR)/src/resp_mensa.o $(OBJS_SRC_NO_MAIN)
	@mkdir -p $(BIN_DIR)
	$(CC) -o $@ $^

# operatore
$(BIN_DIR)/operatore: $(BUILD_DIR)/src/operatore.o $(OBJS_SRC_NO_MAIN)
	@mkdir -p $(BIN_DIR)
	$(CC) -o $@ $^

# utente
$(BIN_DIR)/utente: $(BUILD_DIR)/src/utente.o $(OBJS_SRC_NO_MAIN)
	@mkdir -p $(BIN_DIR)
	$(CC) -o $@ $^

# communication_disorder
$(BIN_DIR)/communication_disorder: $(BUILD_DIR)/src/communication_disorder.o $(OBJS_SRC_NO_MAIN)
	@mkdir -p $(BIN_DIR)
	$(CC) -o $@ $^

# nuovi_utenti
$(BIN_DIR)/nuovi_utenti: $(BUILD_DIR)/src/nuovi_utenti.o $(OBJS_SRC_NO_MAIN)
	@mkdir -p $(BIN_DIR)
	$(CC) -o $@ $^


clean:
	rm -rf $(BUILD_DIR)/* $(BIN_DIR)/*

.PHONY: all clean 