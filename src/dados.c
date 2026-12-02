#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L /* nanosleep; deve vir antes de qualquer include */
#endif

#include "raiz.h"

#ifdef _WIN32
#include <windows.h>
#endif

/* Lados dos dados aceitos; a ordem tambem e usada pelo menu de escolha. */
static const int DADOS_PERMITIDOS[QTD_DADOS] = {
    DADO_D4, DADO_D6, DADO_D8, DADO_D10, DADO_D12, DADO_D20, DADO_D100};

/* Seleciona o desenho ASCII quando o terminal nao exibe caracteres Unicode. */
static int modo_ascii = 0;
/* Controla se dado_rolar_visual desenha a animacao antes do resultado. */
static int modo_animacao = 0;

/* Compara os lados recebidos com a lista de dados suportados. */
int dado_valido(int lados)
{
    int i;

    for (i = 0; i < QTD_DADOS; i++)
    {
        if (DADOS_PERMITIDOS[i] == lados)
            return 1;
    }
    return 0;
}

/* Rola uniformemente um dado valido e retorna zero para lados nao suportados. */
int dado_rolar(int lados)
{
    if (!dado_valido(lados))
        return 0;
    return rand() % lados + 1;
}

/* Direciona a rolagem para a versao animada ou simples conforme a configuracao. */
int dado_rolar_visual(int lados)
{
    return modo_animacao ? dado_rolar_animado(lados) : dado_rolar(lados);
}

/* Mostra todos os dados permitidos e devolve a opcao selecionada. */
int dado_escolher(void)
{
    int i, op;

    printf("Escolha o dado:\n");
    for (i = 0; i < QTD_DADOS; i++)
        printf("[%d] d%d\n", i + 1, DADOS_PERMITIDOS[i]);

    op = ler_int("> ", 1, QTD_DADOS);
    return DADOS_PERMITIDOS[op - 1];
}

/* Grava a representacao "dN" no buffer informado. */
void dado_nome(int lados, char *dst, int tam)
{
    snprintf(dst, tam, "d%d", lados);
}

/* Alterna a versao ASCII do desenho sem alterar o resultado das rolagens. */
void dado_modo_ascii(int ativo)
{
    modo_ascii = ativo;
}

/* Ativa a animacao para as proximas chamadas a dado_rolar_visual. */
void dado_modo_animacao(int ativo)
{
    modo_animacao = ativo != 0;
}

/* Suspende a execucao pelo tempo indicado, usando a API da plataforma atual. */
static void esperar_ms(int ms)
{
#ifdef _WIN32
    Sleep((DWORD)ms);
#else
    struct timespec ts;
    ts.tv_sec = ms / 1000;
    ts.tv_nsec = (long)(ms % 1000) * 1000000L;
    nanosleep(&ts, NULL);
#endif
}

/* Desenha um quadro do dado usando a arte escolhida e a cor recebida. */
static void dado_desenhar(const char *cor, int valor)
{
    if (!modo_ascii)
    {
        printf("  %s       ╱╲%s\n", cor, COR_RESET);
        printf("  %s      ╱  ╲%s\n", cor, COR_RESET);
        printf("  %s     ╱┌───┐╲%s\n", cor, COR_RESET);
        printf("  %s    ╱─┤%3d├─╲%s\n", cor, valor, COR_RESET);
        printf("  %s     ╲└───┘╱%s\n", cor, COR_RESET);
        printf("  %s      ╲  ╱%s\n", cor, COR_RESET);
        printf("  %s       ╲╱%s\n", cor, COR_RESET);
    }
    else
    {
        printf("  %s       /\\%s\n", cor, COR_RESET);
        printf("  %s      /  \\%s\n", cor, COR_RESET);
        printf("  %s     /+---+\\%s\n", cor, COR_RESET);
        printf("  %s    /-|%3d|-\\%s\n", cor, valor, COR_RESET);
        printf("  %s     \\+---+/%s\n", cor, COR_RESET);
        printf("  %s      \\  /%s\n", cor, COR_RESET);
        printf("  %s       \\/%s\n", cor, COR_RESET);
    }
}

/* Rola e anima um dado; o ultimo quadro mostra o resultado real da rolagem. */
int dado_rolar_animado(int lados)
{
    int i, valor, final_;
    const char *cor;

    final_ = dado_rolar(lados);
    if (final_ == 0)
        return 0;

    printf("\n");
    for (i = 0; i < DADO_QUADROS; i++)
    {
        int ultimo = (i == DADO_QUADROS - 1);

        valor = ultimo ? final_ : rand() % lados + 1;
        cor = COR_CIANO;
        if (ultimo)
        {
            if (lados == DADO_D20 && valor == 20)
                cor = COR_NEGRITO COR_AMARELO;
            else if (lados == DADO_D20 && valor == 1)
                cor = COR_NEGRITO COR_VERMELHO;
            else
                cor = COR_NEGRITO COR_CIANO;
        }

        if (i > 0)
            printf("\033[%dA", DADO_LINHAS_ARTE); /* sobe para redesenhar no mesmo lugar */
        dado_desenhar(cor, valor);
        fflush(stdout);
        esperar_ms(25 + i * i / 2); /* desacelera no fim */
    }
    esperar_ms(300);

    if (lados == DADO_D20 && final_ == 20)
        printf("  d20: %s%s20 - CRÍTICO!%s\n", COR_NEGRITO, COR_AMARELO, COR_RESET);
    else if (lados == DADO_D20 && final_ == 1)
        printf("  d20: %s%s1 - FALHA CRÍTICA!%s\n", COR_NEGRITO, COR_VERMELHO, COR_RESET);
    else
        printf("  d%d: %s%s%d%s\n", lados, COR_NEGRITO, COR_CIANO, final_, COR_RESET);

    return final_;
}