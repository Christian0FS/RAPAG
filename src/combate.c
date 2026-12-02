#include "raiz.h"

#define MAX_CATALOGO_MAGIAS 100
#define MAX_CATALOGO_ITENS 100
#define MAX_DADOS_EFEITO 100

static struct dados catalogo_magias[MAX_CATALOGO_MAGIAS];
static struct objetos catalogo_itens[MAX_CATALOGO_ITENS];
static int qtd_catalogo_magias = 0;
static int qtd_catalogo_itens = 0;

static struct Combatente *combate_buscar(struct Combatente *cs, int n, int codigo)
{
    int i;
    for (i = 0; i < n; i++)
    {
        if (cs[i].codigo == codigo)
            return &cs[i];
    }
    return NULL;
}

static int combate_possui_magia(const struct Combatente *c, int indice)
{
    int i;
    for (i = 0; i < c->qtd_magias; i++)
    {
        if (c->magias[i] == indice)
            return 1;
    }
    return 0;
}

static int combate_possui_item(const struct Combatente *c, int indice)
{
    int i;
    for (i = 0; i < c->qtd_itens; i++)
    {
        if (c->itens[i] == indice)
            return 1;
    }
    return 0;
}

static int combate_aplicar_limite(int pv, int pv_max)
{
    if (pv < 0)
        return 0;
    if (pv > pv_max)
        return pv_max;
    return pv;
}

void turno_catalogo_magias(const struct dados *magias, int qtd)
{
    int i;
    qtd_catalogo_magias = 0;

    if (magias == NULL || qtd <= 0)
        return;
    if (qtd > MAX_CATALOGO_MAGIAS)
        qtd = MAX_CATALOGO_MAGIAS;

    for (i = 0; i < qtd; i++)
        catalogo_magias[i] = magias[i];
    qtd_catalogo_magias = qtd;
}

void turno_catalogo_itens(const struct objetos *itens, int qtd)
{
    int i;
    qtd_catalogo_itens = 0;

    if (itens == NULL || qtd <= 0)
        return;
    if (qtd > MAX_CATALOGO_ITENS)
        qtd = MAX_CATALOGO_ITENS;

    for (i = 0; i < qtd; i++)
        catalogo_itens[i] = itens[i];
    qtd_catalogo_itens = qtd;
}

/* d6: dano direto. d20: 1 erra; acerto >=10; natural 20 dobra o resultado do dado. */
static int combate_resultado_dado(int valor_dado, int tipo_dado)
{
    if (tipo_dado == DADO_D20)
    {
        if (valor_dado == 1 || valor_dado < 10)
            return 0;
        if (valor_dado == 20)
            return 40;
        return valor_dado;
    }
    return tipo_dado == DADO_D6 ? valor_dado : -1;
}

static int combate_base_efeito(int dano_base, int valor_base)
{
    if (dano_base != 0)
        return dano_base > 0 ? dano_base : 0;
    return valor_base > 0 ? valor_base : 0;
}

static int combate_quantidade_efeito(int valor_dado, int tipo_dado,
                                     int base, int lados_extra, int qtd_extra)
{
    int ataque = combate_resultado_dado(valor_dado, tipo_dado);
    int quantidade;
    int i;

    if (ataque < 0 || (tipo_dado == DADO_D20 && ataque == 0))
        return 0;

    quantidade = efeito_quantidade(base, tipo_dado, ataque);
    if (lados_extra <= 0)
        return quantidade;
    if (!dado_valido(lados_extra))
        return -1;
    if (qtd_extra <= 0)
        qtd_extra = 1;
    if (qtd_extra > MAX_DADOS_EFEITO)
        return -1;

    for (i = 0; i < qtd_extra; i++)
        quantidade += dado_rolar(lados_extra);
    return quantidade;
}

int calcular_dano_basico(int tipo_dado)
{
    int valor_dado;

    if (tipo_dado != DADO_D6 && tipo_dado != DADO_D20)
        return -1;
    valor_dado = dado_rolar(tipo_dado);
    if (valor_dado <= 0)
        return -1;
    return combate_resultado_dado(valor_dado, tipo_dado);
}

/* Magia/item: dano do dado pela mesma regra, somado ao dano_base. */
int calcular_dano_magia(const struct dados *magia, int tipo_dado)
{
    int valor_dado;

    if (magia == NULL)
        return -1;
    if (tipo_dado != DADO_D6 && tipo_dado != DADO_D20)
        return -1;
    valor_dado = dado_rolar(tipo_dado);
    return combate_quantidade_efeito(
        valor_dado, tipo_dado,
        combate_base_efeito(magia->dano_base, magia->valor_base),
        magia->dado_dano > 0 ? magia->dado_dano : magia->dado,
        magia->qtd_dados);
}

int calcular_dano_item(const struct objetos *item, int tipo_dado)
{
    int valor_dado;

    if (item == NULL)
        return -1;
    if (tipo_dado != DADO_D6 && tipo_dado != DADO_D20)
        return -1;
    valor_dado = dado_rolar(tipo_dado);
    return combate_quantidade_efeito(
        valor_dado, tipo_dado,
        combate_base_efeito(item->dano_base, item->valor_base),
        item->dado_dano > 0 ? item->dado_dano : item->dado,
        1);
}

int turno_registrar(struct HistoricoTurnos *h, struct Combatente *cs, int n,
                    int codigo_partida, int atacante, int alvo,
                    int origem, int codigo_origem, int tipo_dado)
{
    struct Combatente *c_atacante;
    struct Combatente *c_alvo;
    struct TurnoCombate *turno;
    const struct dados *magia = NULL;
    const struct objetos *item = NULL;
    int valor_dado;
    int efeito = EFEITO_DANO;
    int quantidade = 0;
    int base = 0;
    int lados_extra = 0;
    int qtd_extra = 0;
    struct ResultadoEfeito resultado;
    int pv_antes_atacante;
    int pv_antes_alvo;

    if (h == NULL || cs == NULL || n <= 0)
        return 0;
    if (h->qtd >= MAX_TURNOS)
    {
        printf("%sLimite de %d turnos atingido.%s\n", COR_VERMELHO, MAX_TURNOS, COR_RESET);
        return 0;
    }
    if (tipo_dado != DADO_D6 && tipo_dado != DADO_D20)
    {
        printf("%sDado invalido: use d6 ou d20.%s\n", COR_VERMELHO, COR_RESET);
        return 0;
    }

    c_atacante = combate_buscar(cs, n, atacante);
    c_alvo = combate_buscar(cs, n, alvo);
    if (c_atacante == NULL || c_alvo == NULL)
    {
        printf("%sAtacante ou alvo inexistente.%s\n", COR_VERMELHO, COR_RESET);
        return 0;
    }
    if (c_atacante->pv_atual <= 0 || c_alvo->pv_atual <= 0)
    {
        printf("%sAtacante e alvo precisam ter PV maior que zero.%s\n", COR_VERMELHO, COR_RESET);
        return 0;
    }
    if (c_atacante->pv_max <= 0 || c_alvo->pv_max <= 0 ||
        c_atacante->pv_atual > c_atacante->pv_max ||
        c_alvo->pv_atual > c_alvo->pv_max)
    {
        printf("%sOs PV atuais/maximos do atacante e do alvo sao invalidos.%s\n",
               COR_VERMELHO, COR_RESET);
        return 0;
    }

    if (origem == ORIGEM_MAGIA)
    {
        if (codigo_origem < 0 || codigo_origem >= qtd_catalogo_magias)
        {
            printf("%sMagia inexistente no catalogo.%s\n", COR_VERMELHO, COR_RESET);
            return 0;
        }
        if (!combate_possui_magia(c_atacante, codigo_origem))
        {
            printf("%sO atacante nao possui essa magia.%s\n", COR_VERMELHO, COR_RESET);
            return 0;
        }
        magia = &catalogo_magias[codigo_origem];
        if (!efeito_valido(magia->efeito))
        {
            printf("%sA magia possui um efeito invalido.%s\n", COR_VERMELHO, COR_RESET);
            return 0;
        }
        if (magia->alvo == 2)
        {
            printf("%sMagia com alvo \"Um objeto\" nao pode ser usada contra combatentes.%s\n",
                   COR_VERMELHO, COR_RESET);
            return 0;
        }
        if (magia->efeito != EFEITO_CURA && atacante == alvo)
        {
            printf("%sUm atacante nao pode atacar a si mesmo.%s\n", COR_VERMELHO, COR_RESET);
            return 0;
        }
        efeito = magia->efeito;
        base = combate_base_efeito(magia->dano_base, magia->valor_base);
        lados_extra = magia->dado_dano > 0 ? magia->dado_dano : magia->dado;
        qtd_extra = magia->qtd_dados;
    }
    else if (origem == ORIGEM_ITEM)
    {
        if (codigo_origem < 0 || codigo_origem >= qtd_catalogo_itens)
        {
            printf("%sItem inexistente no catalogo.%s\n", COR_VERMELHO, COR_RESET);
            return 0;
        }
        if (!combate_possui_item(c_atacante, codigo_origem))
        {
            printf("%sO atacante nao possui esse item.%s\n", COR_VERMELHO, COR_RESET);
            return 0;
        }
        item = &catalogo_itens[codigo_origem];
        efeito = item_efeito(item);
        if (!efeito_valido(efeito))
        {
            printf("%sO item nao possui um efeito utilizavel.%s\n",
                   COR_VERMELHO, COR_RESET);
            return 0;
        }
        base = combate_base_efeito(item->dano_base, item->valor_base);
        lados_extra = item->dado_dano > 0 ? item->dado_dano : item->dado;
        qtd_extra = 1;
        if (efeito == EFEITO_DANO &&
            ((item->tipo != ITEM_ARMA && item->tipo != ITEM_PARANORMAL) || base <= 0))
        {
            printf("%sPara causar dano, o item precisa ser arma/paranormal e ter dano_base maior que zero.%s\n",
                   COR_VERMELHO, COR_RESET);
            return 0;
        }
        if (efeito != EFEITO_CURA && atacante == alvo)
        {
            printf("%sEsse efeito nao pode ser aplicado ao proprio atacante.%s\n",
                   COR_VERMELHO, COR_RESET);
            return 0;
        }
    }
    else if (origem != ORIGEM_BASICO)
    {
        printf("%sOrigem de dano invalida.%s\n", COR_VERMELHO, COR_RESET);
        return 0;
    }
    else if (atacante == alvo)
    {
        printf("%sUm atacante nao pode atacar a si mesmo.%s\n", COR_VERMELHO, COR_RESET);
        return 0;
    }

    if (lados_extra > 0 && !dado_valido(lados_extra))
    {
        printf("%sDado de efeito invalido no cadastro.%s\n", COR_VERMELHO, COR_RESET);
        return 0;
    }

    pv_antes_atacante = c_atacante->pv_atual;
    pv_antes_alvo = c_alvo->pv_atual;
    valor_dado = dado_rolar(tipo_dado);

    if (origem == ORIGEM_BASICO)
    {
        quantidade = combate_resultado_dado(valor_dado, tipo_dado);
    }
    else
    {
        quantidade = combate_quantidade_efeito(valor_dado, tipo_dado,
                                               base, lados_extra, qtd_extra);
        if (quantidade < 0)
        {
            printf("%sNao foi possivel calcular o efeito cadastrado.%s\n",
                   COR_VERMELHO, COR_RESET);
            return 0;
        }
    }

    resultado = efeito_aplicar(efeito, quantidade,
                               &c_alvo->pv_atual, c_alvo->pv_max);

    turno = &h->turnos[h->qtd];
    turno->codigo_turno = h->proximo_codigo;
    turno->codigo_partida = codigo_partida;
    turno->data_hora = time(NULL);
    turno->codigo_atacante = atacante;
    turno->codigo_alvo = alvo;
    turno->valor_dado = valor_dado;
    turno->tipo_dado = tipo_dado;
    turno->efeito = efeito;
    turno->dano_total = resultado.dano;
    turno->pv_final_atacante = c_atacante->pv_atual;
    turno->pv_final_alvo = c_alvo->pv_atual;
    turno->status = TURNO_ATIVO;
    turno->origem_dano = origem;
    turno->codigo_origem = origem == ORIGEM_BASICO ? -1 : codigo_origem;
    turno->cura_total = resultado.cura;
    turno->pv_antes_atacante = pv_antes_atacante;
    turno->pv_antes_alvo = pv_antes_alvo;

    h->qtd++;
    h->proximo_codigo++;
    if (resultado.sem_pv)
        printf("%sEfeito %s registrado; nao altera PV.%s\n",
               COR_CIANO, efeito_nome(efeito), COR_RESET);
    return turno->codigo_turno;
}

int turno_cancelar(struct HistoricoTurnos *h, struct Combatente *cs, int n,
                   int codigo_turno)
{
    int i;
    struct TurnoCombate *turno = NULL;
    struct TurnoCombate *ultimo = NULL;
    struct Combatente *atacante;
    struct Combatente *alvo;

    if (h == NULL || cs == NULL)
        return 0;

    for (i = h->qtd - 1; i >= 0; i--)
    {
        if (h->turnos[i].codigo_turno == codigo_turno)
            turno = &h->turnos[i];
    }

    if (turno == NULL)
    {
        printf("%sTurno nao encontrado.%s\n", COR_VERMELHO, COR_RESET);
        return 0;
    }
    if (turno->status == TURNO_CANCELADO)
    {
        printf("%sEste turno ja esta cancelado.%s\n", COR_AMARELO, COR_RESET);
        return 0;
    }

    for (i = h->qtd - 1; i >= 0; i--)
    {
        if (h->turnos[i].codigo_partida == turno->codigo_partida &&
            h->turnos[i].status == TURNO_ATIVO)
        {
            ultimo = &h->turnos[i];
            break;
        }
    }
    if (ultimo == NULL || ultimo->codigo_turno != codigo_turno)
    {
        printf("%sSo o ultimo turno ativo da partida pode ser cancelado.%s\n",
               COR_VERMELHO, COR_RESET);
        return 0;
    }

    atacante = combate_buscar(cs, n, turno->codigo_atacante);
    alvo = combate_buscar(cs, n, turno->codigo_alvo);
    if (atacante != NULL)
        atacante->pv_atual = combate_aplicar_limite(turno->pv_antes_atacante, atacante->pv_max);
    if (alvo != NULL)
    {
        if (alvo == atacante)
            alvo->pv_atual = combate_aplicar_limite(turno->pv_antes_alvo, alvo->pv_max);
        else
            alvo->pv_atual = combate_aplicar_limite(turno->pv_antes_alvo, alvo->pv_max);
    }

    turno->status = TURNO_CANCELADO;
    turno->pv_final_atacante = turno->pv_antes_atacante;
    turno->pv_final_alvo = turno->pv_antes_alvo;
    printf("%sTurno %d cancelado e PV restaurado.%s\n",
           COR_AMARELO, codigo_turno, COR_RESET);
    return 1;
}

int turno_buscar(const struct HistoricoTurnos *h, int codigo_turno)
{
    int i;
    if (h == NULL)
        return -1;
    for (i = 0; i < h->qtd; i++)
    {
        if (h->turnos[i].codigo_turno == codigo_turno)
            return i;
    }
    return -1;
}

static const char *turno_origem_nome(int origem)
{
    if (origem == ORIGEM_MAGIA)
        return "MAGIA";
    if (origem == ORIGEM_ITEM)
        return "ITEM";
    return "BASICO";
}

static const char *turno_status_nome(int status)
{
    return status == TURNO_CANCELADO ? "CANCELADO" : "ATIVO";
}

void turno_listar(const struct HistoricoTurnos *h, int codigo_partida)
{
    int i;
    char data[30];

    if (h == NULL)
        return;

    printf("\n%s== Historico da partida %d ==%s\n", COR_CIANO, codigo_partida, COR_RESET);
    for (i = 0; i < h->qtd; i++)
    {
        const struct TurnoCombate *t = &h->turnos[i];
        struct tm *tempo;

        if (t->codigo_partida != codigo_partida)
            continue;

        tempo = localtime(&t->data_hora);
        if (tempo != NULL)
            strftime(data, sizeof(data), "%d/%m/%Y %H:%M:%S", tempo);
        else
            snprintf(data, sizeof(data), "data indisponivel");

        if (t->status == TURNO_CANCELADO)
            printf("%s", COR_CINZA);
        else
            printf("%s", COR_NEGRITO COR_CIANO);

        printf("Codigo %d | Partida %d | %s | A%d -> A%d | %s | dado d%d=%d",
               t->codigo_turno, t->codigo_partida, data,
               t->codigo_atacante, t->codigo_alvo,
               turno_origem_nome(t->origem_dano),
               t->tipo_dado,
               t->valor_dado);
        printf(" | Efeito %s", efeito_nome(t->efeito));
        if (t->cura_total > 0)
            printf(" | Cura %d", t->cura_total);
        else if (t->dano_total > 0 || t->efeito == EFEITO_DANO)
            printf(" | Dano %d", t->dano_total);
        else
            printf(" | Sem alteracao de PV");
        printf(" | PV atacante %s%d%s | PV alvo %s%d%s | %s",
               t->pv_final_atacante < 0 ? COR_VERMELHO : COR_VERDE,
               t->pv_final_atacante,
               COR_RESET,
               t->pv_final_alvo < 0 ? COR_VERMELHO : COR_VERDE,
               t->pv_final_alvo,
               COR_RESET,
               turno_status_nome(t->status));
        printf("%s\n", COR_RESET);
    }
}

int turno_salvar(const struct HistoricoTurnos *h, const char *arquivo)
{
    FILE *fp;
    if (h == NULL || arquivo == NULL)
        return 0;

    fp = fopen(arquivo, "wb");
    if (fp == NULL)
        return 0;
    if (fwrite(h, sizeof(*h), 1, fp) != 1)
    {
        fclose(fp);
        return 0;
    }
    fclose(fp);
    return 1;
}

int turno_carregar(struct HistoricoTurnos *h, const char *arquivo)
{
    FILE *fp;
    int valido;

    if (h == NULL || arquivo == NULL)
        return 0;
    fp = fopen(arquivo, "rb");
    if (fp == NULL)
        return 0;

    valido = fread(h, sizeof(*h), 1, fp) == 1;
    fclose(fp);
    if (!valido || h->qtd < 0 || h->qtd > MAX_TURNOS)
    {
        h->qtd = 0;
        h->proximo_codigo = 1;
        return 0;
    }
    return 1;
}

void turno_relatorio_txt(const struct HistoricoTurnos *h, const char *arquivo)
{
    FILE *fp;
    int i;
    char data[30];

    if (h == NULL || arquivo == NULL)
        return;
    fp = fopen(arquivo, "w");
    if (fp == NULL)
    {
        printf("%sNao foi possivel criar o relatorio.%s\n", COR_VERMELHO, COR_RESET);
        return;
    }

    fprintf(fp, "codigo;partida;data_hora;atacante;alvo;origem;codigo_origem;"
                "tipo_dado;dado;efeito;dano;cura;pv_atacante;pv_alvo;status\n");
    for (i = 0; i < h->qtd; i++)
    {
        const struct TurnoCombate *t = &h->turnos[i];
        struct tm *tempo = localtime(&t->data_hora);
        if (tempo != NULL)
            strftime(data, sizeof(data), "%d/%m/%Y %H:%M:%S", tempo);
        else
            snprintf(data, sizeof(data), "indisponivel");

        fprintf(fp, "%d;%d;%s;%d;%d;%s;%d;%d;%d;%d;%d;%d;%d;%d;%s\n",
                t->codigo_turno, t->codigo_partida, data,
                t->codigo_atacante, t->codigo_alvo,
                turno_origem_nome(t->origem_dano), t->codigo_origem,
                t->tipo_dado, t->valor_dado, t->efeito,
                t->dano_total, t->cura_total,
                t->pv_final_atacante, t->pv_final_alvo,
                turno_status_nome(t->status));
    }
    fclose(fp);
}
