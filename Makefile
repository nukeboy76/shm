.PHONY: all run-processor run-visualizer run-all

CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -Iinclude
LDLIBS = -lm -lSDL3 -lmpc -lmpfr -lgmp

BUILD_FOLDER = build

COMMON = src/common/field.c \
         src/common/shared_message.c \
         src/common/mandelbrot_math.c

PROCESSOR_SRC = src/processor/main.c
VISUALIZER_SRC = src/visualizer/main.c \
                 src/visualizer/fractal_renderer.c

SHADER = shaders/mandelbrot.spv

all: $(BUILD_FOLDER)/visualizer $(BUILD_FOLDER)/processor

$(SHADER): shaders/mandelbrot.comp
	glslangValidator -V $< -o $@

$(BUILD_FOLDER):
	mkdir -p $@

$(BUILD_FOLDER)/processor: $(PROCESSOR_SRC) $(COMMON) | $(BUILD_FOLDER)
	$(CC) $(CFLAGS) $^ -o $@ $(LDLIBS)

$(BUILD_FOLDER)/visualizer: $(VISUALIZER_SRC) $(COMMON) $(SHADER) | $(BUILD_FOLDER)
	$(CC) $(CFLAGS) $(filter %.c,$^) -o $@ $(LDLIBS)

run-processor: $(BUILD_FOLDER)/processor
	./$(BUILD_FOLDER)/processor

run-visualizer: $(BUILD_FOLDER)/visualizer
	./$(BUILD_FOLDER)/visualizer

run-all: all
	./$(BUILD_FOLDER)/processor & ./$(BUILD_FOLDER)/visualizer
