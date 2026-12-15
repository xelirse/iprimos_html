CC      = gcc
CFLAGS  = -O2 -Wall -Wextra -MMD -MP $(shell sdl2-config --cflags) $(shell pkg-config --cflags mpfr)
LDFLAGS = $(shell sdl2-config --libs) -lSDL2_ttf $(shell pkg-config --libs mpfr) -lm

SRC     = $(wildcard *.c)
OBJ_DIR = obj
OBJ     = $(patsubst %.c,$(OBJ_DIR)/%.o,$(SRC))
DEP     = $(OBJ:.o=.d)
TARGET  = iprimos

.PHONY: all clean run

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJ) $(LDFLAGS)

$(OBJ_DIR)/%.o: %.c | $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJ_DIR):
	mkdir -p $(OBJ_DIR)

clean:
	rm -rf $(OBJ_DIR) $(TARGET)

run: $(TARGET)
	./$(TARGET)

-include $(DEP)
