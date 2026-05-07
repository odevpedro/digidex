# ============================================================
# Makefile - Digidex
# ============================================================

CC      = gcc
CFLAGS  = -std=c11 -Wall -Wextra -pedantic -g
LIBS    = -lsqlite3
TARGET  = digidex
SRCS    = main.c db.c especie.c capturado.c item.c utils.c
OBJS    = $(SRCS:.c=.o)

# Regra padrão: compilar
all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^ $(LIBS)

%.o: %.c
	$(CC) $(CFLAGS) -c -o $@ $<

# Compilar e executar
run: all
	./$(TARGET)

# Executar com banco em memória (para testes)
run-mem: all
	./$(TARGET) :memory:

# Remover arquivos compilados
clean:
	rm -f $(OBJS) $(TARGET) digidex.db

# Verificar memory leaks com Valgrind (Linux)
valgrind: all
	valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes \
	         --verbose ./$(TARGET) :memory:

.PHONY: all run run-mem clean valgrind
