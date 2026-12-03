#ifndef MODELOS_H
#define MODELOS_H

#include <time.h>

/* Configura a entrada e a saida do terminal para UTF-8 e sequencias ANSI. */
void terminal_iniciar(void);
/* Limpa a tela usando a sequencia ANSI aceita pelo terminal. */
void terminal_limpar(void);

#define MAX_MAGIAS_COMBATENTE 20 /* Capacidade de indices de magia por ficha de combate. */
#define MAX_ITENS_COMBATENTE 20 /* Capacidade de indices de item por ficha de combate. */
#define MAX_RECURSOS_PERSONAGEM 5 /* Limite combinado de magias e itens por personagem. */
#define MAX_MAGIAS_MONSTRO 1 /* Limite de magias atribuidas a cada monstro. */
#define MAX_ITENS_MONSTRO 1 /* Limite de itens atribuidos a cada monstro. */

/* Dados persistidos de uma ficha de personagem. */
struct Personagem
{
    char nome[50];
    int pv_max;
    int ataque;
    char linha_magia[500];
    int qtd_magias;
    int magias[MAX_MAGIAS_COMBATENTE];
    int qtd_itens;
    int itens[MAX_ITENS_COMBATENTE];
    int vivo;
};

/* Dados persistidos de uma ficha de monstro. */
struct Monstro
{
    char nome[50];
    int pv_max;
    int ataque;
    char linha_magia[500];
    int qtd_magias;
    int magias[MAX_MAGIAS_COMBATENTE];
    int qtd_itens;
    int itens[MAX_ITENS_COMBATENTE];
    int vivo;
};

/* Definicao de uma magia e seus valores de conjuracao e efeito. */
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

/* Definicao de um item e seus valores de uso e efeito. */
struct objetos
{
    char nome[30];
    int tipo;
    int efeito;
    int valor_base;
    int dado;
    int dano_base;
    int dado_dano;
    int qtd_dados;
    int lendaria;
};

#define EFEITO_DANO 1 /* Efeito que reduz os PV do alvo. */
#define EFEITO_CURA 2 /* Efeito que recupera PV ate o maximo do alvo. */
#define EFEITO_APRIMORAMENTO 3 /* Efeito narrativo de aprimoramento sem alterar PV. */
#define EFEITO_CONTROLE 4 /* Efeito narrativo de controle sem alterar PV. */
#define EFEITO_SENSORIAL 5 /* Efeito narrativo sensorial sem alterar PV. */
#define EFEITO_INVOCACAO 6 /* Efeito narrativo de invocacao sem alterar PV. */

#define ITEM_ARMA 1 /* Item ofensivo; armas lendarias usam teste d100. */
#define ITEM_PROTECAO 2 /* Item de protecao, usado como aprimoramento por padrao. */
#define ITEM_ACESSORIO 3 /* Acessorio, usado como aprimoramento por padrao. */
#define ITEM_PARANORMAL 4 /* Item paranormal que pode ter efeito configurado. */

/* Resultado numérico de aplicar um efeito a um alvo. */
struct ResultadoEfeito
{
    int dano;
    int cura;
    int sem_pv;
};

#define QTD_DADOS 7 /* Quantidade de tipos de dado listados no menu. */
#define DADO_D4 4 /* Numero de faces do dado de quatro lados. */
#define DADO_D6 6 /* Numero de faces do dado de seis lados. */
#define DADO_D8 8 /* Numero de faces do dado de oito lados. */
#define DADO_D10 10 /* Numero de faces do dado de dez lados. */
#define DADO_D12 12 /* Numero de faces do dado de doze lados. */
#define DADO_D20 20 /* Numero de faces usado em ataques comuns. */
#define DADO_D100 100 /* Numero de faces usado em ataques especiais. */

#define COR_RESET "\033[0m" /* Restaura os atributos padrao do terminal. */
#define COR_NEGRITO "\033[1m" /* Ativa texto em negrito. */
#define COR_CINZA "\033[90m" /* Aplica cinza ao texto. */
#define COR_VERMELHO "\033[31m" /* Aplica vermelho ao texto. */
#define COR_VERDE "\033[32m" /* Aplica verde ao texto. */
#define COR_AMARELO "\033[33m" /* Aplica amarelo ao texto. */
#define COR_CIANO "\033[36m" /* Aplica ciano ao texto. */

#define DADO_QUADROS 14 /* Numero de quadros exibidos na animacao de rolagem. */
#define DADO_LINHAS_ARTE 7 /* Altura da arte redesenhada em cada quadro. */

#define MAX_TURNOS 500 /* Capacidade maxima do historico em memoria. */
#define MAX_COMBATENTES 50 /* Capacidade maxima de participantes por partida. */

/* Origem de uma acao registrada no historico de combate. */
enum TipoOrigem
{
    ORIGEM_BASICO = 1, /* Ataque basico que usa o dado de acerto padrao. */
    ORIGEM_MAGIA = 2,  /* Acao realizada com uma magia cadastrada. */
    ORIGEM_ITEM = 3,   /* Acao realizada com um item cadastrado. */
    ORIGEM_MANUAL = 4  /* Dano ou cura informados diretamente pelo usuario. */
};

/* Estado de uma acao no historico: aplicada ou desfeita. */
enum StatusTurno
{
    TURNO_ATIVO = 1,     /* A acao continua aplicada aos PV. */
    TURNO_CANCELADO = 2  /* A acao foi revertida e nao conta como ativa. */
};

/* Lado ao qual pertence cada combatente. */
enum TipoCombatente
{
    COMBATENTE_JOGADOR = 1, /* Personagem controlado pelo jogador. */
    COMBATENTE_MONSTRO = 2  /* Criatura que enfrenta os personagens. */
};

/* Resultado da verificacao de acerto de um ataque. */
enum ResultadoAtaque
{
    ATAQUE_NAO_APLICAVEL = 0, /* Usado em acoes sem teste de acerto. */
    ATAQUE_ERRO = 1,          /* O ataque nao causa dano. */
    ATAQUE_MEIO_DANO = 2,     /* O ataque causa metade do dano calculado. */
    ATAQUE_ACERTO = 3,        /* O ataque causa o dano calculado. */
    ATAQUE_CRITICO = 4        /* O ataque dobra o dano calculado. */
};

/* Dados de uma acao individual, incluindo valores antes e depois do efeito. */
struct TurnoCombate
{
    int codigo_turno;
    int codigo_partida;
    time_t data_hora;
    int codigo_atacante;
    int codigo_alvo;
    int valor_dado;
    int tipo_dado;
    int dado_dano;
    int qtd_dados_dano;
    int resultado_ataque;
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

/* Historico em memoria e proximo identificador de acao a atribuir. */
struct HistoricoTurnos
{
    struct TurnoCombate turnos[MAX_TURNOS];
    int qtd;
    int proximo_codigo;
};

/* Estado temporario de um personagem ou monstro participante da partida. */
struct Combatente
{
    int codigo;
    int indice_ficha;
    char nome[50];
    int tipo;
    int iniciativa;
    int ataque;
    int pv_atual;
    int pv_max;
    int magias[MAX_MAGIAS_COMBATENTE];
    int qtd_magias;
    int itens[MAX_ITENS_COMBATENTE];
    int qtd_itens;
};

#endif
