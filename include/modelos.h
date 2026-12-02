#ifndef MODELOS_H
#define MODELOS_H

struct dados{
    char nome[30];
    int tipo;               
    int circulo;            
    int conjuracao;         
    int alvo;               
    int efeito;             
    int valor_base;         
    int dado; 
};

struct objetos{
    char nome[30];
    int tipo;              
    int efeito;            
    int valor_base;         
    int dado;               
};

#endif
