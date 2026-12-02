#include "raiz.h"

#ifdef _WIN32
#include <windows.h>
#endif

/* Le uma opcao numerica em linha completa para os caminhos interativos. */
int ler_int(const char *msg, int min, int max)
{
    char linha[100];
    int valor;

    for (;;)
    {
        printf("%s", msg);
        if (fgets(linha, sizeof(linha), stdin) != NULL &&
            sscanf(linha, "%d", &valor) == 1 &&
            valor >= min && valor <= max)
            return valor;
        printf("Valor invalido (%d a %d).\n", min, max);
    }
}

/* Confere que dano, acerto e faixa dos dados concordam com a rolagem salva. */
static int dano_confere_rolagem(const struct TurnoCombate *turno,
                                int base, int lados, int quantidade)
{
    int minimo = base + quantidade;
    int maximo = base + lados * quantidade;

    if (turno->tipo_dado == DADO_D100)
    {
        if (turno->valor_dado <= 5)
            return turno->resultado_ataque == ATAQUE_ERRO &&
                   turno->dano_total == 0;
        if (turno->valor_dado <= 25)
            return turno->resultado_ataque == ATAQUE_MEIO_DANO &&
                   turno->dano_total >= 0 && turno->dano_total <= maximo / 2;
        if (turno->valor_dado <= 94)
            return turno->resultado_ataque == ATAQUE_ACERTO &&
                   turno->dano_total >= minimo && turno->dano_total <= maximo;
        return turno->resultado_ataque == ATAQUE_CRITICO &&
               turno->dano_total >= minimo * 2 &&
               turno->dano_total <= maximo * 2;
    }

    if (turno->valor_dado <= 5)
        return turno->resultado_ataque == ATAQUE_ERRO &&
               turno->dano_total == 0;
    if (turno->valor_dado <= 10)
        return turno->resultado_ataque == ATAQUE_MEIO_DANO &&
               turno->dano_total >= 0 && turno->dano_total <= maximo / 2;
    if (turno->valor_dado == 20)
        return turno->resultado_ataque == ATAQUE_CRITICO &&
               turno->dano_total >= minimo * 2 &&
               turno->dano_total <= maximo * 2;
    return turno->resultado_ataque == ATAQUE_ACERTO &&
           turno->dano_total >= minimo && turno->dano_total <= maximo;
}

/* Garante que o carregador aceite as duas versoes atuais do CSV de itens. */
static int testar_itens_compatibilidade_csv(void)
{
    struct objetos itens_lidos[2];
    FILE *arquivo;
    int qtd;
    /* Caminho temporario removido assim que a compatibilidade for verificada. */
    const char *caminho = "storage/itens_compat_teste.txt";

    arquivo = fopen(caminho, "w");
    if (arquivo == NULL)
        return 0;
    fprintf(arquivo, "Arma antiga,1,1,3,6\n");
    fprintf(arquivo, "Arma lendaria,1,1,4,6,4,6,1,1\n");
    fclose(arquivo);

    qtd = itens_carregar(itens_lidos, 2, caminho);
    remove(caminho);
    return qtd == 2 &&
           itens_lidos[0].lendaria == 0 &&
           itens_lidos[1].lendaria == 1 &&
           itens_lidos[1].qtd_dados == 1;
}

/* Exercita registro, dano, cura, cancelamento e persistencia de turnos. */
int main(void)
{
    struct Combatente cs[2];
    struct dados magias[3];
    struct objetos itens[2];
    struct HistoricoTurnos h;
    struct HistoricoTurnos h_carregado;
    int primeiro, segundo, ultimo, meio, buff, cura_item;
    int i;

#ifdef _WIN32
    HANDLE saida = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD modo = 0;
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
    if (GetConsoleMode(saida, &modo))
        SetConsoleMode(saida, modo | 0x0004);
#endif

    srand((unsigned)time(NULL));
    memset(cs, 0, sizeof(cs));
    memset(magias, 0, sizeof(magias));
    memset(itens, 0, sizeof(itens));
    memset(&h, 0, sizeof(h));
    h.qtd = 0;
    h.proximo_codigo = 1;

    cs[0].codigo = 1;
    snprintf(cs[0].nome, sizeof(cs[0].nome), "Arcanista");
    cs[0].tipo = COMBATENTE_JOGADOR;
    cs[0].pv_atual = 10;
    cs[0].pv_max = 30;
    cs[0].qtd_magias = 3;
    cs[0].magias[0] = 0;
    cs[0].magias[1] = 1;
    cs[0].magias[2] = 2;
    cs[0].qtd_itens = 2;
    cs[0].itens[0] = 0;
    cs[0].itens[1] = 1;

    cs[1].codigo = 2;
    snprintf(cs[1].nome, sizeof(cs[1].nome), "Guardiao");
    cs[1].tipo = COMBATENTE_MONSTRO;
    cs[1].pv_atual = 500;
    cs[1].pv_max = 500;
    cs[1].qtd_magias = 0;
    cs[1].qtd_itens = 0;

    magias[0].alvo = 1;
    magias[0].circulo = 4;
    magias[0].efeito = EFEITO_DANO;
    magias[0].valor_base = 3;
    magias[0].dado = DADO_D4;
    magias[0].dado_dano = DADO_D4;
    magias[0].qtd_dados = 1;
    snprintf(magias[0].nome, sizeof(magias[0].nome), "Lanca de Energia");

    magias[1].alvo = 1;
    magias[1].efeito = EFEITO_CURA;
    magias[1].valor_base = 2;
    magias[1].dado_dano = DADO_D6;
    magias[1].qtd_dados = 1;
    snprintf(magias[1].nome, sizeof(magias[1].nome), "Cura Menor");

    magias[2].alvo = 1;
    magias[2].efeito = EFEITO_APRIMORAMENTO;
    snprintf(magias[2].nome, sizeof(magias[2].nome), "Fortalecimento");

    itens[0].tipo = ITEM_ARMA;
    itens[0].lendaria = 1;
    itens[0].efeito = EFEITO_DANO;
    itens[0].valor_base = 4;
    itens[0].dado_dano = DADO_D6;
    itens[0].qtd_dados = 1;
    snprintf(itens[0].nome, sizeof(itens[0].nome), "Espada");

    itens[1].tipo = ITEM_PARANORMAL;
    itens[1].efeito = EFEITO_CURA;
    itens[1].valor_base = 5;
    itens[1].dado_dano = DADO_D4;
    itens[1].qtd_dados = 1;
    snprintf(itens[1].nome, sizeof(itens[1].nome), "Amuleto Curativo");

    turno_catalogo_magias(magias, 3);
    turno_catalogo_itens(itens, 2);

    primeiro = turno_registrar(&h, cs, 2, 10, 1, 2,
                               ORIGEM_BASICO, -1, DADO_D6);
    segundo = turno_registrar(&h, cs, 2, 10, 1, 2,
                              ORIGEM_MAGIA, 0, DADO_D6);
    meio = turno_registrar(&h, cs, 2, 10, 1, 1,
                           ORIGEM_MAGIA, 1, DADO_D6);
    turno_registrar(&h, cs, 2, 10, 1, 2,
                    ORIGEM_ITEM, 0, DADO_D6);
    turno_registrar(&h, cs, 2, 10, 1, 2,
                    ORIGEM_BASICO, -1, DADO_D6);
    buff = turno_registrar(&h, cs, 2, 10, 1, 2,
                           ORIGEM_MAGIA, 2, DADO_D6);
    ultimo = turno_registrar(&h, cs, 2, 10, 1, 1,
                             ORIGEM_ITEM, 1, DADO_D6);
    cura_item = ultimo;

    printf("\nCodigos: primeiro=%d segundo=%d meio=%d ultimo=%d\n",
           primeiro, segundo, meio, ultimo);

    if (ultimo > 0)
        printf("Cancelar ultimo: %s\n",
               turno_cancelar(&h, cs, 2, ultimo) ? "OK" : "falhou");
    if (segundo > 0)
        printf("Cancelar turno do meio: %s\n",
               turno_cancelar(&h, cs, 2, segundo) ? "aceito indevidamente" : "recusado");

    if (buff <= 0 || cura_item <= 0 ||
        h.turnos[5].efeito != EFEITO_APRIMORAMENTO ||
        h.turnos[6].efeito != EFEITO_CURA ||
        h.turnos[0].tipo_dado != DADO_D20 ||
        h.turnos[0].dado_dano != DADO_D6 ||
        h.turnos[1].tipo_dado != DADO_D100 ||
        h.turnos[1].dado_dano != 0 ||
        h.turnos[1].qtd_dados_dano != 0 ||
        h.turnos[2].cura_total != 2 ||
        h.turnos[3].tipo_dado != DADO_D100 ||
        !dano_confere_rolagem(&h.turnos[0], 0, DADO_D6, 1) ||
        !dano_confere_rolagem(&h.turnos[1], 3, 0, 0) ||
        !dano_confere_rolagem(&h.turnos[3], 4, DADO_D6, 1) ||
        !testar_itens_compatibilidade_csv())
    {
        printf("%sFalha ao integrar efeitos de magia/item.%s\n",
               COR_VERMELHO, COR_RESET);
        return 1;
    }

    turno_listar(&h, 10);

    if (!turno_salvar(&h, "storage/turnos.dat"))
        printf("%sFalha ao salvar turnos.dat%s\n", COR_VERMELHO, COR_RESET);
    else
        printf("%sTurnos salvos em storage/turnos.dat%s\n", COR_VERDE, COR_RESET);

    h_carregado.qtd = 0;
    h_carregado.proximo_codigo = 1;
    if (turno_carregar(&h_carregado, "storage/turnos.dat"))
        printf("%sTurnos carregados: %d registros%s\n",
               COR_VERDE, h_carregado.qtd, COR_RESET);
    else
        printf("%sFalha ao carregar turnos.dat%s\n", COR_VERMELHO, COR_RESET);

    turno_relatorio_txt(&h, "storage/turnos.txt");

    printf("\nIndice dos codigos registrados:\n");
    for (i = 1; i <= h.proximo_codigo; i++)
    {
        int pos = turno_buscar(&h, i);
        if (pos >= 0)
            printf("codigo %d: indice %d\n", i, pos);
    }

    return h.qtd == 7 ? 0 : 1;
}
