CC      = gcc
CFLAGS  = -O2 -Wall -Wextra $(shell sdl2-config --cflags) $(shell pkg-config --cflags mpfr)
LDFLAGS = $(shell sdl2-config --libs) -lSDL2_ttf $(shell pkg-config --libs mpfr)
TARGET  = iprimos
SRC     = main.c

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) -o $(TARGET) $(SRC) $(LDFLAGS)

clean:
	rm -f $(TARGET)

run: $(TARGET)
	./$(TARGET)
