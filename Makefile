# Hospital Record System Makefile
#
# Targets:
#   all      - build bin/hospital_system(.exe)
#   test     - build and run the test suite (bin/hospital_tests(.exe))
#   asan     - build tests with AddressSanitizer + UBSan
#   run      - build then run the CLI
#   clean    - remove build artifacts
#
# Works with GNU make both on Linux/macOS (sh) and Windows (cmd.exe).

CC       = gcc
CFLAGS   = -std=c99 -Wall -Wextra -Wpedantic -g -Iinclude
LDFLAGS  =

SRC_DIR  = src
OBJ_DIR  = obj
BIN_DIR  = bin
DATA_DIR = data

CORE_SRCS = $(SRC_DIR)/common.c $(SRC_DIR)/util.c $(SRC_DIR)/datetime.c \
            $(SRC_DIR)/ui.c $(SRC_DIR)/idgen.c $(SRC_DIR)/vectors.c \
            $(SRC_DIR)/patient.c $(SRC_DIR)/doctor.c $(SRC_DIR)/appointment.c \
            $(SRC_DIR)/visit.c $(SRC_DIR)/medical_record.c \
            $(SRC_DIR)/prescription.c $(SRC_DIR)/lab_test.c \
            $(SRC_DIR)/hospital.c $(SRC_DIR)/storage.c $(SRC_DIR)/storage_file.c

SRCS = $(SRC_DIR)/main.c $(CORE_SRCS)
OBJS = $(patsubst $(SRC_DIR)/%.c,$(OBJ_DIR)/%.o,$(SRCS))

ifeq ($(OS),Windows_NT)
  EXE        = .exe
  RUN_PREFIX =
else
  EXE        =
  RUN_PREFIX = ./
endif

TARGET      = $(BIN_DIR)/hospital_system$(EXE)
TEST_TARGET = $(BIN_DIR)/hospital_tests$(EXE)
ASAN_TARGET = $(BIN_DIR)/hospital_asan$(EXE)

.PHONY: all test asan run clean rebuild directories

all: directories $(TARGET)

directories:
ifeq ($(OS),Windows_NT)
	cmd /c "if not exist $(OBJ_DIR) mkdir $(OBJ_DIR)"
	cmd /c "if not exist $(BIN_DIR) mkdir $(BIN_DIR)"
	cmd /c "if not exist $(DATA_DIR) mkdir $(DATA_DIR)"
else
	mkdir -p $(OBJ_DIR) $(BIN_DIR) $(DATA_DIR)
endif

$(TARGET): $(OBJS)
	$(CC) $(OBJS) -o $@ $(LDFLAGS)

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c
	$(CC) $(CFLAGS) -c $< -o $@

# The test suite links every module except main.c. It depends on the
# sources so edits always trigger a rebuild (no stale binaries).
TEST_SRCS = $(wildcard tests/*.c) $(filter-out $(SRC_DIR)/main.c,$(SRCS))

$(TEST_TARGET): $(TEST_SRCS)
	$(CC) $(CFLAGS) $(TEST_SRCS) -o $@ $(LDFLAGS)

test: $(TEST_TARGET)
	$(RUN_PREFIX)$(TEST_TARGET)

$(ASAN_TARGET): $(TEST_SRCS) directories
	$(CC) $(CFLAGS) -fsanitize=address,undefined -fno-omit-frame-pointer \
		$(TEST_SRCS) -o $@ $(LDFLAGS)

asan: $(ASAN_TARGET)

run: all
	$(RUN_PREFIX)$(TARGET)

clean:
ifeq ($(OS),Windows_NT)
	cmd /c "if exist $(OBJ_DIR) rmdir /s /q $(OBJ_DIR)"
	cmd /c "if exist $(BIN_DIR) rmdir /s /q $(BIN_DIR)"
else
	rm -rf $(OBJ_DIR) $(BIN_DIR)
endif

rebuild: clean all
