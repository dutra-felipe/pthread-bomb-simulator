# Makefile para o Projeto Keep Solving and Nobody Explodes

CC = gcc
CFLAGS = -Wall -Wextra -g -pthread
LIBS = -lncurses

# Lista de arquivos objeto
OBJS = main.o globals.o ui.o threads.o

# Nome do executável final
TARGET = bomb_sim

# Regra padrão (o que acontece quando digita 'make')
all: $(TARGET)

# Linkagem dos objetos para criar o executável
$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJS) $(LIBS)

# Regra genérica para compilar .c em .o
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# Limpeza dos arquivos compilados
clean:
	rm -f $(OBJS) $(TARGET)

# Regra para rodar direto
run: all
	./$(TARGET)