CC      = gcc
CFLAGS  = -std=c99 -Wall -Wextra -pedantic -O2
OBJ     = main.o menu.o klinik.o storage.o util.o

minihospital: $(OBJ)
	$(CC) $(CFLAGS) -o $@ $(OBJ)

%.o: %.c
	$(CC) $(CFLAGS) -c $<

clean:
	rm -f $(OBJ) minihospital minihospital.exe
