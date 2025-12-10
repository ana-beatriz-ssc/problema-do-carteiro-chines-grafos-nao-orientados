#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <limits.h>

#ifdef _WIN32
#include <windows.h>

double get_time_ms()
{
    static LARGE_INTEGER freq;
    static int initialized = 0;
    if (!initialized)
    {
        QueryPerformanceFrequency(&freq);
        initialized = 1;
    }
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return (double)t.QuadPart * 1000.0 / (double)freq.QuadPart;
}

#else
double get_time_ms()
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1000.0 + ts.tv_nsec / 1000000.0;
}
#endif

/*
    FUNCOES DO GRAFO
*/

int **alocarMatriz(int n)
{
    int **m = malloc(n * sizeof(int *));
    for (int i = 0; i < n; i++)
        m[i] = calloc(n, sizeof(int));
    return m;
}

void desalocarMatriz(int n, int **m)
{
    for (int i = 0; i < n; i++)
        free(m[i]);
    free(m);
}

void gerarGrafoAleatorio(int n, int **mat)
{
    double densidade = 0.40;

    for (int i = 0; i < n; i++)
    {
        for (int j = i + 1; j < n; j++)
        {

            if ((double)rand() / RAND_MAX <= densidade)
            {
                int w = rand() % 20 + 1;
                mat[i][j] = mat[j][i] = w;
            }
            else
            {
                mat[i][j] = mat[j][i] = 0;
            }
        }
    }
}

int contarArestas(int n, int **mat)
{
    int a = 0;
    for (int i = 0; i < n; i++)
        for (int j = i + 1; j < n; j++)
            if (mat[i][j] > 0)
                a++;
    return a;
}

long long somaPesos(int n, int **mat)
{
    long long s = 0;
    for (int i = 0; i < n; i++)
        for (int j = i + 1; j < n; j++)
            s += mat[i][j];
    return s;
}

void verticesImpares(int n, int **mat, int *impares, int *qtd)
{
    int c = 0;

    for (int i = 0; i < n; i++)
    {
        int grau = 0;
        for (int j = 0; j < n; j++)
            if (mat[i][j] > 0)
                grau++;

        if (grau % 2 == 1)
            impares[c++] = i;
    }

    *qtd = c;
}

/* 
    DIJKSTRA
*/

int dijkstra(int n, int **mat, int src, int dest, int *pai)
{
    int dist[n], vis[n];

    for (int i = 0; i < n; i++)
    {
        dist[i] = INT_MAX;
        vis[i] = 0;
        pai[i] = -1;
    }

    dist[src] = 0;

    for (int k = 0; k < n; k++)
    {
        int u = -1;

        for (int i = 0; i < n; i++)
            if (!vis[i] && (u == -1 || dist[i] < dist[u]))
                u = i;

        if (u == -1 || dist[u] == INT_MAX)
            break;

        vis[u] = 1;

        for (int v = 0; v < n; v++)
        {
            if (mat[u][v] > 0 && !vis[v])
            {
                int nd = dist[u] + mat[u][v];
                if (nd < dist[v])
                {
                    dist[v] = nd;
                    pai[v] = u;
                }
            }
        }
    }

    return dist[dest];
}

/*
    MATCHING
*/

int matchingHeuristicaDijkstra(
    int n, int **mat,
    int *impares, int qtd,
    int pares[][2], int *custos,
    int caminhos[][100], int tamCaminhos[])
{
    int usado[qtd];
    for (int i = 0; i < qtd; i++)
        usado[i] = 0;

    int k = 0;
    int pai[n];

    for (int i = 0; i < qtd; i++)
    {
        if (usado[i])
            continue;

        int v = impares[i];
        int melhor = -1;
        int menorCusto = INT_MAX;

        for (int j = 0; j < qtd; j++)
        {
            if (i == j || usado[j])
                continue;

            int u = impares[j];

            int custo = dijkstra(n, mat, v, u, pai);

            if (custo < menorCusto)
            {
                menorCusto = custo;
                melhor = j;
            }
        }

        if (melhor != -1)
        {
            int u = impares[melhor];

            pares[k][0] = v;
            pares[k][1] = u;
            custos[k] = menorCusto;

            int pai2[n];
            dijkstra(n, mat, v, u, pai2);

            int caminho[100], t = 0, atual = u;

            while (atual != -1)
            {
                caminho[t++] = atual;
                if (atual == v)
                    break;
                atual = pai2[atual];
            }

            for (int a = 0; a < t; a++)
                caminhos[k][a] = caminho[t - 1 - a];

            tamCaminhos[k] = t;

            usado[i] = usado[melhor] = 1;
            k++;
        }
    }

    return k;
}

/*
    DUPLICAR TODO O CAMINHO ENCONTRADO
*/

void duplicarCaminho(int **mat, int caminhos[][100], int tamC[], int qtdPares)
{
    for (int i = 0; i < qtdPares; i++)
    {
        for (int j = 0; j < tamC[i] - 1; j++)
        {
            int a = caminhos[i][j];
            int b = caminhos[i][j + 1];
            mat[a][b] += mat[a][b];
            mat[b][a] += mat[b][a];
        }
    }
}

long long somaCaminho(int n, int **mat)
{
    long long t = 0;
    for (int i = 0; i < n; i++)
        for (int j = i + 1; j < n; j++)
            t += mat[i][j];
    return t;
}

/*
    ESTRUTURAS PARA RESULTADOS
*/

typedef struct
{
    int vertices;
    double tempoMedio;
} Resultado;

typedef struct
{
    Resultado *resultados;
    int capacidade;
    int tamanho;
} ListaResultados;

void adicionarResultado(ListaResultados *lista, int n, double media)
{
    if (lista->tamanho == lista->capacidade)
    {
        lista->capacidade *= 2;
        lista->resultados = realloc(lista->resultados, lista->capacidade * sizeof(Resultado));
        if (lista->resultados == NULL)
        {
            printf("Erro de alocacao de memoria.\n");
            exit(1);
        }
    }
    lista->resultados[lista->tamanho].vertices = n;
    lista->resultados[lista->tamanho].tempoMedio = media;
    lista->tamanho++;
}

/*
    MAIN
*/

int main()
{
    srand(time(NULL));

    char continuar = 's';
    ListaResultados listaResultados;
    listaResultados.capacidade = 5;
    listaResultados.tamanho = 0;
    listaResultados.resultados = malloc(listaResultados.capacidade * sizeof(Resultado));

    while (continuar == 's' || continuar == 'S')
    {
        int n;
        printf("Digite o numero de vertices: ");
        scanf("%d", &n);

        int **mat = alocarMatriz(n);

        int impares[n];
        int pares[n][2];
        int custos[n];
        int caminhos[n][100];
        int tamCaminhos[n];
        int qtdImpares;

        double tempos[10];

        printf("\n=== Executando 10 vezes para N = %d ===\n\n", n);

        for (int r = 0; r < 10; r++)
        {

            gerarGrafoAleatorio(n, mat);

            int a = contarArestas(n, mat);
            long long soma = somaPesos(n, mat);

            printf("=========================================\n");
            printf("        Execucao %d\n", r + 1);
            printf("=========================================\n");
            printf("Vertices: %d\n", n);
            printf("Arestas: %d\n", a);
            printf("Soma dos pesos originais: %lld\n\n", soma);

            double ini = get_time_ms();

            verticesImpares(n, mat, impares, &qtdImpares);

            printf("Vertices de grau impar (%d): ", qtdImpares);
            for (int i = 0; i < qtdImpares; i++)
                printf("%d ", impares[i]);
            printf("\n\n");

            int qtdPares = matchingHeuristicaDijkstra(
                n, mat, impares, qtdImpares,
                pares, custos, caminhos, tamCaminhos);

            long long custoDuplicacoes = 0;
            printf("Matching realizado:\n");

            for (int i = 0; i < qtdPares; i++)
            {
                printf(" - (%d <-> %d) com peso %d\n",
                       pares[i][0], pares[i][1], custos[i]);
                custoDuplicacoes += custos[i];
            }

            printf("Custo total das duplicacoes: %lld\n\n", custoDuplicacoes);

            duplicarCaminho(mat, caminhos, tamCaminhos, qtdPares);

            long long caminho = somaCaminho(n, mat);

            double fim = get_time_ms();
            double tempo = fim - ini;

            tempos[r] = tempo;

            printf("Soma do caminho final: %lld\n", caminho);
            printf("Aumento total: %lld\n", caminho - soma);
            printf("Tempo: %.6f ms\n\n", tempo);
        }

        double media = 0;
        for (int i = 0; i < 10; i++)
            media += tempos[i];
        media /= 10.0;

        printf("-----------------------------------------\n");
        printf("MEDIA PARA N=%d: %.6f ms\n\n", n, media);

        adicionarResultado(&listaResultados, n, media);

        desalocarMatriz(n, mat);

        printf("Deseja gerar mais grafos (s/n)? ");
        scanf(" %c", &continuar);
    }

    printf("\n\n");
    printf("================================================\n");
    printf("|       TABELA DE RESULTADOS                     |\n");
    printf("================================================\n");
    printf("| %-20s | %-20s |\n", "QTD VERTICES", "MEDIA TEMPOS (ms)");
    printf("+----------------------+----------------------+\n");

    for (int i = 0; i < listaResultados.tamanho; i++)
    {
        printf("| %-20d | %-20.6f |\n",
               listaResultados.resultados[i].vertices,
               listaResultados.resultados[i].tempoMedio);
    }

    printf("================================================\n");

    free(listaResultados.resultados);
    return 0;
}
