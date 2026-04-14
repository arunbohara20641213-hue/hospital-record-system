# Hospital Record System Makefile

CC = gcc
CFLAGS = -Wall -Wextra -g -I./include
LDFLAGS = 

SRC_DIR = src
INC_DIR = include
OBJ_DIR = obj
BIN_DIR = bin
DATA_DIR = data

SRCS = $(SRC_DIR)/main.c $(SRC_DIR)/patient.c $(SRC_DIR)/doctor.c $(SRC_DIR)/appointment.c $(SRC_DIR)/hospital.c
OBJS = $(patsubst $(SRC_DIR)/%.c,$(OBJ_DIR)/%.o,$(SRCS))
TARGET = $(BIN_DIR)/hospital_system

all: directories $(TARGET)

directories:
	mkdir -p $(OBJ_DIR) $(BIN_DIR) $(DATA_DIR)

$(TARGET): $(OBJS)
	$(CC) $(OBJS) -o $(TARGET) $(LDFLAGS)

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -rf $(OBJ_DIR) $(BIN_DIR)

rebuild: clean all

run: all
	./$(TARGET)

.PHONY: all clean rebuild run directories