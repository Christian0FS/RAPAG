#ifndef MODELOS_H
#define MODELOS_H

#include <time.h>

void terminal_iniciar(void);

struct Personagem
{
    char nome[50];
    char linha_magia[500];
    int qtd_magias;
    int vivo;
};

struct Monstro
{
    char nome[50];
    char linha_magia[500];
    int qtd_magias;
    int vivo;
};

struct dados
{
    char nome[30];
    int tipo;
    int circulo;
    int conjuracao;
    int alvo;
    int efeito;
    int valor_base;
    int dado;
    int dano_base;
    int dado_dano;
    int qtd_dados;
};

struct objetos
{
    char nome[30];
    int tipo;
    int efeito;
    int valor_base;
    int dado;
    int dano_base;
    int dado_dano;
};

#define EFEITO_DANO 1
#define EFEITO_CURA 2
#define EFEITO_APRIMORAMENTO 3
#define EFEITO_CONTROLE 4
#define EFEITO_SENSORIAL 5
#define EFEITO_INVOCACAO 6

#define ITEM_ARMA 1
#define ITEM_PROTECAO 2
#define ITEM_ACESSORIO 3
#define ITEM_PARANORMAL 4

struct ResultadoEfeito
{
    int dano;
    int cura;
    int sem_pv;
};

// Dados
#define QTD_DADOS 7

#define DADO_D4 4
#define DADO_D6 6
#define DADO_D8 8
#define DADO_D10 10
#define DADO_D12 12
#define DADO_D20 20
#define DADO_D100 100

// Cores ANSI
#define COR_RESET "\033[0m"
#define COR_NEGRITO "\033[1m"
#define COR_CINZA "\033[90m"
#define COR_VERMELHO "\033[31m"
#define COR_VERDE "\033[32m"
#define COR_AMARELO "\033[33m"
#define COR_CIANO "\033[36m"

// Animação do dado
#define DADO_QUADROS 14
#define DADO_LINHAS_ARTE 7

#define MAX_TURNOS 500
#define MAX_COMBATENTES 50
#define MAX_MAGIAS_COMBATENTE 20
#define MAX_ITENS_COMBATENTE 20

enum TipoOrigem
{
    ORIGEM_BASICO = 1,
    ORIGEM_MAGIA = 2,
    ORIGEM_ITEM = 3
};

enum StatusTurno
{
    TURNO_ATIVO = 1,
    TURNO_CANCELADO = 2
};

enum TipoCombatente
{
    COMBATENTE_JOGADOR = 1,
    COMBATENTE_MONSTRO = 2
};

struct TurnoCombate
{
    int codigo_turno;
    int codigo_partida;
    time_t data_hora;
    int codigo_atacante;
    int codigo_alvo;
    int valor_dado;
    int tipo_dado;
    int efeito;
    int dano_total;
    int pv_final_atacante;
    int pv_final_alvo;
    int status;
    int origem_dano;
    int codigo_origem;
    int cura_total;
    int pv_antes_atacante;
    int pv_antes_alvo;
};

struct HistoricoTurnos
{
    struct TurnoCombate turnos[MAX_TURNOS];
    int qtd;
    int proximo_codigo;
};

struct Combatente
{
    int codigo;
    char nome[50];
    int tipo;
    int pv_atual;
    int pv_max;
    int magias[MAX_MAGIAS_COMBATENTE];
    int qtd_magias;
    int itens[MAX_ITENS_COMBATENTE];
    int qtd_itens;
};

#endif
