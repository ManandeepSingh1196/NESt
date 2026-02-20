CC=g++
SRC=src/main.cpp
TARGET=build/NESt


build: $(SRC)
	$(CC) $(SRC) -0 $(TARGET)

clean: 
	rm -f $(TARGET)

run: $(TARGET)
	./$(TARGET)
