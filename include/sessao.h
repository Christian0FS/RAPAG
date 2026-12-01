#ifndef SESSAO_H
#define SESSAO_H
#include "modelos.h"
#include "personagem.h"
#include "monstros.h"


void relatorioSessao(const struct Personagem p[], int totalP,
                     const struct Monstro m[], int totalM,
                     int sessaoAtiva);



#endif 