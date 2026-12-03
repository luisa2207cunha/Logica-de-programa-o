#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MAX_FICHAS 5
#define NUM_ATR 6
#define NUM_RACAS 4
#define NUM_CLASSES 4
#define NIVEL_MAX 20
#define ATR_MAX 20
#define BASE_MIN 8          /* point buy: valor minimo antes da raca */
#define BASE_MAX 15         /* point buy: valor maximo antes da raca */
#define PONTOS_BUY 27
#define PONTOS_ASI 2        /* pontos ganhos nos niveis de aumento */
#define TAM_NOME 30

/* Struct: agrupa todos os dados de um personagem. */
typedef struct {
    char nome[TAM_NOME];
    int raca;                   /* indice em nomesRaca */
    int classe;                 /* indice em nomesClasse */
    int nivel;
    int atributos[NUM_ATR];     /* VETOR: valor final de cada atributo */
    int pontosLivres;           /* pontos de aumento ainda nao usados */
} Ficha;

/* VETORES de consulta (indices combinam com as colunas da matriz). */
const char *nomesAtr[NUM_ATR] = {"Forca", "Destreza", "Constituicao",
                                 "Inteligencia", "Sabedoria", "Carisma"};
const char *siglasAtr[NUM_ATR] = {"FOR", "DES", "CON", "INT", "SAB", "CAR"};
const char *nomesRaca[NUM_RACAS] = {"Humano", "Elfo", "Anao", "Meio-Orc"};
const char *nomesClasse[NUM_CLASSES] = {"Guerreiro", "Mago", "Ladino", "Clerigo"};
const int dadoVida[NUM_CLASSES] = {10, 6, 8, 8};
/* VETOR: custo acumulado do point buy; indice = valor - 8 (valores 8 a 15). */
const int custoBuy[BASE_MAX - BASE_MIN + 1] = {0, 1, 2, 3, 4, 5, 7, 9};

/* MATRIZ: bonus racial (linha = raca, coluna = atributo). */
const int bonusRaca[NUM_RACAS][NUM_ATR] = {
    /* FOR DES CON INT SAB CAR */
    {  1,  1,  1,  1,  1,  1 },   /* Humano   */
    {  0,  2,  0,  0,  0,  0 },   /* Elfo     */
    {  0,  0,  2,  0,  0,  0 },   /* Anao     */
    {  2,  0,  1,  0,  0,  0 }    /* Meio-Orc */
};

/* Le um inteiro entre minimo e maximo (limites recebidos por valor).
 * Repete ate a entrada ser valida: rejeita letras, lixo apos o numero
 * e numeros fora do intervalo. */
int lerOpcao(int minimo, int maximo) {
    char linha[64], *fim;
    long numero;

    while (1) {
        if (fgets(linha, sizeof linha, stdin) == NULL) exit(0); /* EOF */
        /* linha muito longa: descarta o resto */
        if (strchr(linha, '\n') == NULL) {
            int c;
            while ((c = getchar()) != '\n' && c != EOF) { }
        }
        numero = strtol(linha, &fim, 10);
        while (*fim == ' ' || *fim == '\t' || *fim == '\n') fim++;
        if (fim != linha && *fim == '\0' && numero >= minimo && numero <= maximo)
            return (int)numero;
        printf("Entrada invalida (digite um numero de %d a %d): ", minimo, maximo);
    }
}

/* Le o nome do personagem (nao pode ser vazio nem passar do limite).
 * O vetor de char e alterado diretamente (vetores sao passados por endereco). */
void lerNome(char nome[], int tamanho) {
    char linha[128];
    int i, soEspacos;

    while (1) {
        printf("Nome do personagem: ");
        if (fgets(linha, sizeof linha, stdin) == NULL) exit(0);
        if (strchr(linha, '\n') == NULL) {
            int c;
            while ((c = getchar()) != '\n' && c != EOF) { }
        }
        linha[strcspn(linha, "\n")] = '\0';

        soEspacos = 1;
        for (i = 0; linha[i] != '\0'; i++)
            if (linha[i] != ' ' && linha[i] != '\t') soEspacos = 0;

        if (soEspacos)
            printf("O nome nao pode ser vazio.\n");
        else if (strlen(linha) >= (size_t)tamanho)
            printf("Nome muito longo (maximo %d letras).\n", tamanho - 1);
        else {
            strcpy(nome, linha);
            return;
        }
    }
}


/* Regras*/
/* Modificador = (valor - 10) / 2 arredondado para BAIXO.
 * Em C a divisao inteira trunca para zero, entao tratamos negativos. */
int calcularMod(int valor) {
    if (valor >= 10) return (valor - 10) / 2;
    return -((11 - valor) / 2);
}

/* Bonus de proficiencia: +2 nos niveis 1-4, +3 nos 5-8, ... ate +6. */
int bonusProficiencia(int nivel) {
    return 2 + (nivel - 1) / 4;
}

/* Recebe uma COPIA da ficha e calcula os pontos de vida. */
int calcularPV(Ficha f) {
    int mod = calcularMod(f.atributos[2]);          /* indice 2 = CON */
    int dado = dadoVida[f.classe];
    int pvNivel1 = dado + mod;
    int pvPorNivel = dado / 2 + 1 + mod;
    if (pvNivel1 < 1) pvNivel1 = 1;
    if (pvPorNivel < 1) pvPorNivel = 1;
    return pvNivel1 + (f.nivel - 1) * pvPorNivel;
}

/* Verdadeiro nos niveis em que o personagem ganha aumento de atributo. */
int temAumentoDeAtributo(int nivel) {
    return nivel == 4 || nivel == 8 || nivel == 12 || nivel == 16 || nivel == 19;
}

/* Rola 4d6 e descarta o menor dado. */
int rolar4d6(void) {
    int i, d, soma = 0, menor = 7;
    for (i = 0; i < 4; i++) {
        d = rand() % 6 + 1;
        soma += d;
        if (d < menor) menor = d;
    }
    return soma - menor;
}

/* Exibicao*/
/* Mostra a ficha completa. Recebe COPIA (passagem por valor): so le. */
void mostrarFicha(Ficha f) {
    int i, j;
    printf("\n+==============================================+\n");
    printf("  %s\n", f.nome);
    printf("  %s %s | Nivel %d | PV %d | CA %d\n", nomesRaca[f.raca],
           nomesClasse[f.classe], f.nivel, calcularPV(f),
           10 + calcularMod(f.atributos[1]));
    printf("  Bonus de proficiencia: +%d\n", bonusProficiencia(f.nivel));
    printf("+----------------------------------------------+\n");
    for (i = 0; i < NUM_ATR; i++) {
        printf("  %-13s %s %2d (%+d) ", nomesAtr[i], siglasAtr[i],
               f.atributos[i], calcularMod(f.atributos[i]));
        for (j = 0; j < f.atributos[i]; j++) putchar('#');
        putchar('\n');
    }
    printf("+----------------------------------------------+\n");
    printf("  Pontos de atributo livres: %d\n", f.pontosLivres);
    printf("+==============================================+\n");
}

/* Percorre a matriz de bonus raciais e mostra racas e classes. */
void mostrarTabelas(const int tabela[NUM_RACAS][NUM_ATR]) {
    int i, j;
    printf("\n=== RACAS (bonus de atributo) ===\n");
    printf("%-13s", "");
    for (j = 0; j < NUM_ATR; j++) printf(" %s", siglasAtr[j]);
    printf("\n");
    for (i = 0; i < NUM_RACAS; i++) {
        printf("%d - %-9s", i + 1, nomesRaca[i]);
        for (j = 0; j < NUM_ATR; j++) printf("  %+d ", tabela[i][j]);
        printf("\n");
    }
    printf("\n=== CLASSES (dado de vida) ===\n");
    for (i = 0; i < NUM_CLASSES; i++)
        printf("%d - %-9s d%d\n", i + 1, nomesClasse[i], dadoVida[i]);
}

/* Lista resumida dos personagens do vetor de structs. */
void listarFichas(Ficha fichas[], int total) {
    int i;
    if (total == 0) {
        printf("Nenhum personagem criado ainda.\n");
        return;
    }
    printf("\n=== PERSONAGENS ===\n");
    for (i = 0; i < total; i++)
        printf("%d - %-18s %-8s %-9s Nv %2d  PV %3d  Pontos livres: %d\n", i + 1,
               fichas[i].nome, nomesRaca[fichas[i].raca],
               nomesClasse[fichas[i].classe], fichas[i].nivel,
               calcularPV(fichas[i]), fichas[i].pontosLivres);
}

/* Pede ao usuario que escolha um personagem; devolve o indice ou -1. */
int escolherFicha(Ficha fichas[], int total) {
    if (total == 0) {
        printf("Crie um personagem primeiro (opcao 1).\n");
        return -1;
    }
    listarFichas(fichas, total);
    printf("Escolha o personagem (1 a %d): ", total);
    return lerOpcao(1, total) - 1;
}

/* modificacao de dados*/
/* Point buy: o vetor base[] e alterado diretamente na main/criarFicha.
 * Gasta 27 pontos; cada atributo fica entre 8 e 15. */
void pointBuy(int base[]) {
    int i, gasto, restante, escolha, acao;

    for (i = 0; i < NUM_ATR; i++) base[i] = BASE_MIN;

    while (1) {
        gasto = 0;
        for (i = 0; i < NUM_ATR; i++) gasto += custoBuy[base[i] - BASE_MIN];
        restante = PONTOS_BUY - gasto;

        printf("\nPontos restantes: %d\n", restante);
        for (i = 0; i < NUM_ATR; i++)
            printf("%d - %-13s %2d\n", i + 1, nomesAtr[i], base[i]);
        printf("0 - Concluir\nAtributo a alterar: ");
        escolha = lerOpcao(0, NUM_ATR);
        if (escolha == 0) {
            if (restante > 0) {
                printf("Ainda sobram %d pontos. Concluir mesmo assim? (1 = sim, 0 = nao): ",
                       restante);
                if (lerOpcao(0, 1) == 0) continue;
            }
            return;
        }
        escolha--;

        printf("1 - Aumentar  2 - Diminuir\nEscolha: ");
        acao = lerOpcao(1, 2);
        if (acao == 1) {
            if (base[escolha] >= BASE_MAX)
                printf("O maximo no point buy e %d.\n", BASE_MAX);
            else if (custoBuy[base[escolha] + 1 - BASE_MIN] -
                     custoBuy[base[escolha] - BASE_MIN] > restante)
                printf("Pontos insuficientes para esse aumento.\n");
            else
                base[escolha]++;
        } else {
            if (base[escolha] <= BASE_MIN)
                printf("O minimo no point buy e %d.\n", BASE_MIN);
            else
                base[escolha]--;
        }
    }
}

/* Gasta os pontos de aumento de atributo (+1 por ponto, maximo 20). */
void distribuirPontos(Ficha *f) {
    int escolha, qtd, i;

    if (f->pontosLivres == 0) {
        printf("%s nao tem pontos de atributo livres.\n", f->nome);
        return;
    }
    while (f->pontosLivres > 0) {
        printf("\nPontos livres: %d\n", f->pontosLivres);
        for (i = 0; i < NUM_ATR; i++)
            printf("%d - %-13s %2d\n", i + 1, nomesAtr[i], f->atributos[i]);
        printf("0 - Terminar por agora\nAtributo a aumentar: ");
        escolha = lerOpcao(0, NUM_ATR);
        if (escolha == 0) return;
        escolha--;

        if (f->atributos[escolha] >= ATR_MAX) {
            printf("%s ja esta no maximo (%d).\n", nomesAtr[escolha], ATR_MAX);
            continue;
        }
        printf("Quantos pontos em %s? ", nomesAtr[escolha]);
        qtd = lerOpcao(1, f->pontosLivres);
        if (f->atributos[escolha] + qtd > ATR_MAX) {
            printf("Passaria do limite de %d. Maximo aceito: %d.\n", ATR_MAX,
                   ATR_MAX - f->atributos[escolha]);
            continue;
        }
        f->atributos[escolha] += qtd;      /* altera a ficha original */
        f->pontosLivres -= qtd;
        printf("%s agora vale %d.\n", nomesAtr[escolha], f->atributos[escolha]);
    }
    printf("Todos os pontos foram distribuidos.\n");
}

/* Preenche uma ficha nova (struct recebida por endereco). */
void criarFicha(Ficha *f) {
    int metodo, i;

    lerNome(f->nome, TAM_NOME);
    mostrarTabelas(bonusRaca);
    printf("Escolha a raca (1 a %d): ", NUM_RACAS);
    f->raca = lerOpcao(1, NUM_RACAS) - 1;
    printf("Escolha a classe (1 a %d): ", NUM_CLASSES);
    f->classe = lerOpcao(1, NUM_CLASSES) - 1;
    f->nivel = 1;
    f->pontosLivres = 0;

    printf("\nComo definir os atributos?\n");
    printf("1 - Point buy (%d pontos, valores de %d a %d)\n", PONTOS_BUY,
           BASE_MIN, BASE_MAX);
    printf("2 - Sortear (4d6, descarta o menor)\nEscolha: ");
    metodo = lerOpcao(1, 2);

    if (metodo == 1)
        pointBuy(f->atributos);
    else
        for (i = 0; i < NUM_ATR; i++) f->atributos[i] = rolar4d6();

    /* Soma o bonus da raca (consulta a matriz). */
    for (i = 0; i < NUM_ATR; i++) {
        f->atributos[i] += bonusRaca[f->raca][i];
        if (f->atributos[i] > ATR_MAX) f->atributos[i] = ATR_MAX;
    }
}

/* Sobe um nivel do personagem original. */
void subirNivel(Ficha *f) {
    int pvAntes;
    if (f->nivel >= NIVEL_MAX) {
        printf("%s ja esta no nivel maximo (%d).\n", f->nome, NIVEL_MAX);
        return;
    }
    pvAntes = calcularPV(*f);
    f->nivel++;
    printf("%s subiu para o nivel %d! PV: %d -> %d. Proficiencia: +%d.\n",
           f->nome, f->nivel, pvAntes, calcularPV(*f), bonusProficiencia(f->nivel));
    if (temAumentoDeAtributo(f->nivel)) {
        f->pontosLivres += PONTOS_ASI;
        printf("Aumento de atributo! +%d pontos livres.\n", PONTOS_ASI);
        printf("Distribuir agora? (1 = sim, 0 = depois): ");
        if (lerOpcao(0, 1) == 1) distribuirPontos(f);
    }
}

/* Teste de atributo: d20 + modificador (+ proficiencia) contra uma CD.
 * Recebe uma copia da ficha, pois so precisa consultar os valores. */
void testeAtributo(Ficha f) {
    int atr, cd, dado, mod, prof = 0, total;

    printf("\nTeste para %s. Atributo:\n", f.nome);
    for (int i = 0; i < NUM_ATR; i++)
        printf("%d - %-13s %2d (%+d)\n", i + 1, nomesAtr[i], f.atributos[i],
               calcularMod(f.atributos[i]));
    printf("Escolha (1 a %d): ", NUM_ATR);
    atr = lerOpcao(1, NUM_ATR) - 1;
    printf("Proficiente nessa pericia? (1 = sim, 0 = nao): ");
    if (lerOpcao(0, 1) == 1) prof = bonusProficiencia(f.nivel);
    printf("Dificuldade (CD de 5 a 30): ");
    cd = lerOpcao(5, 30);

    dado = rand() % 20 + 1;
    mod = calcularMod(f.atributos[atr]);
    total = dado + mod + prof;
    printf("Rolagem: d20 = %d %+d (%s) %+d (prof.) = %d contra CD %d\n", dado,
           mod, siglasAtr[atr], prof, total, cd);
    printf(total >= cd ? "Sucesso!\n" : "Falha.\n");
}

/*main*/

int main(void) {
    Ficha fichas[MAX_FICHAS];   /* vetor de structs: a "mesa" do mestre */
    int total = 0, opcao, idx;

    srand((unsigned)time(NULL));

    do {
        printf("\n=== FORJA DE HEROIS (D&D 5e) ===\n");
        printf("Personagens: %d/%d\n", total, MAX_FICHAS);
        printf("1 - Criar personagem\n");
        printf("2 - Ver ficha\n");
        printf("3 - Distribuir pontos de atributo\n");
        printf("4 - Subir de nivel\n");
        printf("5 - Teste de atributo\n");
        printf("6 - Listar personagens\n");
        printf("7 - Consultar racas e classes\n");
        printf("0 - Sair\nEscolha: ");
        opcao = lerOpcao(0, 7);

        switch (opcao) {
        case 1:
            if (total >= MAX_FICHAS) {
                printf("A mesa esta cheia (%d personagens).\n", MAX_FICHAS);
            } else {
                criarFicha(&fichas[total]);
                total++;
                mostrarFicha(fichas[total - 1]);
            }
            break;
        case 2:
            idx = escolherFicha(fichas, total);
            if (idx >= 0) mostrarFicha(fichas[idx]);
            break;
        case 3:
            idx = escolherFicha(fichas, total);
            if (idx >= 0) distribuirPontos(&fichas[idx]);
            break;
        case 4:
            idx = escolherFicha(fichas, total);
            if (idx >= 0) subirNivel(&fichas[idx]);
            break;
        case 5:
            idx = escolherFicha(fichas, total);
            if (idx >= 0) testeAtributo(fichas[idx]);
            break;
        case 6:
            listarFichas(fichas, total);
            break;
        case 7:
            mostrarTabelas(bonusRaca);
            break;
        case 0:
            printf("Que a sorte esteja com seus herois. Ate a proxima!\n");
            break;
        }
    } while (opcao != 0);

    return 0;
}
