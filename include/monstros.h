#ifndef MONSTRO_H
#define MONSTRO_H

#include <stdio.h>
#include <string.h>
#include "modelos.h"
//#include "magias.h"


struct Monstro mosntro(void) {
    struct Monstro m = {0};
    //Re_magia();
    //char linha[500];

   printf("Nome do personagem: ");
    fgets(m.nome, sizeof m.nome, stdin);
    m.nome[strcspn(m.nome, "\n")] = '\0';
    m.vivo = 1;
/* 
    printf("Escolha 5 magias entre as apresentadas");
    scanf("%d", p.qtd_magias);
    for(int i = 0; i < p.qtd_magias; i++){
        
    } */



    printf("\nNome: %s\n", m.nome);
    printf("Status: %s\n", m.vivo ? "Vivo" : "Morto");

    /* FILE *arq = fopen("../storage/personagem.txt", "r,a");
    if (arq == NULL) {
        printf("Erro ao abrir o arquivo.\n");
        return p;
    }

    fprintf(arq, "Nome: %s\n", p.nome);
    fprintf(arq, "Status: %s\n\n", p.vivo ? "Vivo" : "Morto");
    fclose(arq);

    printf("Dados salvos em personagem.txt\n");
     */
    return m;
}

#endif