#ifndef ESTRUTURAS_H
#define ESTRUTURAS_H

#include <stddef.h>

#define LIMITE_SALA 10

typedef struct {
    int id;
    char titulo[101];
    int duracao;
    char classificacao[21];
} DadosFilme;

typedef struct {
    int id;
    int filme;
    char horario[31];
    int sala;
    int linhas;
    int colunas;
    int preco;
} DadosSessao;

typedef struct {
    DadosSessao dados;
    int ocupados[LIMITE_SALA][LIMITE_SALA];
} Sessao;

typedef struct {
    int linha;
    int coluna;
    int meia;
} DadosAssento;

typedef struct {
    int id;
    int sessao;
    char cliente[101];
    int quantidade;
    int total;
} DadosReserva;

typedef struct cxFilme {
    DadosFilme elem;
    struct cxFilme *prox;
} CaixaFilme;

typedef struct {
    CaixaFilme *prim;
    CaixaFilme *ult;
    size_t qtde;
} ListaFilmes;

typedef struct cxSessao {
    Sessao elem;
    struct cxSessao *prox;
} CaixaSessao;

typedef struct {
    CaixaSessao *prim;
    CaixaSessao *ult;
    size_t qtde;
} ListaSessoes;

typedef struct cxAssento {
    DadosAssento elem;
    struct cxAssento *prox;
} CaixaAssento;

typedef struct {
    CaixaAssento *prim;
    CaixaAssento *ult;
    size_t qtde;
} ListaAssentos;

typedef struct {
    CaixaAssento *inic;
    CaixaAssento *fim;
    size_t qtd;
} FilaAssentos;

typedef struct {
    DadosReserva dados;
    ListaAssentos assentos;
} Reserva;

typedef struct cxReserva {
    Reserva elem;
    struct cxReserva *prox;
} CaixaReserva;

typedef struct {
    CaixaReserva *topo;
    size_t qtd;
} PilhaReservas;

void *alocar(size_t tamanho);
void inicializa_lista_filme(ListaFilmes *lista);
DadosFilme *inserir_elemento_filme(ListaFilmes *lista, CaixaFilme *anterior, DadosFilme elem);
void remover_elemento_filme(ListaFilmes *lista, CaixaFilme *anterior);
void inicializa_lista_sessao(ListaSessoes *lista);
Sessao *inserir_elemento_sessao(ListaSessoes *lista, CaixaSessao *anterior, Sessao elem);
void remover_elemento_sessao(ListaSessoes *lista, CaixaSessao *anterior);
void inicializa_lista_assento(ListaAssentos *lista);
DadosAssento *inserir_elemento_assento(ListaAssentos *lista, CaixaAssento *anterior, DadosAssento elem);
void remover_elemento_assento(ListaAssentos *lista, CaixaAssento *anterior);
DadosFilme *procura_elemento_filme(const ListaFilmes *lista, int id);
Sessao *procura_elemento_sessao(const ListaSessoes *lista, int id);
void CriaFila(FilaAssentos *fila);
void enfileira(FilaAssentos *fila, DadosAssento elem);
int desemfileira(FilaAssentos *fila, DadosAssento *elem);
void push(PilhaReservas *pilha, Reserva elem);
int pop(PilhaReservas *pilha, Reserva *elem);

#endif
