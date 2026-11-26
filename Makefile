.PHONY: all run-processor run-visualizer run-all

COMMON = src/common/field.c src/common/shared_message.c
CC=gcc
CFLAGS = -std=c11 -Wall -Wextra -Iinclude
LDLIBS = -lm -lSDL3 -lmpc -lmpfr -lgmp

VISUALIZER_PATH=src/visualizer
VISUALIZER_ENTRYPOINT=visualizer

BUILD_FOLDER = build

all: $(BUILD_FOLDER)/visualizer $(BUILD_FOLDER)/processor

$(BUILD_FOLDER):
	mkdir -p $(BUILD_FOLDER)

$(BUILD_FOLDER)/processor: src/processor/main.c $(COMMON) | $(BUILD_FOLDER)
	$(CC) $(CFLAGS) $^ -o $@ $(LDLIBS)

$(BUILD_FOLDER)/visualizer: src/visualizer/main.c $(COMMON) | $(BUILD_FOLDER)
	$(CC) $(CFLAGS) $^ -o $@ $(LDLIBS)

run-processor: $(BUILD_FOLDER)/processor
	./$(BUILD_FOLDER)/processor

run-visualizer: $(BUILD_FOLDER)/visualizer
	./$(BUILD_FOLDER)/visualizer

run-all: all
	./$(BUILD_FOLDER)/processor & ./$(BUILD_FOLDER)/visualizer
