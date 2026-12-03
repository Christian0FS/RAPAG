#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../include/relatorios.h"

/* Fornece simbolos da interface interativa nao exercitados por este teste. */
void terminal_limpar(void)
{
}

/* Fornece simbolo usado pelo modulo de dados ao ligar os modulos do jogo. */
int ler_int(const char *mensagem, int minimo, int maximo)
{
    (void)mensagem;
    (void)maximo;
    return minimo;
}

/* Confere total de turnos ativos e dano da partida 10 no CSV real. */
int main(void)
{
    struct TurnoCombate *turnos = NULL;
    int quantidade = 0;
    struct TurnoCombate *turnos_novo = NULL;
    int quantidade_novo = 0;
    struct Combatente combatente = {0};
    FILE *saida;
    FILE *mapa;
    char resultado[2048];
    size_t lidos;

    if (!relatorio_turnos_carregar_csv("storage/turnos.txt", &turnos,
                                       &quantidade))
    {
        fprintf(stderr, "Falha ao carregar storage/turnos.txt.\n");
        return 1;
    }
    saida = tmpfile();
    if (saida == NULL)
    {
        fprintf(stderr, "Falha ao criar saida temporaria.\n");
        free(turnos);
        return 1;
    }
    relatorio_sessao_data(saida, turnos, quantidade, NULL);
    rewind(saida);
    lidos = fread(resultado, 1, sizeof(resultado) - 1, saida);
    resultado[lidos] = '\0';
    fclose(saida);
    free(turnos);

    if (strstr(resultado, "Partida 10: 6 turnos ativos, 48 de dano.") == NULL)
    {
        fprintf(stderr, "Resultado inesperado do relatorio:\n%s\n", resultado);
        return 1;
    }
    if (!relatorio_turnos_carregar_csv("storage/turnos_3.txt", &turnos_novo,
                                       &quantidade_novo))
    {
        fprintf(stderr, "Falha ao carregar storage/turnos_3.txt.\n");
        return 1;
    }
    saida = tmpfile();
    if (saida == NULL)
    {
        fprintf(stderr, "Falha ao criar saida temporaria.\n");
        free(turnos_novo);
        return 1;
    }
    relatorio_sessao_data(saida, turnos_novo, quantidade_novo, NULL);
    rewind(saida);
    lidos = fread(resultado, 1, sizeof(resultado) - 1, saida);
    resultado[lidos] = '\0';
    fclose(saida);
    free(turnos_novo);
    if (strstr(resultado, "Partida 3: 3 turnos ativos, 72 de dano.") == NULL)
    {
        fprintf(stderr, "Resultado inesperado do CSV novo:\n%s\n", resultado);
        return 1;
    }
    combatente.codigo = 1;
    combatente.tipo = COMBATENTE_JOGADOR;
    combatente.pv_max = 100;
    combatente.pv_atual = 25;
    snprintf(combatente.nome, sizeof(combatente.nome), "Ficha de teste");
    if (!relatorio_combatentes_salvar("storage/combatentes_teste.txt",
                                      &combatente, 1))
    {
        fprintf(stderr, "Falha ao salvar mapa de teste.\n");
        return 1;
    }
    mapa = fopen("storage/combatentes_teste.txt", "r");
    if (mapa == NULL || fgets(resultado, sizeof(resultado), mapa) == NULL ||
        fgets(resultado, sizeof(resultado), mapa) == NULL ||
        strstr(resultado, "1;1;100;25;Ficha de teste") == NULL)
    {
        fprintf(stderr, "Conteudo inesperado no mapa de teste.\n");
        if (mapa != NULL)
            fclose(mapa);
        remove("storage/combatentes_teste.txt");
        return 1;
    }
    fclose(mapa);
    remove("storage/combatentes_teste.txt");
    printf("Relatorios validados: partida 10 = 6 turnos/48 de dano; "
           "partida 3 = 3 turnos/72 de dano; mapa de nomes/tipos/PV salvo.\n");
    return 0;
}
