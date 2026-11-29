CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -O2
TARGET = circle

all: $(TARGET)

$(TARGET): main.o perimeter.o area.o
	$(CC) $(CFLAGS) -o $(TARGET) main.o perimeter.o area.o

main.o: main.c pi.h
	$(CC) $(CFLAGS) -c main.c

perimeter.o: perimeter.c pi.h
	$(CC) $(CFLAGS) -c perimeter.c

area.o: area.c pi.h
	$(CC) $(CFLAGS) -c area.c

clean:
	rm -f *.o $(TARGET) $(TARGET).exe

.PHONY: all clean
