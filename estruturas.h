#ifndef ESTRUTURAS_H
#define ESTRUTURAS_H

#include <stddef.h>

typedef struct Caixa {
    void *elem;
    struct Caixa *prox;
} Caixa;

typedef struct {
    Caixa *prim;
    Caixa *ult;
    size_t qtde;
} Lista;

typedef struct {
    Caixa *inic;
    Caixa *fim;
    size_t qtd;
} Fila;

typedef struct {
    Caixa *topo;
    size_t qtd;
} Pilha;

void *alocar(size_t tamanho);
void inicializa_lista(Lista *lista);
void inserir_elemento(Lista *lista, Caixa *anterior, void *elem);
void *remover_elemento(Lista *lista, Caixa *anterior);
void *procura_elemento(const Lista *lista, int id, int (*identificador)(const void *));
void CriaFila(Fila *fila);
void enfileira(Fila *fila, void *elem);
void *desemfileira(Fila *fila);
void push(Pilha *pilha, void *elem);
void *pop(Pilha *pilha);

#endif
