CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -Iinclude

SRC = src/main.c src/dados.c src/magias.c src/itens.c src/efeitos.c src/combate.c src/criaturas.c src/sessao.c
TEST_SRC = tests/teste_turno.c src/dados.c src/magias.c src/itens.c src/efeitos.c src/combate.c

rpg: $(SRC)
	$(CC) $(CFLAGS) $(SRC) -o rpg.exe

teste_turno: $(TEST_SRC)
	$(CC) $(CFLAGS) $(TEST_SRC) -o teste_turno.exe

clean:
	del /Q rpg.exe teste_turno.exe 2>NUL
