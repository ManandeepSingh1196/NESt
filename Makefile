CC=g++
SRC=src/NES_2C02.cpp
TARGET=build/NESt


build: $(SRC)
	$(CC) $(SRC) -o $(TARGET)

clean: 
	rm -f $(TARGET)

run: $(TARGET)
	./$(TARGET)
