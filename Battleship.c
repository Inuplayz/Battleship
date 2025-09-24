#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdlib.h>
#include <time.h>

#define SIZE 10
#define DEMO_MODE 0   // 0 = jogo real, 1 = demo (inimigo visível e navios automáticos)

// Estrutura que define um navio: largura, comprimento e quantidade
typedef struct {
    int width;
    int height;
    int count;
} Ship;

/* ---------- Impressão do Tabuleiro ---------- */
void printBoard(int board[SIZE][SIZE], const char *title, int hidden, int bombs) {
    printf("\n%s", title);
    if (bombs >= 0) printf(" | Bombas: %d", bombs);
    printf("\n   ");
    for (int j = 0; j < SIZE; j++) printf("%2d ", j + 1);
    printf("\n");
    for (int i = 0; i < SIZE; i++) {
        printf("%c  ", 'A' + i);
        for (int j = 0; j < SIZE; j++) {
            char symbol = '~';   // água
            if (board[i][j] == 1) symbol = hidden ? '~' : 'N';  // navio
            if (board[i][j] == 2) symbol = 'O';                 // acerto
            if (board[i][j] == -1) symbol = 'X';                // erro
            printf("%c  ", symbol);
        }
        printf("\n");
    }
}

/* ---------- Funções auxiliares ---------- */
int canPlaceShip(int board[SIZE][SIZE], int row, int col, int size, char orientation) {
    if (orientation == 'H') {
        if (col + size > SIZE) return 0;
        for (int j = 0; j < size; j++)
            if (board[row][col + j] != 0) return 0;
    } else {
        if (row + size > SIZE) return 0;
        for (int i = 0; i < size; i++)
            if (board[row + i][col] != 0) return 0;
    }
    return 1;
}

void placeShip(int board[SIZE][SIZE], int row, int col, int size, char orientation) {
    if (orientation == 'H')
        for (int j = 0; j < size; j++) board[row][col + j] = 1;
    else
        for (int i = 0; i < size; i++) board[row + i][col] = 1;
}

void placeShipsRandom(int board[SIZE][SIZE], Ship ships[], int numShips) {
    for (int s = 0; s < numShips; s++) {
        for (int n = 0; n < ships[s].count; n++) {
            int placed = 0;
            while (!placed) {
                int row = rand() % SIZE;
                int col = rand() % SIZE;
                char orient = (rand() % 2) ? 'H' : 'V';
                if (canPlaceShip(board, row, col, ships[s].height, orient)) {
                    placeShip(board, row, col, ships[s].height, orient);
                    placed = 1;
                }
            }
        }
    }
}

int remainingShipCells(int board[SIZE][SIZE]) {
    int cnt = 0;
    for (int i = 0; i < SIZE; i++)
        for (int j = 0; j < SIZE; j++)
            if (board[i][j] == 1) cnt++;
    return cnt;
}

/* ---------- Conversão de coordenadas ---------- */
int parseCoord(const char *in, int *row, int *col) {
    char pos[16]; int k=0;
    while (in[k] && k<15) { pos[k] = toupper(in[k]); k++; }
    pos[k] = '\0';
    int r=-1, c=-1;
    if (isalpha(pos[0])) { r = pos[0]-'A'; c = atoi(&pos[1]) - 1; }
    else if (isdigit(pos[0])) {
        c = atoi(pos) - 1;
        for (int i=0; pos[i]; i++) if (isalpha(pos[i])) { r = pos[i]-'A'; break; }
    }
    if (r<0 || r>=SIZE || c<0 || c>=SIZE) return 0;
    *row=r; *col=c; return 1;
}

/* ---------- Ataques ---------- */
int shootCell(int targetBoard[SIZE][SIZE], int row, int col) {
    if (targetBoard[row][col] == 2 || targetBoard[row][col] == -1) return -1;
    if (targetBoard[row][col] == 1) { targetBoard[row][col] = 2; return 1; }
    targetBoard[row][col] = -1;
    return 0;
}

/* ---------- Bomba 3x3 ---------- */
int useBomb(int targetBoard[SIZE][SIZE], int row, int col) {
    int hits = 0;
    for (int i=row-1; i<=row+1; i++) {
        for (int j=col-1; j<=col+1; j++) {
            if (i>=0 && i<SIZE && j>=0 && j<SIZE) {
                int res = shootCell(targetBoard,i,j);
                if (res==1) hits++;
            }
        }
    }
    return hits;
}

/* ---------- Turno da CPU ---------- */
void cpuTurn(int playerBoard[SIZE][SIZE], int *cpuBombs, int *cpuStreak) {
    if (*cpuBombs > 0 && (rand()%2==0)) {
        int row = rand()%SIZE, col = rand()%SIZE;
        printf("\nCPU usa BOMBA 3x3 em %c%d!\n", 'A'+row, col+1);
        useBomb(playerBoard, row, col);
        (*cpuBombs)--;
        *cpuStreak = 0;
    } else {
        int row,col,res;
        do {
            row = rand()%SIZE; col=rand()%SIZE;
            res = shootCell(playerBoard,row,col);
        } while(res==-1);
        printf("\nCPU atira em %c%d: %s\n", 'A'+row, col+1, res==1 ? "ACERTOU (O)!" : "ERROU (X).");
        if (res==1) {
            (*cpuStreak)++;
            if (*cpuStreak == 3) {
                printf("CPU conseguiu 3 acertos consecutivos e ganhou uma BOMBA 3x3!\n");
                (*cpuBombs)++;
                *cpuStreak = 0;
            }
        } else *cpuStreak=0;
    }
}

/* ===================== MAIN ===================== */
int main() {
    srand((unsigned)time(NULL));

    int playerBoard[SIZE][SIZE] = {0};
    int enemyBoard[SIZE][SIZE]  = {0};

    Ship ships[] = {
        {1,3,3}, {1,4,2}, {1,5,1}
    };
    int numShips = sizeof(ships)/sizeof(ships[0]);

    // Colocação dos navios
    if (DEMO_MODE) {
        placeShipsRandom(playerBoard, ships, numShips);
        placeShipsRandom(enemyBoard, ships, numShips);
    } else {
        char resp;
        printf("Quer colocar os navios voce mesmo? (S/N): ");
        scanf(" %c",&resp); resp = toupper(resp);

        if (resp=='S') {
            for (int s=0; s<numShips; s++) {
                for (int n=0; n<ships[s].count; n++) {
                    int placed=0;
                    while(!placed) {
                        printBoard(playerBoard,"Seu Tabuleiro",0,0);
                        printf("Coloque navio %dx%d (exemplo B2): ",ships[s].width,ships[s].height);
                        char pos[16]; scanf("%15s",pos);
                        int row,col;
                        if (!parseCoord(pos,&row,&col)) { printf("Posicao invalida!\n"); continue; }
                        printf("Horizontal (H) ou Vertical (V)? ");
                        char o; scanf(" %c",&o); o=toupper(o);
                        if (!canPlaceShip(playerBoard,row,col,ships[s].height,o)) {
                            printf("Nao pode colocar aqui!\n"); continue;
                        }
                        placeShip(playerBoard,row,col,ships[s].height,o);
                        placed=1;
                    }
                }
            }
        } else {
            placeShipsRandom(playerBoard, ships, numShips);
        }
        placeShipsRandom(enemyBoard, ships, numShips);
    }

    // Estado inicial da batalha
    int playerBombs=0, cpuBombs=0;
    int playerStreak=0, cpuStreak=0;
    int playerLeft = remainingShipCells(playerBoard);
    int enemyLeft  = remainingShipCells(enemyBoard);

    printf("\nA batalha comeca!\n");

    // Loop da batalha
    while (playerLeft>0 && enemyLeft>0) {
        // Turno do jogador
        printBoard(playerBoard,"Seu Tabuleiro",0,playerBombs);
        printBoard(enemyBoard,"Tabuleiro do Inimigo",!DEMO_MODE,0);

        char resp;
        if (playerBombs>0) {
            printf("Deseja usar bomba 3x3? (S/N): ");
            scanf(" %c",&resp); resp=toupper(resp);
        } else resp='N';

        if (resp=='S') {
            char pos[16]; int row,col;
            printf("Coordenada da BOMBA (exemplo B2): ");
            scanf("%15s",pos);
            if (!parseCoord(pos,&row,&col)) { printf("Posicao invalida!\n"); continue; }
            useBomb(enemyBoard,row,col);
            playerBombs--; playerStreak=0;
        } else {
            char pos[16]; int row,col;
            printf("Coordenada do tiro (exemplo B2): ");
            scanf("%15s",pos);
            if (!parseCoord(pos,&row,&col)) { printf("Posicao invalida!\n"); continue; }
            int res = shootCell(enemyBoard,row,col);
            if (res==-1) { printf("Ja atirou aqui!\n"); continue; }
            if (res==1) {
                printf("ACERTOU (O)!\n");
                playerStreak++;
                if (playerStreak==3) {
                    printf("Voce conseguiu 3 acertos consecutivos e ganhou uma BOMBA 3x3!\n");
                    playerBombs++; playerStreak=0;
                }
            } else { printf("ERROU (X).\n"); playerStreak=0; }
        }

        enemyLeft = remainingShipCells(enemyBoard);
        if (enemyLeft==0) { printf("\nParabens! Voce venceu a batalha!\n"); break; }

        // Turno da CPU
        cpuTurn(playerBoard,&cpuBombs,&cpuStreak);
        playerLeft = remainingShipCells(playerBoard);
        if (playerLeft==0) { printf("\nInfelizmente a CPU venceu a batalha.\n"); break; }
    }

    return 0;
}
