# Sistema de reservas de cinema

Programa em C que roda no terminal. Você pode cadastrar filmes e sessões, ver os assentos livres, fazer, cancelar ou desfazer reservas e consultar o relatório de vendas.

## Como executar

No PowerShell, abra a pasta do projeto e execute os comandos abaixo com o GCC instalado.

```powershell
gcc -std=c11 -Wall -Wextra -Wpedantic cinema.c estruturas.c -o cinema.exe
.\cinema.exe
```

No Linux, use `gcc -std=c11 -Wall -Wextra -Wpedantic cinema.c estruturas.c -o cinema` e depois `./cinema`.

## Como fazer uma reserva

1. Use a opção **1** para cadastrar um filme com título, duração e classificação indicativa.
2. Use a opção **5** para criar uma sessão. Escolha o filme e informe o horário, a sala, as dimensões e o preço do ingresso.
3. Use a opção **8** para reservar. Escolha a sessão, informe o nome do cliente e selecione um ou mais assentos, como `A1` e `A2`. Indique se cada ingresso é meia-entrada. No mapa, `.` indica um assento livre e `X` indica um assento ocupado. Cada sessão tem seu próprio mapa.
4. Guarde o ID exibido no comprovante. Use a opção **9** para consultar a reserva, a **10** para cancelar pelo ID ou a **12** para desfazer a última reserva ainda ativa. As opções **10** e **12** liberam os assentos.

A opção **2** lista os filmes por título usando **insertion sort**. A opção **11** usa **bubble sort** para mostrar as sessões do maior para o menor faturamento. O relatório também mostra a ocupação e identifica a sessão mais vendida pela quantidade de assentos reservados.

A opção **0** salva os dados em `cinema.dat` na pasta em que o programa foi executado. O arquivo é carregado na próxima execução nessa mesma pasta. A leitura e a gravação usam descritores de arquivo com `open`, `read`, `write` e `close`. O `cinema.dat` da entrega contém dados de demonstração.

## Onde entram as estruturas de dados

- **Lista encadeada (`prim`, `ult`, `qtde`)** guarda filmes, sessões e os assentos de cada reserva confirmada. Há um tipo de lista para cada dado. `inicializa_lista_*` aloca a caixa vazia, `inserir_elemento_*` e `remover_elemento_*` manipulam as caixas, e `procura_elemento_*` busca filmes e sessões pelo ID.
- **Fila (`inic`, `fim`, `qtd`)** guarda temporariamente os assentos escolhidos. `CriaFila` aloca a caixa vazia, `enfileira` insere no fim e `desemfileira` retira do início. Se você escolher `A2` e depois `A1`, o comprovante mantém essa ordem.
- **Pilha (`topo`, `qtd`)** guarda as reservas confirmadas e começa com `topo = NULL`. `push` coloca uma nova reserva no topo e `pop` retira a do topo na opção **12**. O cancelamento por ID da opção **10** pode retirar uma reserva do meio da cadeia.

Cada caixa guarda o próprio dado em `elem`, com o tipo dele, e o ponteiro `prox` para a próxima. Há `CaixaFilme`, `CaixaSessao`, `CaixaAssento` e `CaixaReserva`. A lista e a fila têm uma caixa vazia criada com `malloc`. A pilha começa sem caixa vazia. Os controles são criados nas funções e passados por parâmetro.

## Arquivos

- `cinema.c` contém o menu, as regras de reserva, a ordenação e a persistência.
- `estruturas.c` e `estruturas.h` formam a biblioteca local de lista, fila e pilha. O programa usa as bibliotecas do compilador e do sistema operacional.
- `cinema.dat` é o arquivo binário de dados.
