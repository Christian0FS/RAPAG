#ifndef MODELOS_H
#define MODELOS_H

void terminal_iniciar(void);

struct dados
{
    char nome[30];
    int tipo;
    int circulo;
    int conjuracao;
    int alvo;
    int efeito;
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

#endif