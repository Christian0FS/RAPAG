#include "raiz.h"

/* terminal_iniciar e ler_int ficam no main.c.
   Enquanto não dá pra linkar com main.c (conflito de main),
   o teste usa versões locais mínimas. */
#ifdef _WIN32
#include <windows.h>
#endif

/* Inicializa a console de teste com as mesmas configuracoes do jogo. */
void terminal_iniciar(void)
{
#ifdef _WIN32
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD modo = 0;

    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
    if (GetConsoleMode(h, &modo))
        SetConsoleMode(h, modo | 0x0004);
#endif
}

/* Le um inteiro para os testes repetindo a entrada fora do intervalo. */
int ler_int(const char *msg, int min, int max)
{
    int v;
    for (;;)
    {
        printf("%s", msg);
        if (scanf("%d", &v) == 1 && v >= min && v <= max)
            return v;
        while (getchar() != '\n')
        {
        }
        printf("Valor invalido (%d a %d).\n", min, max);
    }
}

/* Exercita dados validos, limites de rolagem, distribuicao e animacao. */
int main(void)
{
    /* Lados usados no percurso de verificacao, na mesma ordem do menu. */
    int lados[QTD_DADOS] = {4, 6, 8, 10, 12, 20, 100};
    int i, j, v, erros = 0;

    terminal_iniciar(); /* se ainda não existir, comente esta linha */
    srand((unsigned)time(NULL));

    /* 1. dados válidos e inválidos */
    printf("== 1. Validacao ==\n");
    printf("d20 valido? %d (esperado 1)\n", dado_valido(20));
    printf("d7  valido? %d (esperado 0)\n", dado_valido(7));
    printf("rolar d7:   %d (esperado 0)\n", dado_rolar(7));

    /* 2. limites: 5000 rolagens de cada dado, nenhuma fora de 1..lados */
    printf("\n== 2. Limites (5000 rolagens por dado) ==\n");
    for (i = 0; i < QTD_DADOS; i++)
    {
        int min = lados[i] + 1, max = 0;
        for (j = 0; j < 5000; j++)
        {
            v = dado_rolar(lados[i]);
            if (v < min)
                min = v;
            if (v > max)
                max = v;
            if (v < 1 || v > lados[i])
                erros++;
        }
        printf("d%-3d  menor=%d  maior=%d\n", lados[i], min, max);
    }
    printf("%s\n", erros == 0 ? "OK: nenhum valor fora do intervalo"
                              : "ERRO: valores fora do intervalo");

    /* 3. distribuição do d6: cada face deve ficar perto de 1000 em 6000 */
    printf("\n== 3. Distribuicao do d6 (6000 rolagens) ==\n");
    {
        int cont[7] = {0};
        for (j = 0; j < 6000; j++)
            cont[dado_rolar(6)]++;
        for (i = 1; i <= 6; i++)
            printf("face %d: %d\n", i, cont[i]);
    }

    /* 4. animação e menu */
    printf("\n== 4. Animacao (d20) ==\n");
    dado_rolar_animado(20);
    printf("\n== 5. Menu + animacao ==\n");
    v = dado_escolher();
    dado_rolar_animado(v);

    return 0;
}