#include "raiz.h"

/* Quantidade maxima de magias copiadas para o catalogo usado pelo combate. */
#define MAX_CATALOGO_MAGIAS 100
/* Quantidade maxima de itens copiados para o catalogo usado pelo combate. */
#define MAX_CATALOGO_ITENS 100
/* Maior quantidade de dados de dano aceita em um unico efeito. */
#define MAX_DADOS_EFEITO 100

/* Copia local do catalogo de magias validado ao registrar turnos. */
static struct dados catalogo_magias[MAX_CATALOGO_MAGIAS];
/* Copia local do catalogo de itens validado ao registrar turnos. */
static struct objetos catalogo_itens[MAX_CATALOGO_ITENS];
/* Quantidade de entradas validas atualmente carregadas em cada catalogo. */
static int qtd_catalogo_magias = 0;
static int qtd_catalogo_itens = 0;

/* Procura um combatente pelo codigo e retorna NULL quando nao existe. */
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

/* Verifica se a ficha do atacante contem o indice da magia escolhido. */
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

/* Verifica se a ficha do atacante contem o indice do item escolhido. */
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

/* Mantem os PV dentro do intervalo permitido ao restaurar um turno. */
static int combate_aplicar_limite(int pv, int pv_max)
{
    if (pv < 0)
        return 0;
    if (pv > pv_max)
        return pv_max;
    return pv;
}

/* Atualiza a copia do catalogo de magias usada para validar turnos. */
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

/* Atualiza a copia do catalogo de itens usada para validar turnos. */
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

/* Aceita somente dados de dano entre d4 e d12 definidos para efeitos. */
static int combate_dado_dano_valido(int lados)
{
    return lados == DADO_D4 || lados == DADO_D6 ||
           lados == DADO_D8 || lados == DADO_D10 || lados == DADO_D12;
}

/* Escolhe d100 para magia de circulo 4 e d20 para os demais circulos. */
static int combate_tipo_dado_magia(const struct dados *magia)
{
    return magia != NULL && magia->circulo == 4 ? DADO_D100 : DADO_D20;
}

/* Escolhe d100 para arma lendaria e d20 para os outros itens. */
static int combate_tipo_dado_item(const struct objetos *item)
{
    return item != NULL && item->tipo == ITEM_ARMA && item->lendaria
               ? DADO_D100
               : DADO_D20;
}

/* Converte o resultado do dado de ataque em erro, acerto parcial ou critico. */
static int combate_classificar_ataque(int resultado, int tipo_dado)
{
    /* No d100: 1-5 erra, 6-25 causa metade, 26-94 causa dano normal, 95-100 dobra. */
    if (tipo_dado == DADO_D100)
    {
        if (resultado <= 5)
            return ATAQUE_ERRO;
        if (resultado <= 25)
            return ATAQUE_MEIO_DANO;
        if (resultado <= 94)
            return ATAQUE_ACERTO;
        return ATAQUE_CRITICO;
    }

    if (resultado <= 5)
        return ATAQUE_ERRO;
    if (resultado <= 10)
        return ATAQUE_MEIO_DANO;
    if (resultado == 20)
        return ATAQUE_CRITICO;
    return ATAQUE_ACERTO;
}

/* Prefere dano_base quando definido e usa valor_base como compatibilidade. */
static int combate_base_efeito(int dano_base, int valor_base)
{
    if (dano_base != 0)
        return dano_base > 0 ? dano_base : 0;
    return valor_base > 0 ? valor_base : 0;
}

/* Rola a quantidade de dados de dano e soma o resultado ao valor base. */
static int combate_rolar_dano(int base, int lados, int quantidade)
{
    int total_rolado = 0;
    int i;

    if (base < 0 || quantidade < 0 || quantidade > MAX_DADOS_EFEITO)
        return -1;
    if (quantidade > 0 && !combate_dado_dano_valido(lados))
        return -1;

    for (i = 0; i < quantidade; i++)
        total_rolado += dado_rolar_visual(lados);
    return efeito_quantidade(base, quantidade > 0 ? lados : 0, total_rolado);
}

/* Aplica ao dano os modificadores de erro, meio dano ou acerto critico. */
static int combate_resolver_dano(int resultado_ataque, int base,
                                 int lados, int quantidade)
{
    int dano;

    if (resultado_ataque == ATAQUE_ERRO)
        return 0;
    /* O resultado do ataque modifica o total de dano (dano-base + dados). */
    dano = combate_rolar_dano(base, lados, quantidade);
    if (dano < 0)
        return -1;
    if (resultado_ataque == ATAQUE_MEIO_DANO)
        dano /= 2;
    else if (resultado_ataque == ATAQUE_CRITICO)
        dano *= 2;
    return dano;
}

/* Rola o teste d20 e calcula dano de um ataque basico. */
int calcular_dano_basico(int dado_dano)
{
    int ataque;

    if (!combate_dado_dano_valido(dado_dano))
        return -1;
    ataque = combate_classificar_ataque(dado_rolar_visual(DADO_D20), DADO_D20);
    return combate_resolver_dano(ataque, 0, dado_dano, 1);
}

/* Rola o teste de ataque apropriado e calcula o dano da magia. */
int calcular_dano_magia(const struct dados *magia, int dado_dano_padrao)
{
    int ataque;

    if (magia == NULL)
        return -1;
    (void)dado_dano_padrao;
    ataque = combate_classificar_ataque(
        dado_rolar_visual(combate_tipo_dado_magia(magia)),
        combate_tipo_dado_magia(magia));
    return combate_resolver_dano(
        ataque, combate_base_efeito(magia->dano_base, magia->valor_base),
        0, 0);
}

/* Rola o teste de ataque apropriado e calcula o dano ou efeito do item. */
int calcular_dano_item(const struct objetos *item, int dado_dano_padrao)
{
    int ataque;
    int lados;
    int quantidade;

    if (item == NULL)
        return -1;
    lados = item->dado_dano > 0 ? item->dado_dano : item->dado;
    quantidade = item->qtd_dados;
    if (lados <= 0 && combate_dado_dano_valido(dado_dano_padrao))
    {
        lados = dado_dano_padrao;
        quantidade = 1;
    }
    if (quantidade <= 0 && lados > 0)
        quantidade = 1;
    ataque = combate_classificar_ataque(
        dado_rolar_visual(combate_tipo_dado_item(item)),
        combate_tipo_dado_item(item));
    return combate_resolver_dano(
        ataque, combate_base_efeito(item->dano_base, item->valor_base),
        lados, quantidade);
}

/* Valida uma acao, calcula dano/cura, atualiza PV e grava o turno no historico. */
int turno_registrar(struct HistoricoTurnos *h, struct Combatente *cs, int n,
                    int codigo_partida, int atacante, int alvo,
                    int origem, int codigo_origem, int dado_dano_padrao)
{
    struct Combatente *c_atacante;
    struct Combatente *c_alvo;
    struct TurnoCombate *turno;
    const struct dados *magia = NULL;
    const struct objetos *item = NULL;
    int valor_dado = 0;
    int tipo_dado = 0;
    int efeito = EFEITO_DANO;
    int quantidade = 0;
    int base = 0;
    int lados_dano = 0;
    int qtd_dados_dano = 0;
    int resultado_ataque = ATAQUE_NAO_APLICAVEL;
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
        lados_dano = 0;
        qtd_dados_dano = 0;
        if (efeito == EFEITO_DANO && base <= 0 &&
            (lados_dano <= 0 || qtd_dados_dano <= 0))
        {
            printf("%sA magia nao possui dano-base nem dados de dano configurados.%s\n",
                   COR_VERMELHO, COR_RESET);
            return 0;
        }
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
        lados_dano = item->dado_dano > 0 ? item->dado_dano : item->dado;
        qtd_dados_dano = item->qtd_dados;
        if (lados_dano > 0 && qtd_dados_dano <= 0)
            qtd_dados_dano = 1;
        if (efeito == EFEITO_DANO &&
            ((item->tipo != ITEM_ARMA && item->tipo != ITEM_PARANORMAL) ||
             (base <= 0 && (lados_dano <= 0 || qtd_dados_dano <= 0))))
        {
            printf("%sPara causar dano, o item precisa ser arma/paranormal e ter dano-base ou dados de dano.%s\n",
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
    else
    {
        lados_dano = dado_dano_padrao;
        qtd_dados_dano = 1;
    }

    if (qtd_dados_dano > MAX_DADOS_EFEITO ||
        (qtd_dados_dano > 0 && !combate_dado_dano_valido(lados_dano)))
    {
        printf("%sDados de dano invalidos no cadastro; use d4, d6, d8, d10 ou d12.%s\n",
               COR_VERMELHO, COR_RESET);
        return 0;
    }

    pv_antes_atacante = c_atacante->pv_atual;
    pv_antes_alvo = c_alvo->pv_atual;
    if (efeito == EFEITO_DANO)
    {
        tipo_dado = origem == ORIGEM_MAGIA
                        ? combate_tipo_dado_magia(magia)
                        : (origem == ORIGEM_ITEM
                               ? combate_tipo_dado_item(item)
                               : DADO_D20);
        valor_dado = dado_rolar_visual(tipo_dado);
        resultado_ataque = combate_classificar_ataque(valor_dado, tipo_dado);
        quantidade = combate_resolver_dano(resultado_ataque, base,
                                            lados_dano, qtd_dados_dano);
        if (origem == ORIGEM_BASICO &&
            resultado_ataque != ATAQUE_ERRO &&
            c_atacante->ataque >= 1 &&
            c_atacante->ataque <= 10)
        {
            quantidade += c_atacante->ataque;
        }
    }
    else if (efeito == EFEITO_CURA)
    {
        quantidade = combate_rolar_dano(base, lados_dano, qtd_dados_dano);
    }
    if (quantidade < 0)
    {
        printf("%sNao foi possivel calcular o efeito cadastrado.%s\n",
               COR_VERMELHO, COR_RESET);
        return 0;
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
    turno->dado_dano = lados_dano;
    turno->qtd_dados_dano = qtd_dados_dano;
    turno->resultado_ataque = resultado_ataque;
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

/* Registra dano ou cura digitados, sem rolar dados, preservando PV anteriores. */
int turno_registrar_manual(struct HistoricoTurnos *h, struct Combatente *cs, int n,
                           int codigo_partida, int codigo_atacante, int codigo_alvo,
                           int efeito, int quantidade)
{
    struct Combatente *atacante;
    struct Combatente *alvo;
    struct TurnoCombate *turno;
    struct ResultadoEfeito resultado;
    int pv_antes_atacante;
    int pv_antes_alvo;

    if (h == NULL || cs == NULL || n <= 0 ||
        (efeito != EFEITO_DANO && efeito != EFEITO_CURA) || quantidade < 0)
        return 0;
    if (h->qtd >= MAX_TURNOS)
    {
        printf("%sLimite de %d turnos atingido.%s\n",
               COR_VERMELHO, MAX_TURNOS, COR_RESET);
        return 0;
    }

    atacante = combate_buscar(cs, n, codigo_atacante);
    alvo = combate_buscar(cs, n, codigo_alvo);
    if (atacante == NULL || alvo == NULL ||
        atacante->pv_atual <= 0 || alvo->pv_atual <= 0 ||
        atacante->pv_max <= 0 || alvo->pv_max <= 0 ||
        atacante->pv_atual > atacante->pv_max ||
        alvo->pv_atual > alvo->pv_max)
    {
        printf("%sCombatente ou PV invalido para a acao manual.%s\n",
               COR_VERMELHO, COR_RESET);
        return 0;
    }
    if (efeito == EFEITO_DANO && atacante == alvo)
    {
        printf("%sNao e possivel aplicar dano manual ao proprio atacante.%s\n",
               COR_VERMELHO, COR_RESET);
        return 0;
    }

    pv_antes_atacante = atacante->pv_atual;
    pv_antes_alvo = alvo->pv_atual;
    resultado = efeito_aplicar(efeito, quantidade,
                               &alvo->pv_atual, alvo->pv_max);

    turno = &h->turnos[h->qtd];
    memset(turno, 0, sizeof(*turno));
    turno->codigo_turno = h->proximo_codigo;
    turno->codigo_partida = codigo_partida;
    turno->data_hora = time(NULL);
    turno->codigo_atacante = codigo_atacante;
    turno->codigo_alvo = codigo_alvo;
    turno->tipo_dado = 0;
    turno->resultado_ataque = ATAQUE_NAO_APLICAVEL;
    turno->efeito = efeito;
    turno->dano_total = resultado.dano;
    turno->pv_final_atacante = atacante->pv_atual;
    turno->pv_final_alvo = alvo->pv_atual;
    turno->status = TURNO_ATIVO;
    turno->origem_dano = ORIGEM_MANUAL;
    turno->codigo_origem = -1;
    turno->cura_total = resultado.cura;
    turno->pv_antes_atacante = pv_antes_atacante;
    turno->pv_antes_alvo = pv_antes_alvo;
    h->qtd++;
    h->proximo_codigo++;
    return turno->codigo_turno;
}

/* Reverte somente o ultimo turno ativo e restaura os PV registrados antes dele. */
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

/* Localiza no historico a posicao do codigo de turno informado. */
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

/* Retorna o rotulo da origem que deve aparecer nos relatorios de turnos. */
static const char *turno_origem_nome(int origem)
{
    if (origem == ORIGEM_MAGIA)
        return "MAGIA";
    if (origem == ORIGEM_ITEM)
        return "ITEM";
    if (origem == ORIGEM_MANUAL)
        return "MANUAL";
    return "BASICO";
}

/* Converte o estado interno do turno no rotulo apresentado ao usuario. */
static const char *turno_status_nome(int status)
{
    return status == TURNO_CANCELADO ? "CANCELADO" : "ATIVO";
}

/* Converte o resultado de ataque no texto do historico e do relatorio. */
static const char *turno_resultado_ataque_nome(int resultado)
{
    switch (resultado)
    {
    case ATAQUE_ERRO:
        return "ERRO";
    case ATAQUE_MEIO_DANO:
        return "MEIO DANO";
    case ATAQUE_ACERTO:
        return "ACERTO";
    case ATAQUE_CRITICO:
        return "CRITICO";
    default:
        return "NAO APLICAVEL";
    }
}

/* Exibe todos os turnos da partida, incluindo dados, efeitos e PV finais. */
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

        printf("Codigo %d | Partida %d | %s | A%d -> A%d | %s",
               t->codigo_turno, t->codigo_partida, data,
               t->codigo_atacante, t->codigo_alvo,
               turno_origem_nome(t->origem_dano));
        if (t->tipo_dado == DADO_D20 || t->tipo_dado == DADO_D100)
            printf(" | Ataque d%d=%d (%s)", t->tipo_dado, t->valor_dado,
                   turno_resultado_ataque_nome(t->resultado_ataque));
        else
            printf(" | Sem teste de acerto");
        if (t->qtd_dados_dano > 0)
            printf(" | Dados de dano %dd%d", t->qtd_dados_dano, t->dado_dano);
        printf(" | Efeito %s", efeito_nome(t->efeito));
        if (t->cura_total > 0)
            printf(" | Cura %d", t->cura_total);
        else if (t->dano_total > 0 || t->efeito == EFEITO_DANO)
            printf(" | Dano %d", t->dano_total);
        else
            printf(" | Sem alteracao de PV");
        printf(" | PV atacante %s%d%s | PV alvo %s%d%s | %s",
               t->pv_final_atacante <= 0 ? COR_VERMELHO : COR_VERDE,
               t->pv_final_atacante,
               COR_RESET,
               t->pv_final_alvo <= 0 ? COR_VERMELHO : COR_VERDE,
               t->pv_final_alvo,
               COR_RESET,
               turno_status_nome(t->status));
        printf("%s\n", COR_RESET);
    }
}

/* Grava a estrutura inteira do historico em formato binario. */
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

/* Le o historico binario e rejeita contagens fora dos limites suportados. */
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

/* Exporta o historico para um arquivo textual com colunas separadas por ';'. */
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
                "tipo_dado_ataque;valor_dado_ataque;resultado_ataque;"
                "qtd_dados_dano;dado_dano;"
                "efeito;dano;cura;pv_atacante;pv_alvo;status\n");
    for (i = 0; i < h->qtd; i++)
    {
        const struct TurnoCombate *t = &h->turnos[i];
        struct tm *tempo = localtime(&t->data_hora);
        if (tempo != NULL)
            strftime(data, sizeof(data), "%d/%m/%Y %H:%M:%S", tempo);
        else
            snprintf(data, sizeof(data), "indisponivel");

        fprintf(fp, "%d;%d;%s;%d;%d;%s;%d;%d;%d;%d;%d;%d;%d;%d;%d;%d;%d;%s\n",
                t->codigo_turno, t->codigo_partida, data,
                t->codigo_atacante, t->codigo_alvo,
                turno_origem_nome(t->origem_dano), t->codigo_origem,
                t->tipo_dado,
                t->tipo_dado > 0 ? t->valor_dado : 0,
                t->resultado_ataque, t->qtd_dados_dano, t->dado_dano, t->efeito,
                t->dano_total, t->cura_total,
                t->pv_final_atacante, t->pv_final_alvo,
                turno_status_nome(t->status));
    }
    fclose(fp);
}
