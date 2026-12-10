#include "estruturas.h"

#include <ctype.h>
#include <fcntl.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <io.h>
#include <sys/stat.h>
#include <windows.h>
#define open _open
#define read _read
#define write _write
#define close _close
#define MODO_BINARIO O_BINARY
#define PERMISSAO (_S_IREAD | _S_IWRITE)
#else
#include <unistd.h>
#define MODO_BINARIO 0
#define PERMISSAO 0666
#endif

#define LIMITE_SALA 10
#define LIMITE_REAIS 10000
#define ARQUIVO "cinema.dat"
#define ARQUIVO_TEMPORARIO "cinema.tmp"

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

typedef struct {
    DadosReserva dados;
    Lista assentos;
} Reserva;

static int ler_texto(const char *mensagem, char *texto, size_t tamanho)
{
    char linha[256];
    for (;;) {
        printf("%s", mensagem);
        fflush(stdout);
        if (!fgets(linha, sizeof linha, stdin))
            return 0;

        size_t comprimento = strcspn(linha, "\r\n");
        if (linha[comprimento] == '\0' && !feof(stdin)) {
            int caractere;
            while ((caractere = getchar()) != '\n' && caractere != EOF) {
            }
        } else if (comprimento > 0 && comprimento < tamanho) {
            linha[comprimento] = '\0';
            if (strspn(linha, " \t") < comprimento) {
                strcpy(texto, linha);
                return 1;
            }
        }
        printf("Digite de 1 a %zu caracteres.\n", tamanho - 1);
    }
}

static int ler_inteiro(const char *mensagem, int minimo, int maximo, int *numero)
{
    char texto[32];
    while (ler_texto(mensagem, texto, sizeof texto)) {
        char *fim;
        errno = 0;
        long valor = strtol(texto, &fim, 10);
        if (fim != texto && !errno && valor >= minimo && valor <= maximo &&
            fim[strspn(fim, " \t")] == '\0') {
            *numero = (int)valor;
            return 1;
        }
        printf("Digite um inteiro entre %d e %d.\n", minimo, maximo);
    }
    return 0;
}

static int ler_preco(int *preco)
{
    char texto[32];
    while (ler_texto("Preco (R$): ", texto, sizeof texto)) {
        char *fim;
        errno = 0;
        long reais = strtol(texto, &fim, 10);
        const char *inicio = texto + strspn(texto, " \t");
        if (isdigit((unsigned char)*inicio) && !errno && reais <= LIMITE_REAIS) {
            int centavos = 0;
            if (*fim == ',' || *fim == '.') {
                fim++;
                if (!isdigit((unsigned char)*fim)) {
                    puts("Preco invalido.");
                    continue;
                }
                centavos = 10 * (*fim++ - '0');
                if (isdigit((unsigned char)*fim))
                    centavos += *fim++ - '0';
            }
            if (*fim == '\0' && (reais > 0 || centavos > 0)) {
                *preco = (int)reais * 100 + centavos;
                return 1;
            }
        }
        puts("Preco invalido. Exemplo: 20,50.");
    }
    return 0;
}


static int id_filme(const void *elem)
{
    return ((const DadosFilme *)elem)->id;
}

static int id_sessao(const void *elem)
{
    return ((const Sessao *)elem)->dados.id;
}

static DadosFilme *buscar_filme(const Lista *filmes, int id)
{
    return procura_elemento(filmes, id, id_filme);
}

static Sessao *buscar_sessao(const Lista *sessoes, int id)
{
    return procura_elemento(sessoes, id, id_sessao);
}

static int ler_filme(DadosFilme *filme)
{
    return ler_texto("Titulo: ", filme->titulo, sizeof filme->titulo) &&
           ler_inteiro("Duracao em minutos: ", 1, INT_MAX, &filme->duracao) &&
           ler_texto("Classificacao indicativa: ", filme->classificacao,
                     sizeof filme->classificacao);
}

static void mostrar_filme(const DadosFilme *filme)
{
    printf("Filme %d | %s | %d min | Classificacao: %s\n", filme->id,
           filme->titulo, filme->duracao, filme->classificacao);
}

static void cadastrar_filme(Lista *filmes)
{
    int ultimo = filmes->qtde ? id_filme(filmes->prim->prox->elem) : 0;
    if (ultimo == INT_MAX) {
        puts("Limite de filmes atingido.");
        return;
    }
    DadosFilme dados = {0};
    if (ler_filme(&dados)) {
        DadosFilme *filme = alocar(sizeof *filme);
        dados.id = ultimo + 1;
        *filme = dados;
        inserir_elemento(filmes, filmes->prim, filme);
        mostrar_filme(filme);
    }
}

static int comparar_titulos(const char *a, const char *b)
{
    while (*a && tolower((unsigned char)*a) == tolower((unsigned char)*b)) {
        a++;
        b++;
    }
    return tolower((unsigned char)*a) - tolower((unsigned char)*b);
}

static void insertion_sort_filmes(DadosFilme *ordem[], size_t qtde)
{
    for (size_t i = 1; i < qtde; i++) {
        DadosFilme *filme = ordem[i];
        size_t j = i;
        while (j > 0 && comparar_titulos(ordem[j - 1]->titulo, filme->titulo) > 0) {
            ordem[j] = ordem[j - 1];
            j--;
        }
        ordem[j] = filme;
    }
}

static void listar_filmes(const Lista *filmes)
{
    if (!filmes->qtde) {
        puts("Nenhum filme cadastrado.");
        return;
    }
    DadosFilme **ordem = alocar(filmes->qtde * sizeof *ordem);
    size_t i = 0;
    for (Caixa *caixa = filmes->prim->prox; caixa; caixa = caixa->prox) {
        ordem[i++] = caixa->elem;
    }
    insertion_sort_filmes(ordem, filmes->qtde);
    for (i = 0; i < filmes->qtde; i++) {
        mostrar_filme(ordem[i]);
    }
    free(ordem);
}

static DadosFilme *escolher_filme(const Lista *filmes)
{
    int id;
    if (!ler_inteiro("ID do filme: ", 1, INT_MAX, &id)) {
        return NULL;
    }
    DadosFilme *filme = buscar_filme(filmes, id);
    if (!filme) {
        puts("Filme nao encontrado.");
    }
    return filme;
}

static void consultar_filme(const Lista *filmes)
{
    DadosFilme *filme = escolher_filme(filmes);
    if (filme) {
        mostrar_filme(filme);
    }
}

static void atualizar_filme(const Lista *filmes)
{
    DadosFilme *filme = escolher_filme(filmes);
    if (filme) {
        DadosFilme dados = *filme;
        if (ler_filme(&dados)) {
            *filme = dados;
            puts("Filme atualizado.");
        }
    }
}

static void mostrar_valor(long long centavos)
{
    printf("R$ %lld,%02lld", centavos / 100, centavos % 100);
}

static void mostrar_sessao(const Lista *filmes, const Sessao *sessao)
{
    const DadosSessao *dados = &sessao->dados;
    printf("Sessao %d | %s | %s | Sala %d | ", dados->id,
           buscar_filme(filmes, dados->filme)->titulo, dados->horario, dados->sala);
    mostrar_valor(dados->preco);
    putchar('\n');
}

static void cadastrar_sessao(const Lista *filmes, Lista *sessoes)
{
    if (!filmes->qtde) {
        puts("Cadastre um filme primeiro.");
        return;
    }
    int ultimo = sessoes->qtde ? id_sessao(sessoes->prim->prox->elem) : 0;
    if (ultimo == INT_MAX) {
        puts("Limite de sessoes atingido.");
        return;
    }
    listar_filmes(filmes);
    DadosFilme *filme = escolher_filme(filmes);
    if (!filme) {
        return;
    }
    DadosSessao dados = {0};
    if (!ler_texto("Horario: ", dados.horario, sizeof dados.horario) ||
        !ler_inteiro("Numero da sala: ", 1, INT_MAX, &dados.sala) ||
        !ler_inteiro("Fileiras: ", 1, LIMITE_SALA, &dados.linhas) ||
        !ler_inteiro("Assentos por fileira: ", 1, LIMITE_SALA, &dados.colunas) ||
        !ler_preco(&dados.preco)) {
        return;
    }
    dados.id = ultimo + 1;
    dados.filme = filme->id;
    Sessao *sessao = alocar(sizeof *sessao);
    *sessao = (Sessao){ .dados = dados };
    inserir_elemento(sessoes, sessoes->prim, sessao);
    mostrar_sessao(filmes, sessao);
}

static void listar_sessoes(const Lista *filmes, const Lista *sessoes)
{
    if (!sessoes->qtde) {
        puts("Nenhuma sessao cadastrada.");
    }
    for (Caixa *caixa = sessoes->prim->prox; caixa; caixa = caixa->prox) {
        mostrar_sessao(filmes, caixa->elem);
    }
}

static Sessao *escolher_sessao(const Lista *filmes, const Lista *sessoes)
{
    listar_sessoes(filmes, sessoes);
    int id;
    if (!sessoes->qtde || !ler_inteiro("ID da sessao: ", 1, INT_MAX, &id)) {
        return NULL;
    }
    Sessao *sessao = buscar_sessao(sessoes, id);
    if (!sessao) {
        puts("Sessao nao encontrada.");
    }
    return sessao;
}

static int total_ocupados(const Sessao *sessao)
{
    int ocupados = 0;
    for (int linha = 0; linha < sessao->dados.linhas; linha++) {
        for (int coluna = 0; coluna < sessao->dados.colunas; coluna++) {
            ocupados += sessao->ocupados[linha][coluna];
        }
    }
    return ocupados;
}

static void mostrar_sala(const Sessao *sessao)
{
    printf("   ");
    for (int coluna = 1; coluna <= sessao->dados.colunas; coluna++) {
        printf("%3d", coluna);
    }
    putchar('\n');
    for (int linha = 0; linha < sessao->dados.linhas; linha++) {
        printf("%c  ", 'A' + linha);
        for (int coluna = 0; coluna < sessao->dados.colunas; coluna++) {
            printf("%3c", sessao->ocupados[linha][coluna] ? 'X' : '.');
        }
        putchar('\n');
    }
    puts(". livre | X ocupado");
}

static int assento_na_sessao(const Sessao *sessao, int linha, int coluna)
{
    return linha >= 0 && linha < sessao->dados.linhas &&
           coluna >= 0 && coluna < sessao->dados.colunas;
}

static int ja_selecionado(const Fila *fila, int linha, int coluna)
{
    for (Caixa *caixa = fila->inic->prox; caixa; caixa = caixa->prox) {
        DadosAssento *assento = caixa->elem;
        if (assento->linha == linha && assento->coluna == coluna) {
            return 1;
        }
    }
    return 0;
}

static int ler_assento(const Sessao *sessao, const Fila *fila, DadosAssento *dados)
{
    char codigo[16];
    while (ler_texto("Assento (ex.: A1): ", codigo, sizeof codigo)) {
        char *fim;
        int linha = toupper((unsigned char)codigo[0]) - 'A';
        long numero = strtol(codigo + 1, &fim, 10);
        if (!isdigit((unsigned char)codigo[1]) || *fim || numero < 1 ||
            numero > LIMITE_SALA || !assento_na_sessao(sessao, linha, (int)numero - 1)) {
            puts("Assento invalido.");
            continue;
        }
        int coluna = (int)numero - 1;
        if (sessao->ocupados[linha][coluna]) {
            puts("Assento ocupado.");
            continue;
        }
        if (ja_selecionado(fila, linha, coluna)) {
            puts("Assento ja selecionado neste pedido.");
            continue;
        }
        dados->linha = linha;
        dados->coluna = coluna;
        return ler_inteiro("Meia-entrada? (1 sim, 0 nao): ", 0, 1, &dados->meia);
    }
    return 0;
}

static int valor_assento(const Sessao *sessao, const DadosAssento *assento)
{
    int preco = sessao->dados.preco;
    return assento->meia ? (preco + 1) / 2 : preco;
}

static void comprovante(const Lista *filmes, const Lista *sessoes, const Reserva *reserva)
{
    const DadosReserva *dados = &reserva->dados;
    Sessao *sessao = buscar_sessao(sessoes, dados->sessao);
    printf("\nComprovante da reserva %d | Cliente: %s\n", dados->id, dados->cliente);
    mostrar_sessao(filmes, sessao);
    for (Caixa *caixa = reserva->assentos.prim->prox; caixa; caixa = caixa->prox) {
        DadosAssento *assento = caixa->elem;
        printf("%c%d | %s | ", 'A' + assento->linha, assento->coluna + 1,
               assento->meia ? "Meia" : "Inteira");
        mostrar_valor(valor_assento(sessao, assento));
        putchar('\n');
    }
    printf("Total (%d assentos): ", dados->quantidade);
    mostrar_valor(dados->total);
    putchar('\n');
}

static void reservar(const Lista *filmes, const Lista *sessoes, Pilha *reservas,
                     int *ultimo_id)
{
    if (*ultimo_id == INT_MAX) {
        puts("Limite de reservas atingido.");
        return;
    }
    Sessao *sessao = escolher_sessao(filmes, sessoes);
    if (!sessao) {
        return;
    }
    mostrar_sala(sessao);
    int livres = sessao->dados.linhas * sessao->dados.colunas - total_ocupados(sessao);
    if (!livres) {
        puts("Sessao lotada.");
        return;
    }
    DadosReserva dados = {0};
    if (!ler_texto("Nome do cliente: ", dados.cliente, sizeof dados.cliente) ||
        !ler_inteiro("Quantidade de assentos: ", 1, livres, &dados.quantidade)) {
        return;
    }
    Fila fila;
    CriaFila(&fila);
    for (int i = 0; i < dados.quantidade; i++) {
        DadosAssento posicao;
        if (!ler_assento(sessao, &fila, &posicao)) {
            while (fila.qtd) {
                free(desemfileira(&fila));
            }
            free(fila.inic);
            return;
        }
        DadosAssento *assento = alocar(sizeof *assento);
        *assento = posicao;
        enfileira(&fila, assento);
    }

    Reserva *reserva = alocar(sizeof *reserva);
    inicializa_lista(&reserva->assentos);
    while (fila.qtd) {
        DadosAssento *assento = desemfileira(&fila);
        sessao->ocupados[assento->linha][assento->coluna] = 1;
        dados.total += valor_assento(sessao, assento);
        inserir_elemento(&reserva->assentos, reserva->assentos.ult, assento);
    }
    free(fila.inic);
    dados.id = ++*ultimo_id;
    dados.sessao = sessao->dados.id;
    reserva->dados = dados;
    push(reservas, reserva);
    comprovante(filmes, sessoes, reserva);
}

static Caixa *buscar_caixa_reserva(const Pilha *reservas, int id)
{
    Caixa *caixa = reservas->topo;
    while (caixa && ((Reserva *)caixa->elem)->dados.id != id) {
        caixa = caixa->prox;
    }
    return caixa;
}

static int ler_id_reserva(int *id)
{
    return ler_inteiro("ID da reserva: ", 1, INT_MAX, id);
}

static void consultar_reserva(const Lista *filmes, const Lista *sessoes, const Pilha *reservas)
{
    int id;
    if (ler_id_reserva(&id)) {
        Caixa *caixa = buscar_caixa_reserva(reservas, id);
        if (caixa) {
            comprovante(filmes, sessoes, caixa->elem);
        } else {
            puts("Reserva nao encontrada.");
        }
    }
}

static void destruir_lista(Lista *lista)
{
    while (lista->qtde) {
        free(remover_elemento(lista, lista->prim));
    }
    free(lista->prim);
}

static void destruir_reserva(Reserva *reserva)
{
    destruir_lista(&reserva->assentos);
    free(reserva);
}

static void liberar_reserva(const Lista *sessoes, Reserva *reserva)
{
    Sessao *sessao = buscar_sessao(sessoes, reserva->dados.sessao);
    for (Caixa *caixa = reserva->assentos.prim->prox; caixa; caixa = caixa->prox) {
        DadosAssento *assento = caixa->elem;
        sessao->ocupados[assento->linha][assento->coluna] = 0;
    }
    destruir_reserva(reserva);
}

static void cancelar_reserva(const Lista *sessoes, Pilha *reservas)
{
    int id;
    if (!ler_id_reserva(&id)) {
        return;
    }
    Caixa **elo = &reservas->topo;
    while (*elo && ((Reserva *)(*elo)->elem)->dados.id != id) {
        elo = &(*elo)->prox;
    }
    if (!*elo) {
        puts("Reserva nao encontrada.");
        return;
    }
    Caixa *caixa = *elo;
    *elo = caixa->prox;
    reservas->qtd--;
    liberar_reserva(sessoes, caixa->elem);
    free(caixa);
    puts("Reserva cancelada. Assentos liberados.");
}

static void desfazer_ultima_reserva(const Lista *sessoes, Pilha *reservas)
{
    Reserva *reserva = pop(reservas);
    if (!reserva) {
        puts("Nenhuma reserva para desfazer.");
        return;
    }
    int id = reserva->dados.id;
    liberar_reserva(sessoes, reserva);
    printf("Reserva %d desfeita. Assentos liberados.\n", id);
}

typedef struct {
    const Sessao *sessao;
    int ocupados;
    long long faturamento;
} LinhaRelatorio;

static void bubble_sort_relatorio(LinhaRelatorio linhas[], size_t qtde)
{
    for (size_t fim = qtde; fim > 1; fim--) {
        int trocou = 0;
        for (size_t i = 1; i < fim; i++) {
            if (linhas[i - 1].faturamento < linhas[i].faturamento) {
                LinhaRelatorio anterior = linhas[i - 1];
                linhas[i - 1] = linhas[i];
                linhas[i] = anterior;
                trocou = 1;
            }
        }
        if (!trocou) {
            break;
        }
    }
}

static void relatorio(const Lista *filmes, const Lista *sessoes, const Pilha *reservas)
{
    if (!sessoes->qtde) {
        puts("Nenhuma sessao cadastrada.");
        return;
    }
    LinhaRelatorio *linhas = alocar(sessoes->qtde * sizeof *linhas);
    const Sessao *mais_vendida = NULL;
    int maior_venda = 0;
    size_t i = 0;
    for (Caixa *caixa = sessoes->prim->prox; caixa; caixa = caixa->prox) {
        Sessao *sessao = caixa->elem;
        int ocupados = total_ocupados(sessao);
        long long faturamento = 0;
        for (Caixa *no = reservas->topo; no; no = no->prox) {
            Reserva *reserva = no->elem;
            if (reserva->dados.sessao == sessao->dados.id) {
                faturamento += reserva->dados.total;
            }
        }
        linhas[i++] = (LinhaRelatorio){ sessao, ocupados, faturamento };
        if (ocupados > maior_venda) {
            maior_venda = ocupados;
            mais_vendida = sessao;
        }
    }

    bubble_sort_relatorio(linhas, sessoes->qtde);
    long long total = 0;
    for (i = 0; i < sessoes->qtde; i++) {
        const Sessao *sessao = linhas[i].sessao;
        int capacidade = sessao->dados.linhas * sessao->dados.colunas;
        int ocupados = linhas[i].ocupados;
        mostrar_sessao(filmes, sessao);
        printf("Ocupacao: %d/%d (%.1f%%) | Faturamento: ", ocupados, capacidade,
               100.0 * ocupados / capacidade);
        mostrar_valor(linhas[i].faturamento);
        putchar('\n');
        total += linhas[i].faturamento;
    }
    free(linhas);
    printf("Faturamento total: ");
    mostrar_valor(total);
    putchar('\n');
    if (mais_vendida) {
        printf("Mais vendida (%d assentos): ", maior_venda);
        mostrar_sessao(filmes, mais_vendida);
    } else {
        puts("Nenhuma venda registrada.");
    }
}


static int ler_registro(int arquivo, void *dados, size_t tamanho)
{
    char *destino = dados;
    while (tamanho) {
        long lidos = read(arquivo, destino, tamanho);
        if (lidos < 0 && errno == EINTR) {
            continue;
        }
        if (lidos <= 0) {
            return 0;
        }
        destino += lidos;
        tamanho -= (size_t)lidos;
    }
    return 1;
}

static int escrever_registro(int arquivo, const void *dados, size_t tamanho)
{
    const char *origem = dados;
    while (tamanho) {
        long escritos = write(arquivo, origem, tamanho);
        if (escritos < 0 && errno == EINTR) {
            continue;
        }
        if (escritos <= 0) {
            return 0;
        }
        origem += escritos;
        tamanho -= (size_t)escritos;
    }
    return 1;
}

static int escrever_dados(int arquivo, const Lista *filmes, const Lista *sessoes,
                          const Pilha *reservas, int ultimo_id)
{
    if (!escrever_registro(arquivo, "CIN1", 4) ||
        !escrever_registro(arquivo, &ultimo_id, sizeof ultimo_id)) {
        return 0;
    }
    for (Caixa *caixa = filmes->prim->prox; caixa; caixa = caixa->prox) {
        if (!escrever_registro(arquivo, "F", 1) ||
            !escrever_registro(arquivo, caixa->elem, sizeof(DadosFilme))) {
            return 0;
        }
    }
    for (Caixa *caixa = sessoes->prim->prox; caixa; caixa = caixa->prox) {
        Sessao *sessao = caixa->elem;
        if (!escrever_registro(arquivo, "S", 1) ||
            !escrever_registro(arquivo, &sessao->dados, sizeof sessao->dados)) {
            return 0;
        }
    }
    for (Caixa *caixa = reservas->topo; caixa; caixa = caixa->prox) {
        Reserva *reserva = caixa->elem;
        if (!escrever_registro(arquivo, "R", 1) ||
            !escrever_registro(arquivo, &reserva->dados, sizeof reserva->dados)) {
            return 0;
        }
        for (Caixa *no = reserva->assentos.prim->prox; no; no = no->prox) {
            if (!escrever_registro(arquivo, no->elem, sizeof(DadosAssento))) {
                return 0;
            }
        }
    }
    return escrever_registro(arquivo, "X", 1);
}

static int salvar_dados(const Lista *filmes, const Lista *sessoes,
                        const Pilha *reservas, int ultimo_id)
{
    int arquivo = open(ARQUIVO_TEMPORARIO, O_WRONLY | O_CREAT | O_TRUNC | MODO_BINARIO,
                       PERMISSAO);
    if (arquivo < 0) {
        return 0;
    }
    int sucesso = escrever_dados(arquivo, filmes, sessoes, reservas, ultimo_id);
    if (close(arquivo) != 0) {
        sucesso = 0;
    }
    if (sucesso) {
#ifdef _WIN32
        sucesso = MoveFileExA(ARQUIVO_TEMPORARIO, ARQUIVO, MOVEFILE_REPLACE_EXISTING) != 0;
#else
        sucesso = rename(ARQUIVO_TEMPORARIO, ARQUIVO) == 0;
#endif
    }
    if (!sucesso) {
        remove(ARQUIVO_TEMPORARIO);
    }
    return sucesso;
}

static int carregar_filme(int arquivo, Lista *filmes)
{
    DadosFilme dados;
    if (!ler_registro(arquivo, &dados, sizeof dados) || dados.id < 1 ||
        (filmes->qtde && dados.id >= id_filme(filmes->ult->elem)) ||
        !memchr(dados.titulo, '\0', sizeof dados.titulo) ||
        !memchr(dados.classificacao, '\0', sizeof dados.classificacao)) {
        return 0;
    }
    DadosFilme *filme = alocar(sizeof *filme);
    *filme = dados;
    inserir_elemento(filmes, filmes->ult, filme);
    return 1;
}

static int carregar_sessao(int arquivo, const Lista *filmes, Lista *sessoes)
{
    DadosSessao dados;
    if (!ler_registro(arquivo, &dados, sizeof dados) || dados.id < 1 ||
        (sessoes->qtde && dados.id >= id_sessao(sessoes->ult->elem)) ||
        !buscar_filme(filmes, dados.filme) ||
        !memchr(dados.horario, '\0', sizeof dados.horario) ||
        dados.linhas < 1 || dados.linhas > LIMITE_SALA ||
        dados.colunas < 1 || dados.colunas > LIMITE_SALA ||
        dados.preco < 1 || dados.preco > LIMITE_REAIS * 100 + 99) {
        return 0;
    }
    Sessao *sessao = alocar(sizeof *sessao);
    *sessao = (Sessao){ .dados = dados };
    inserir_elemento(sessoes, sessoes->ult, sessao);
    return 1;
}

static int carregar_reserva(int arquivo, const Lista *sessoes, Pilha *invertida, int ultimo_id)
{
    DadosReserva dados;
    if (!ler_registro(arquivo, &dados, sizeof dados) || dados.id < 1 ||
        dados.id > ultimo_id || !memchr(dados.cliente, '\0', sizeof dados.cliente) ||
        (invertida->topo && dados.id >= ((Reserva *)invertida->topo->elem)->dados.id)) {
        return 0;
    }
    Sessao *sessao = buscar_sessao(sessoes, dados.sessao);
    if (!sessao || dados.quantidade < 1 ||
        dados.quantidade > sessao->dados.linhas * sessao->dados.colunas) {
        return 0;
    }
    Reserva *reserva = alocar(sizeof *reserva);
    reserva->dados = dados;
    inicializa_lista(&reserva->assentos);
    push(invertida, reserva);
    int total = 0;
    for (int i = 0; i < dados.quantidade; i++) {
        DadosAssento posicao;
        if (!ler_registro(arquivo, &posicao, sizeof posicao) ||
            !assento_na_sessao(sessao, posicao.linha, posicao.coluna) ||
            sessao->ocupados[posicao.linha][posicao.coluna] ||
            (posicao.meia != 0 && posicao.meia != 1)) {
            return 0;
        }
        DadosAssento *assento = alocar(sizeof *assento);
        *assento = posicao;
        inserir_elemento(&reserva->assentos, reserva->assentos.ult, assento);
        sessao->ocupados[posicao.linha][posicao.coluna] = 1;
        total += valor_assento(sessao, assento);
    }
    return total == dados.total;
}

static int ler_dados(int arquivo, Lista *filmes, Lista *sessoes, Pilha *invertida, int *ultimo_id)
{
    char cabecalho[4];
    if (!ler_registro(arquivo, cabecalho, sizeof cabecalho) ||
        memcmp(cabecalho, "CIN1", sizeof cabecalho) != 0 ||
        !ler_registro(arquivo, ultimo_id, sizeof *ultimo_id) || *ultimo_id < 0) {
        return 0;
    }
    char tipo;
    while (ler_registro(arquivo, &tipo, 1)) {
        switch (tipo) {
            case 'F':
                if (!carregar_filme(arquivo, filmes)) {
                    return 0;
                }
                break;
            case 'S':
                if (!carregar_sessao(arquivo, filmes, sessoes)) {
                    return 0;
                }
                break;
            case 'R':
                if (!carregar_reserva(arquivo, sessoes, invertida, *ultimo_id)) {
                    return 0;
                }
                break;
            case 'X': {
                long resultado;
                do {
                    resultado = read(arquivo, &tipo, 1);
                } while (resultado < 0 && errno == EINTR);
                return resultado == 0;
            }
            default:
                return 0;
        }
    }
    return 0;
}

static int carregar_dados(Lista *filmes, Lista *sessoes, Pilha *reservas, int *ultimo_id)
{
    int arquivo = open(ARQUIVO, O_RDONLY | MODO_BINARIO);
    if (arquivo < 0) {
        return errno == ENOENT;
    }
    Pilha invertida = { .topo = NULL, .qtd = 0 };
    int sucesso = ler_dados(arquivo, filmes, sessoes, &invertida, ultimo_id);
    if (close(arquivo) != 0) {
        sucesso = 0;
    }
    while (invertida.qtd) {
        push(reservas, pop(&invertida));
    }
    return sucesso;
}

static void liberar_dados(Lista *filmes, Lista *sessoes, Pilha *reservas)
{
    while (reservas->qtd) {
        destruir_reserva(pop(reservas));
    }
    destruir_lista(sessoes);
    destruir_lista(filmes);
}

static void menu(Lista *filmes, Lista *sessoes, Pilha *reservas, int *ultimo_id)
{
    int opcao;
    do {
        puts("\n=== Reservas de cinema ===\n"
             "1. Cadastrar filme\n"
             "2. Listar filmes por titulo\n"
             "3. Consultar filme\n"
             "4. Atualizar filme\n"
             "5. Cadastrar sessao\n"
             "6. Listar sessoes\n"
             "7. Mostrar sala\n"
             "8. Reservar assentos\n"
             "9. Consultar reserva e comprovante\n"
             "10. Cancelar reserva\n"
             "11. Relatorio de vendas\n"
             "12. Desfazer ultima reserva\n"
             "0. Salvar e sair");
        if (!ler_inteiro("Opcao: ", 0, 12, &opcao)) {
            break;
        }
        switch (opcao) {
            case 1: cadastrar_filme(filmes); break;
            case 2: listar_filmes(filmes); break;
            case 3: consultar_filme(filmes); break;
            case 4: atualizar_filme(filmes); break;
            case 5: cadastrar_sessao(filmes, sessoes); break;
            case 6: listar_sessoes(filmes, sessoes); break;
            case 7: {
                Sessao *sessao = escolher_sessao(filmes, sessoes);
                if (sessao) {
                    mostrar_sala(sessao);
                }
                break;
            }
            case 8: reservar(filmes, sessoes, reservas, ultimo_id); break;
            case 9: consultar_reserva(filmes, sessoes, reservas); break;
            case 10: cancelar_reserva(sessoes, reservas); break;
            case 11: relatorio(filmes, sessoes, reservas); break;
            case 12: desfazer_ultima_reserva(sessoes, reservas); break;
        }
    } while (opcao != 0 && !feof(stdin));
}

int main(void)
{
    Lista filmes, sessoes;
    inicializa_lista(&filmes);
    inicializa_lista(&sessoes);
    Pilha reservas = { .topo = NULL, .qtd = 0 };
    int ultimo_id = 0;

    if (!carregar_dados(&filmes, &sessoes, &reservas, &ultimo_id)) {
        fprintf(stderr, "Nao foi possivel carregar " ARQUIVO ".\n");
        liberar_dados(&filmes, &sessoes, &reservas);
        return EXIT_FAILURE;
    }
    menu(&filmes, &sessoes, &reservas, &ultimo_id);
    int salvo = salvar_dados(&filmes, &sessoes, &reservas, ultimo_id);
    liberar_dados(&filmes, &sessoes, &reservas);
    if (!salvo) {
        fprintf(stderr, "Nao foi possivel salvar " ARQUIVO ".\n");
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
