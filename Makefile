CC = gcc
LIBS = -lssl -lcrypto
CFLAGS = -pthread

SRC = proxy_cache.c
EXEC = proxy_cache

all: $(EXEC)
	
$(EXEC): $(SRC)
	$(CC) $(CFLAGS)  $(SRC) -o $(EXEC) $(LIBS)

run: $(EXEC)
	./$(EXEC)
