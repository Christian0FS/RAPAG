# Compilador C usado para gerar o jogo e os executaveis de teste.
CC = gcc
# Opcoes comuns: C11, avisos habilitados e caminho dos cabecalhos.
CFLAGS = -std=c11 -Wall -Wextra -Iinclude
# Diretorio que concentra todos os binarios gerados.
BUILD_DIR = build

# Fontes necessarias para montar o executavel principal.
SRC = src/main.c src/dados.c src/magias.c src/itens.c src/efeitos.c src/combate.c src/criaturas.c src/sessao.c src/relatorios.c
# Fontes usadas pelo teste automatizado de turnos e seus modulos.
TEST_SRC = tests/teste_turno.c src/dados.c src/magias.c src/itens.c src/efeitos.c src/combate.c
# Fontes usadas pelo teste dos relatorios, incluindo o carregador real de fichas.
TEST_RELATORIOS_SRC = tests/teste_relatorios.c src/relatorios.c src/criaturas.c src/dados.c src/magias.c src/itens.c src/efeitos.c src/combate.c src/sessao.c

# Alvos logicos que nao correspondem a arquivos com o mesmo nome.
.PHONY: rpg teste_turno teste_relatorios clean

# Atalho para compilar ou atualizar o executavel do jogo.
rpg: $(BUILD_DIR)/rpg.exe

# Reconstroi o executavel quando qualquer fonte do jogo for alterada.
$(BUILD_DIR)/rpg.exe: $(SRC)
	if not exist "$(BUILD_DIR)" mkdir "$(BUILD_DIR)"
	$(CC) $(CFLAGS) $(SRC) -o $@

# Atalho para compilar o executavel de testes do historico de combate.
teste_turno: $(BUILD_DIR)/teste_turno.exe

# Reconstroi o executavel de testes quando suas fontes forem alteradas.
$(BUILD_DIR)/teste_turno.exe: $(TEST_SRC)
	if not exist "$(BUILD_DIR)" mkdir "$(BUILD_DIR)"
	$(CC) $(CFLAGS) $(TEST_SRC) -o $@

# Atalho para compilar o teste dos relatorios.
teste_relatorios: $(BUILD_DIR)/teste_relatorios.exe

# Reconstroi o executavel de testes dos relatorios quando suas fontes mudarem.
$(BUILD_DIR)/teste_relatorios.exe: $(TEST_RELATORIOS_SRC)
	if not exist "$(BUILD_DIR)" mkdir "$(BUILD_DIR)"
	$(CC) $(CFLAGS) $(TEST_RELATORIOS_SRC) -o $@

# Remove os binarios antigos, preservando codigos-fonte e dados persistidos.
clean:
	if exist "$(BUILD_DIR)\rpg.exe" del /Q "$(BUILD_DIR)\rpg.exe"
	if exist "$(BUILD_DIR)\teste_turno.exe" del /Q "$(BUILD_DIR)\teste_turno.exe"
	if exist "$(BUILD_DIR)\teste_relatorios.exe" del /Q "$(BUILD_DIR)\teste_relatorios.exe"
	if exist "rpg.exe" del /Q "rpg.exe"
	if exist "teste_turno.exe" del /Q "teste_turno.exe"
	if exist "teste_relatorios.exe" del /Q "teste_relatorios.exe"
