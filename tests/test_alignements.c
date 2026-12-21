/* Tests de la detection des alignements.
   Compilation (Linux/macOS, depuis la racine du depot) :
     gcc -Wall -Wextra -g -fsanitize=address,undefined -Itests/stub \
         tests/test_alignements.c -o test_alignements && ./test_alignements
   -fsanitize=address,undefined fait planter le test a la moindre lecture
   hors du tableau (ex. tab2[i][-1]). */
#include <stdio.h>
#include <stdlib.h>
static int faux_system(const char *c) { (void)c; return 0; }
#define system faux_system   /* pas de "cls" / "PAUSE" pendant les tests */
#define main bola_main       /* on renomme le main du jeu pour garder celui des tests */
#include "../Bola.c"
#undef main

static int echecs = 0;

/* Remplit la grille sans AUCUN alignement : symbole = 'A' + (variation) */
static void grille_sans_alignement(struct boule g[TAILLE_L][TAILLE_C])
{
    int i, j;
    for (i = 0; i < TAILLE_L; i++)
        for (j = 0; j < TAILLE_C; j++)
        {
            g[i][j].couleur = 0;
            /* barres a 0, boules : motif qui ne repete jamais 3 fois */
            g[i][j].symbole = ((i + j) % 2) ? 'A' + (i * 3 + j) % 7 : 0;
        }
}

static void verifier(const char *nom, struct boule g[TAILLE_L][TAILLE_C],
                     int k_attendu, int score_attendu)
{
    int score = 0, k = -1;
    COMPARAISON_SCORE(g, &score, &k);
    if (k != k_attendu || score != score_attendu)
    {
        printf("ECHEC  %-45s k=%d (attendu %d) score=%d (attendu %d)\n",
               nom, k, k_attendu, score, score_attendu);
        echecs++;
    }
    else
        printf("OK     %-45s k=%d score=%d\n", nom, k, score);
}

int main(void)
{
    struct boule g[TAILLE_L][TAILLE_C];
    int i, j, score, k;

    grille_sans_alignement(g);
    verifier("grille sans alignement", g, 0, 0);

    /* Horizontal, ligne paire (boules en j impair), en BOUT de ligne */
    grille_sans_alignement(g);
    g[0][13].symbole = g[0][15].symbole = g[0][17].symbole = 'Z';
    verifier("horizontal de 3 en bout de ligne (ligne 1)", g, 1, 3);

    /* Horizontal ligne impaire (j pair) : 3 boules -> 3 points (pas 2) */
    grille_sans_alignement(g);
    g[1][0].symbole = g[1][2].symbole = g[1][4].symbole = 'Z';
    verifier("horizontal de 3 en debut de ligne (ligne 2)", g, 1, 3);

    grille_sans_alignement(g);
    g[1][14].symbole = g[1][16].symbole = g[1][18].symbole = 'Z';
    verifier("horizontal de 3 en bout de ligne (ligne 2)", g, 1, 3);

    /* Une paire de 2 ne doit PAS exploser */
    grille_sans_alignement(g);
    g[4][5].symbole = g[3][6].symbole = 'Z';
    verifier("paire diagonale de 2 : rien", g, 0, 0);

    /* Diagonale "/" au milieu */
    grille_sans_alignement(g);
    g[5][4].symbole = g[4][5].symbole = g[3][6].symbole = 'Z';
    verifier("diagonale / de 3 au milieu", g, 1, 3);

    /* Diagonale "\" qui touche le bord gauche (j = 0) */
    grille_sans_alignement(g);
    g[1][0].symbole = g[2][1].symbole = g[3][2].symbole = 'Z';
    verifier("diagonale \\ de 3 depuis le bord gauche", g, 1, 3);

    /* Diagonale "\" du coin haut-droit (ancienne boucle jamais executee) */
    grille_sans_alignement(g);
    g[0][15].symbole = g[1][16].symbole = g[2][17].symbole = 'Z';
    verifier("diagonale \\ du coin haut-droit", g, 1, 3);

    /* Diagonale "/" qui finit au bord droit */
    grille_sans_alignement(g);
    g[3][16].symbole = g[2][17].symbole = g[1][18].symbole = 'Z';
    verifier("diagonale / jusqu'au bord droit", g, 1, 3);

    /* Croix : horizontal + diagonal partagent une boule -> comptee 1 fois */
    grille_sans_alignement(g);
    g[4][3].symbole = g[4][5].symbole = g[4][7].symbole = 'Z';
    g[5][4].symbole = g[3][6].symbole = 'Z';   /* "/" passant par (4,5) */
    verifier("croix : 5 boules distinctes = 5 points", g, 1, 5);

    /* Rappeler la fonction apres coup : les '1' ne rapportent rien */
    score = 0; k = -1;
    COMPARAISON_SCORE(g, &score, &k);
    if (k != 0 || score != 0) { printf("ECHEC  second appel compte encore des points\n"); echecs++; }
    else printf("OK     %-45s k=%d score=%d\n", "second appel : pas de score en double", k, score);

    /* Grille pleine du meme symbole : tout explose, aucun hors bornes */
    for (i = 0; i < TAILLE_L; i++)
        for (j = 0; j < TAILLE_C; j++)
            g[i][j].symbole = ((i + j) % 2) ? 'Z' : 0;
    verifier("grille uniforme : 76 boules", g, 1, 76);

    printf(echecs ? "\n%d test(s) en echec\n" : "\nTous les tests passent\n", echecs);
    return echecs != 0;
}
