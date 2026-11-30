#ifndef MODELOS_H
#define MODELOS_H

struct Personagem {
    char nome[50];
    char linha_magia[500];
    int qtd_magias;
    int vivo;   // 1 = vivo, 0 = morto
};
struct Monstro  {
    char nome[50];
    char linha_magia[500];
    int qtd_magias;
    int vivo;   // 1 = vivo, 0 = morto
};


#endif