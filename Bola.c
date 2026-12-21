/*
 * BOLA - jeu console de type "match-3" sur une grille en quinconce.
 *
 * Compilation :
 *   Windows (MinGW / Code::Blocks) : gcc Bola.c -o Bola.exe
 *   Linux / macOS                  : make        (ou cc Bola.c -o bola)
 */

#ifdef _WIN32
#include <windows.h>
#else
#define _POSIX_C_SOURCE 200809L
#include <time.h>
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <time.h>

#define TAILLE_L 8
#define TAILLE_C 19
#define NB_NIVEAUX 3
#ifndef DUREE_NIVEAU // modifiable a la compilation : -DDUREE_NIVEAU=30
#define DUREE_NIVEAU 120 /* secondes par niveau */
#endif
#define FOND 15          /* fond blanc */
#define TEXTE 0          /* texte noir */
#define TAILLE_MESSAGE 160

struct boule // assemblage de variable
{
    int symbole ;
    int couleur ;

};

/* resultat d'une partie */
enum resultat { PARTIE_GAGNEE, PARTIE_PERDUE, PARTIE_ABANDONNEE };

/* resultat de la saisie d'un coup */
enum saisie { COUP_VALIDE, COUP_INVALIDE, COUP_SAUVEGARDER, COUP_QUITTER };

/* objectif de points de chaque niveau (niveau 1 = case 0) */
static const int OBJECTIFS[NB_NIVEAUX] = { 20, 40, 80 };

/* 1 pendant la partie : les boules qui tombent sont animees */
static int animation_active = 0;

/* --- couche plateforme (Windows / Linux / macOS) --- */
void COULEUR (int texte, int fond);
void INIT_CONSOLE (void);
void RESTAURER_CONSOLE (void);
void EFFACER_ECRAN (void);
void ATTENDRE_MS (int ms);
void AFFICHER_SYMBOLE (int symbole);

/* --- saisie --- */
int lire_ligne(char *buffer, size_t taille);
int lire_entier(const char *question, int min, int max);
char lire_choix(const char *question, const char *choix_valides);
int lire_nom_fichier(char *chemin, size_t taille);
void ATTENDRE_ENTREE (void);
enum saisie LIRE_COUP (int *l1, int *c1, int *l2, int *c2, char *message);

/* --- jeu --- */
void AFF_TABLEAU (struct boule tab2[8][19]);
void AFF_ENTETE (int niveau, int score, int objectif, int temps_restant);
int CHARGEMENT (struct boule tab2[8][19]);
void SAUVEGARDE ( struct boule tab2[8][19]);
void BOULE_TOMBE (  struct boule tab2[8][19], struct boule tab1[8][19]);
void COMPARAISON_SCORE (struct boule tab2[8][19], int *score_total, int *k);
void CREER_TABLEAU (struct boule tab1[8][19], struct boule tab2[8][19]);
void ENLEVER_ALIGNEMENTS (struct boule tab2[8][19], struct boule tab1[8][19]);
enum resultat jouer_niveau (int niveau, int objectif, int duree_max, struct boule grille_chargee[8][19]);
void AFF_REGLES (void);


int main(void)
{
    int choix;
    int niveau;
    int retour_menu;
    enum resultat res;

    struct boule grille[8][19];
    int grille_chargee;

    srand((unsigned) time(NULL)); // initialiser le generateur aleatoire UNE SEULE FOIS pour tout le programme
    INIT_CONSOLE();
    atexit(RESTAURER_CONSOLE); // remet les couleurs du terminal, meme si on quitte par Ctrl+D

    for (;;) // menu principal
    {
        EFFACER_ECRAN();
        printf("\n   WELCOME TO BOLA GAME\n");
        printf("\n 1) LANCER UNE PARTIE");
        printf("\n 2) CHARGER UNE PARTIE");
        printf("\n 3) LIRE LES REGLES");
        printf("\n 4) QUITTER\n");
        choix = lire_entier("\n Votre choix (1-4) : ", 1, 4);

        if (choix == 4)
        {
            break;
        }
        if (choix == 3)
        {
            AFF_REGLES();
            continue;
        }
        grille_chargee = 0;
        if (choix == 2)
        {
            grille_chargee = CHARGEMENT(grille);
            if (!grille_chargee)
            {
                ATTENDRE_ENTREE();
                continue;
            }
        }

        printf("\n Choisissez un niveau :\n");
        for (niveau = 1; niveau <= NB_NIVEAUX; niveau++)
        {
            printf(" %d) Niveau %d : %d points en %d secondes\n",
                   niveau, niveau, OBJECTIFS[niveau-1], DUREE_NIVEAU);
        }
        niveau = lire_entier("\n Votre choix (1-3) : ", 1, NB_NIVEAUX);

        retour_menu = 0;
        while (!retour_menu) // on enchaine les parties jusqu'au retour au menu
        {
            res = jouer_niveau(niveau, OBJECTIFS[niveau-1], DUREE_NIVEAU,
                               grille_chargee ? grille : NULL);
            grille_chargee = 0; // "rejouer" repart d'une grille neuve
            if (res == PARTIE_ABANDONNEE)
            {
                break;
            }

            printf("\n\n 1) Rejouer le niveau %d", niveau);
            printf("\n 2) Retour au menu");
            printf("\n 3) Quitter");
            if (res == PARTIE_GAGNEE && niveau < NB_NIVEAUX)
            {
                printf("\n 4) Niveau suivant (niveau %d)", niveau + 1);
                choix = lire_entier("\n Votre choix (1-4) : ", 1, 4);
            }
            else
            {
                printf("\n");
                choix = lire_entier("\n Votre choix (1-3) : ", 1, 3);
            }

            if (choix == 2)
            {
                retour_menu = 1;
            }
            else if (choix == 3)
            {
                return 0;
            }
            else if (choix == 4)
            {
                niveau++;
            }
        }
    }

    return 0;
}


/* Joue un niveau complet (sur grille_chargee si elle n'est pas NULL).
   Renvoie gagne, perdu ou abandon (Q). */
enum resultat jouer_niveau (int niveau, int objectif, int duree_max, struct boule grille_chargee[8][19])
{
    struct boule tab1[8][19]; // reserve de boules (une ligne par symbole)
    struct boule tab2[8][19]; // grille de jeu
    struct boule tampon;
    char message[TAILLE_MESSAGE] = "";
    int score_total = 0;
    int score_avant;
    int k;
    int l1, c1, l2, c2;
    int ecoule;
    time_t debut;
    time_t debut_pause;
    enum saisie saisie;

    printf("\n CREATION DU TABLEAU, VEUILLEZ PATIENTER\n");
    CREER_TABLEAU(tab1, tab2);
    if (grille_chargee != NULL)
    {
        memcpy(tab2, grille_chargee, sizeof tab2);
        ENLEVER_ALIGNEMENTS(tab2, tab1);
    }

    debut = time(NULL);

    for (;;)
    {
        ecoule = (int) difftime(time(NULL), debut);

        if (score_total >= objectif || ecoule >= duree_max)
        {
            break;
        }

        EFFACER_ECRAN();
        AFF_ENTETE(niveau, score_total, objectif, duree_max - ecoule);
        AFF_TABLEAU(tab2);
        if (message[0] != '\0')
        {
            printf("\n\n %s", message);
        }
        printf("\n\n Boules a permuter (ex : B1 D1), S = sauvegarder, Q = quitter : ");

        message[0] = '\0';
        saisie = LIRE_COUP(&l1, &c1, &l2, &c2, message);

        if (saisie == COUP_QUITTER)
        {
            return PARTIE_ABANDONNEE;
        }
        if (saisie == COUP_SAUVEGARDER) // le chronometre est en pause pendant la sauvegarde
        {
            debut_pause = time(NULL);
            SAUVEGARDE(tab2);
            ATTENDRE_ENTREE();
            debut += time(NULL) - debut_pause;
            continue;
        }

        // le temps est verifie apres chaque saisie, meme invalide
        if (difftime(time(NULL), debut) >= duree_max)
        {
            break;
        }

        if (saisie == COUP_INVALIDE)
        {
            continue;
        }

        // permutation des deux boules
        tampon = tab2[l1][c1];
        tab2[l1][c1] = tab2[l2][c2];
        tab2[l2][c2] = tampon;

        score_avant = score_total;
        COMPARAISON_SCORE(tab2, &score_total, &k);

        if (k != 1) // pas d'alignement : on annule la permutation
        {
            tampon = tab2[l1][c1];
            tab2[l1][c1] = tab2[l2][c2];
            tab2[l2][c2] = tampon;
            snprintf(message, TAILLE_MESSAGE,
                     "Cette permutation ne forme aucun alignement de 3 boules. Essayez encore.");
            continue;
        }

        // les boules tombent jusqu'a ce qu'il n'y ait plus d'alignement ;
        // le chronometre est mis en pause pendant l'animation
        debut_pause = time(NULL);
        animation_active = 1;
        do
        {
            BOULE_TOMBE(tab2, tab1);
            COMPARAISON_SCORE(tab2, &score_total, &k);
        }
        while (k == 1);
        animation_active = 0;
        debut += time(NULL) - debut_pause;

        snprintf(message, TAILLE_MESSAGE, "Bien joue ! +%d points", score_total - score_avant);
    }

    //RESULTAT DE LA PARTIE
    ecoule = (int) difftime(time(NULL), debut);
    EFFACER_ECRAN();
    AFF_ENTETE(niveau, score_total, objectif, duree_max - ecoule);
    AFF_TABLEAU(tab2);

    if (score_total >= objectif)
    {
        printf("\n\n VOUS AVEZ GAGNE LE NIVEAU %d !!!", niveau);
        return PARTIE_GAGNEE;
    }

    printf("\n\n TEMPS ECOULE : VOUS AVEZ PERDU (%d / %d points)", score_total, objectif);
    return PARTIE_PERDUE;
}


/* Remplit la reserve tab1 et cree une grille de jeu sans alignement de depart. */
void CREER_TABLEAU (struct boule tab1[8][19], struct boule tab2[8][19])
{
    char tabsymbole[]= {'\xA9','\xB6','\xF8','\x24','\x26','\x40','\x80','\xA5'};
    int tabcouleur[]= {1,2,4,9,10,11,13,0};
    int i, j;

    for (i = 0; i < TAILLE_L; i++) // une ligne de la reserve = un symbole
    {
        for (j = 0; j < TAILLE_C; j++)
        {
            tab1[i][j].symbole = tabsymbole[i];
            tab1[i][j].couleur = tabcouleur[i];
        }
    }

    for (i = 0; i < TAILLE_L; i++) //MELANGER LE TABLEAU
    {
        for (j = 0; j < TAILLE_C; j++)
        {
            if ((i + j) % 2 == 0) // case "barre" de la quinconce
            {
                tab2[i][j].symbole = 0;
                tab2[i][j].couleur = TEXTE;
            }
            else
            {
                tab2[i][j] = tab1[rand() % TAILLE_L][rand() % TAILLE_C];
            }
        }
    }

    ENLEVER_ALIGNEMENTS(tab2, tab1);
}


/* Le joueur ne doit commencer avec aucun alignement (sans animation ni points). */
void ENLEVER_ALIGNEMENTS (struct boule tab2[8][19], struct boule tab1[8][19])
{
    int k;
    int score_ignore = 0;

    animation_active = 0;
    COMPARAISON_SCORE(tab2, &score_ignore, &k);
    while (k == 1)
    {
        BOULE_TOMBE(tab2, tab1);
        COMPARAISON_SCORE(tab2, &score_ignore, &k);
    }
}


void AFF_REGLES (void)
{
    EFFACER_ECRAN();
    printf("\n REGLES DU JEU\n");
    printf("\n La grille de jeu contient 8 lignes composees chacune, alternativement, de 9 et 10 boules.");
    printf("\n\n Pour jouer, selectionnez deux boules qui se touchent : sur la meme ligne,");
    printf("\n ou en diagonale sur la ligne du dessus ou du dessous.");
    printf("\n\n Si en les permutant il se forme au moins une ligne (horizontale ou diagonale)");
    printf("\n de 3 boules de meme symbole, la permutation est acceptee. Ces boules sont supprimees,");
    printf("\n les boules situees au-dessus tombent et les cases vides sont remplies par d'autres boules.");
    printf("\n\n Chaque boule supprimee rapporte 1 point. Atteignez l'objectif du niveau avant la fin du temps.");
    printf("\n\n SAISIE : tapez la colonne (lettre) puis la ligne (chiffre) des deux boules,");
    printf("\n par exemple  B1 D1  ou  c2 d3.\n S sauvegarde la grille, Q revient au menu.\n");
    ATTENDRE_ENTREE();
}


/* Ligne d'etat toujours visible au-dessus de la grille. */
void AFF_ENTETE (int niveau, int score, int objectif, int temps_restant)
{
    if (temps_restant < 0)
    {
        temps_restant = 0;
    }
    printf("\n  NIVEAU %d   |   SCORE : %d / %d   |   TEMPS RESTANT : %d s\n",
           niveau, score, objectif, temps_restant);
}


void AFF_TABLEAU (struct boule tab2[8][19])
{
    int i, j;

    // une colonne = 2 caracteres, chaque boule est sous sa lettre
    printf("\n     ");
    for (j = 0; j < TAILLE_C; j++)
    {
        printf("%c ", 'A' + j);
    }

    for (i = 0; i < TAILLE_L; i++)
    {
        printf("\n  %d  ", i + 1);
        for (j = 0; j < TAILLE_C; j++)
        {
            if (tab2[i][j].symbole == 0 || tab2[i][j].symbole == '1') // barre ou boule explosee
            {
                printf("  ");
            }
            else
            {
                COULEUR(tab2[i][j].couleur, FOND);
                AFFICHER_SYMBOLE(tab2[i][j].symbole);
                COULEUR(TEXTE, FOND);
                printf(" ");
            }
        }
        printf(" %d", i + 1);
    }
    printf("\n");
    fflush(stdout);
}

//-----------------       DETECTION DES ALIGNEMENTS        --------------------------------------------

// Principe : pour chaque direction on parcourt les "series" de boules identiques
// et on MARQUE (dans un tableau a part) celles qui forment une serie de 3 ou plus.
// On ne touche a la grille qu'a la fin, une fois toutes les directions lues :
// une boule qui fait partie de deux alignements (ex. horizontal + diagonal)
// n'est donc comptee qu'une seule fois.

#define ALIGNEMENT_MIN 3
#define BOULE_DETRUITE '1'

// Renvoie 1 si (i, j) est dans la grille ET contient une vraie boule.
// C'est le SEUL endroit ou l'on verifie les bornes : toute lecture de tab2
// passe par ici, donc plus de tab2[i][-1] ni de tab2[8][...].
static int case_valide(struct boule tab2[TAILLE_L][TAILLE_C], int i, int j)
{
    if (i < 0 || i >= TAILLE_L || j < 0 || j >= TAILLE_C)
        return 0;                          // hors du tableau
    if ((i + j) % 2 == 0)
        return 0;                          // c'est une barre, pas une boule
    if (tab2[i][j].symbole == 0 || tab2[i][j].symbole == BOULE_DETRUITE)
        return 0;                          // case vide : ne s'aligne avec rien
    return 1;
}

// Parcourt TOUTES les series dans la direction (di, dj) et marque celles
// de longueur >= ALIGNEMENT_MIN dans marque[][].
static void parcourir_direction(struct boule tab2[TAILLE_L][TAILLE_C],
                                int marque[TAILLE_L][TAILLE_C],
                                int di, int dj)
{
    int i, j, n, longueur;

    for (i = 0; i < TAILLE_L; i++)
    {
        for (j = 0; j < TAILLE_C; j++)
        {
            if (!case_valide(tab2, i, j))
                continue;

            // On ne demarre une serie que sur sa PREMIERE boule : si la case
            // precedente (i-di, j-dj) contient le meme symbole, cette serie a
            // deja ete comptee a partir de la case precedente.
            if (case_valide(tab2, i - di, j - dj) &&
                tab2[i - di][j - dj].symbole == tab2[i][j].symbole)
                continue;

            // On avance tant que la case suivante existe et a le meme symbole.
            // La derniere case de la ligne/diagonale est bien incluse.
            longueur = 1;
            while (case_valide(tab2, i + longueur * di, j + longueur * dj) &&
                   tab2[i + longueur * di][j + longueur * dj].symbole == tab2[i][j].symbole)
            {
                longueur++;
            }

            if (longueur >= ALIGNEMENT_MIN)
            {
                for (n = 0; n < longueur; n++)       // n < longueur : exactement "longueur" boules
                    marque[i + n * di][j + n * dj] = 1;
            }
        }
    }
}

// Une fonction par direction : plus lisible dans COMPARAISON_SCORE,
// mais toutes reutilisent le meme parcours (pas de copier-coller).
static void aligner_horizontal(struct boule tab2[TAILLE_L][TAILLE_C], int marque[TAILLE_L][TAILLE_C])
{
    parcourir_direction(tab2, marque, 0, 2);     // "-"
}

static void aligner_diagonale_montante(struct boule tab2[TAILLE_L][TAILLE_C], int marque[TAILLE_L][TAILLE_C])
{
    parcourir_direction(tab2, marque, -1, 1);    // "/"
}

static void aligner_diagonale_descendante(struct boule tab2[TAILLE_L][TAILLE_C], int marque[TAILLE_L][TAILLE_C])
{
    parcourir_direction(tab2, marque, 1, 1);     // "\"
}

// Cherche tous les alignements de 3 boules ou plus.
//  - *k vaut 1 s'il y en a au moins un, 0 sinon
//  - les boules alignees sont remplacees par BOULE_DETRUITE ('1')
//  - *score_total augmente de 1 par boule detruite (une seule fois par boule)
void COMPARAISON_SCORE (struct boule tab2[TAILLE_L][TAILLE_C], int *score_total, int *k)
{
    int marque[TAILLE_L][TAILLE_C] = {{0}};   // tout a 0 : aucune boule marquee
    int i, j;
    int points = 0;

    aligner_horizontal(tab2, marque);
    aligner_diagonale_montante(tab2, marque);
    aligner_diagonale_descendante(tab2, marque);

    for (i = 0; i < TAILLE_L; i++)
    {
        for (j = 0; j < TAILLE_C; j++)
        {
            if (marque[i][j])
            {
                tab2[i][j].symbole = BOULE_DETRUITE;
                points++;
            }
        }
    }

    *k = (points > 0);
    *score_total += points;

}


void BOULE_TOMBE (  struct boule tab2[8][19], struct boule tab1[8][19])
{
    int i,j;
    int lignetombe;
    int colonnetombe;


    for ( i=0 ; i <TAILLE_L ; i++ )
    {
        for (j=0; j<TAILLE_C; j++)

        {
            if ( tab2[i][j].symbole == '1') //Si il y a un vide
            {

                //Faire tomber la boule a droite
                lignetombe = i;
                colonnetombe = j;
                while (lignetombe != 0 && colonnetombe != TAILLE_C-1) //tant que la case qui est au dessus est vide chercher la case encore auddessus, se placer sur la case encore au dessus sauf qi on a atteint la fin du tableau
                {
                    tab2[lignetombe][colonnetombe] = tab2[lignetombe-1][colonnetombe+1]; // la boule qui etait au dessus a droite du vide descend
                    tab2[lignetombe-1][colonnetombe+1].symbole = '1' ; //Le vide monte en haut a droite
                    lignetombe -- ; //On change les indices tant qu'on est pas arrive sur bord haut ou bord droit du tableau
                    colonnetombe ++ ;
                }
                //QUAND ON EST ARRIVE A UN BORD DU TABLEAU (EN HAUT ou A DROITE), ON FAIT APPARAITRE UNE NOUVELLE BOULE A LA PLACE DU VIDE
                tab2[lignetombe][colonnetombe] = tab1 [rand () %8][rand() %19]; //On tire une boule aleatoirement dans le tab1

                //Animation : une image par boule qui tombe
                if (animation_active)
                {
                    EFFACER_ECRAN();
                    AFF_TABLEAU(tab2);
                    ATTENDRE_MS(120);
                }
            }

        }


    }

}


/* ------------------------- COUCHE PLATEFORME ------------------------- */

#ifdef _WIN32

void COULEUR (int texte, int fond)
{
//0=noir 15=blanc
//1=bleu fonce, 2=vert fonce, 3=turquoise fonce, 4=rouge fonce, 5=violet fonce
//6=vert kaki, 7=gris clair, 8=gris fonce
//9=bleu fluo, 10=vert fluo, 11=turquoise fluo, 12=rouge fluo, 13=violet fluo
//14=jaune
    HANDLE H = GetStdHandle(STD_OUTPUT_HANDLE);
    SetConsoleTextAttribute(H,fond*16+texte);
}

void EFFACER_ECRAN (void)
{
    system("cls");
}

void ATTENDRE_MS (int ms)
{
    Sleep(ms);
}

void AFFICHER_SYMBOLE (int symbole)
{
    putchar(symbole); // la console Windows utilise la page de code 850
}

#else

/* Convertit une couleur de console Windows (0-15) en code ANSI. */
static int COULEUR_ANSI (int c)
{
    int base = ((c & 4) ? 1 : 0) | ((c & 2) ? 2 : 0) | ((c & 1) ? 4 : 0);
    return base + ((c & 8) ? 60 : 0);
}

void COULEUR (int texte, int fond)
{
    printf("\033[%d;%dm", 30 + COULEUR_ANSI(texte), 40 + COULEUR_ANSI(fond));
}

void EFFACER_ECRAN (void)
{
    printf("\033[2J\033[H");
    fflush(stdout);
}

void ATTENDRE_MS (int ms)
{
    struct timespec t;
    fflush(stdout);
    t.tv_sec = ms / 1000;
    t.tv_nsec = (long) (ms % 1000) * 1000000L;
    nanosleep(&t, NULL);
}

/* Les symboles sont en page de code 850 : on les traduit en UTF-8. */
void AFFICHER_SYMBOLE (int symbole)
{
    switch ((unsigned char) symbole)
    {
    case 0xA9: fputs("\xC2\xAE", stdout); break; // (R)
    case 0xB6: fputs("\xC3\x82", stdout); break; // A circonflexe
    case 0xF8: fputs("\xC2\xB0", stdout); break; // degre
    case 0x80: fputs("\xC3\x87", stdout); break; // C cedille
    case 0xA5: fputs("\xC3\x91", stdout); break; // N tilde
    default:   putchar(symbole);           break;
    }
}

#endif

void INIT_CONSOLE (void)
{
    COULEUR(TEXTE, FOND); //fond blanc, texte noir
    EFFACER_ECRAN();
}

void RESTAURER_CONSOLE (void)
{
#ifdef _WIN32
    COULEUR(7, 0);
#else
    printf("\033[0m");
#endif
    printf("\n");
    fflush(stdout);
}


/* ------------------------------ SAISIE ------------------------------ */

void ATTENDRE_ENTREE (void)
{
    char ligne[64];
    printf("\n Appuyez sur Entree pour continuer...");
    lire_ligne(ligne, sizeof ligne);
}

/* Lit une case "B3" a partir de *p. Renvoie 1 si la lecture a reussi. */
static int LIRE_CASE (const char **p, int *ligne, int *colonne)
{
    const char *s = *p;
    int n = 0;

    while (*s != '\0' && !isalnum((unsigned char) *s)) // separateurs : espace, tiret, virgule...
    {
        s++;
    }
    if (!isalpha((unsigned char) *s))
    {
        return 0;
    }
    *colonne = toupper((unsigned char) *s) - 'A';
    s++;
    if (!isdigit((unsigned char) *s))
    {
        return 0;
    }
    while (isdigit((unsigned char) *s))
    {
        if (n < 100)
        {
            n = n * 10 + (*s - '0');
        }
        s++;
    }
    *ligne = n - 1;
    *p = s;
    return 1;
}

static int EST_UNE_BOULE (int ligne, int colonne)
{
    return ligne >= 0 && ligne < TAILLE_L && colonne >= 0 && colonne < TAILLE_C
           && (ligne + colonne) % 2 == 1;
}

/* Lit un coup du type "B1 D1". Tout est verifie avant d'acceder a la grille. */
enum saisie LIRE_COUP (int *l1, int *c1, int *l2, int *c2, char *message)
{
    char ligne[64];
    const char *p = ligne;
    int dl, dc;

    if (!lire_ligne(ligne, sizeof ligne))
    {
        snprintf(message, TAILLE_MESSAGE, "Saisie trop longue.");
        return COUP_INVALIDE;
    }

    while (isspace((unsigned char) *p))
    {
        p++;
    }
    if (p[0] != '\0' && (p[1] == '\0' || isspace((unsigned char) p[1])))
    {
        if (toupper((unsigned char) p[0]) == 'Q')
        {
            return COUP_QUITTER;
        }
        if (toupper((unsigned char) p[0]) == 'S')
        {
            return COUP_SAUVEGARDER;
        }
    }

    if (!LIRE_CASE(&p, l1, c1) || !LIRE_CASE(&p, l2, c2))
    {
        snprintf(message, TAILLE_MESSAGE,
                 "Saisie non comprise. Tapez la colonne puis la ligne de deux boules, ex : B1 D1");
        return COUP_INVALIDE;
    }
    if (!EST_UNE_BOULE(*l1, *c1))
    {
        snprintf(message, TAILLE_MESSAGE, "Il n'y a pas de boule en %c%d.", 'A' + *c1, *l1 + 1);
        return COUP_INVALIDE;
    }
    if (!EST_UNE_BOULE(*l2, *c2))
    {
        snprintf(message, TAILLE_MESSAGE, "Il n'y a pas de boule en %c%d.", 'A' + *c2, *l2 + 1);
        return COUP_INVALIDE;
    }

    dl = abs(*l2 - *l1);
    dc = abs(*c2 - *c1);
    if (!((dl == 0 && dc == 2) || (dl == 1 && dc == 1))) // voisines dans la quinconce
    {
        snprintf(message, TAILLE_MESSAGE,
                 "Les boules %c%d et %c%d ne se touchent pas.", 'A' + *c1, *l1 + 1, 'A' + *c2, *l2 + 1);
        return COUP_INVALIDE;
    }
    return COUP_VALIDE;
}


//-----------------       SAISIES SECURISEES        --------------------------------------------

// Lit une ligne entiere au clavier avec fgets (jamais de depassement : fgets s'arrete a taille-1).
// Retourne 1 si la ligne est correcte, 0 si elle etait trop longue (le reste est jete
// pour ne pas polluer la saisie suivante). Si le clavier est ferme (fin de fichier), on quitte
// proprement au lieu de boucler a l'infini.
int lire_ligne(char *buffer, size_t taille)
{
    if (fgets(buffer, (int)taille, stdin) == NULL)
    {
        printf("\nFin de la saisie, au revoir !\n");
        exit(EXIT_SUCCESS);
    }

    size_t longueur = strcspn(buffer, "\n");
    if (buffer[longueur] == '\n')
    {
        buffer[longueur] = '\0'; // on retire le retour a la ligne
        return 1;
    }

    // Pas de '\n' : la ligne depasse le tampon, on vide le reste de la ligne (remplace fflush(stdin))
    int c;
    while ((c = getchar()) != '\n' && c != EOF)
    {
    }
    return 0;
}

// Demande un entier entre min et max (inclus) et redemande tant que la saisie est invalide :
// lettres, nombre hors limites, texte apres le nombre ("3abc") ou ligne vide.
int lire_entier(const char *question, int min, int max)
{
    char ligne[64];

    while (1)
    {
        printf("%s", question);
        if (lire_ligne(ligne, sizeof ligne))
        {
            char *fin = NULL;
            errno = 0;
            long valeur = strtol(ligne, &fin, 10);

            while (isspace((unsigned char)*fin)) // on tolere des espaces apres le nombre
            {
                fin++;
            }
            if (fin != ligne && *fin == '\0' && errno == 0 && valeur >= min && valeur <= max)
            {
                return (int)valeur;
            }
        }
        printf("\n Saisie invalide : entrez un nombre entre %d et %d.\n", min, max);
    }
}

// Demande une lettre parmi choix_valides (ex : "CQ"). Les minuscules sont acceptees.
char lire_choix(const char *question, const char *choix_valides)
{
    char ligne[64];

    while (1)
    {
        printf("%s", question);
        if (lire_ligne(ligne, sizeof ligne))
        {
            char *p = ligne;
            while (isspace((unsigned char)*p))
            {
                p++;
            }
            char choix = (char)toupper((unsigned char)p[0]);
            char *suite = p + (p[0] != '\0');
            while (isspace((unsigned char)*suite))
            {
                suite++;
            }
            if (choix != '\0' && *suite == '\0' && strchr(choix_valides, choix) != NULL)
            {
                return choix;
            }
        }
        printf("\n Saisie invalide : tapez une des lettres %s.\n", choix_valides);
    }
}

// Demande un nom de fichier et construit "nom.txt" dans chemin, sans jamais deborder :
// snprintf ecrit au plus taille-1 caracteres et indique s'il a du tronquer.
// Retourne 1 si le chemin est pret.
int lire_nom_fichier(char *chemin, size_t taille)
{
    char nom[32];

    while (1)
    {
        printf("Nom du fichier (sans extension, 30 caracteres max) : ");
        if (!lire_ligne(nom, sizeof nom))
        {
            printf("\n Nom trop long.\n");
            continue;
        }
        if (nom[0] == '\0' || strpbrk(nom, "\\/:*?\"<>|") != NULL)
        {
            printf("\n Nom invalide : il ne doit pas etre vide ni contenir \\ / : * ? \" < > |\n");
            continue;
        }

        int ecrit = snprintf(chemin, taille, "%s.txt", nom);
        if (ecrit < 0 || (size_t)ecrit >= taille)
        {
            printf("\n Nom trop long.\n");
            continue;
        }
        return 1;
    }
}


//FONCTION SAUVEGARDE
void SAUVEGARDE ( struct boule tab2[8][19])
{
    FILE *fichier;
    int i ;
    int j ;
    char nomfichier [64];

    printf("\nSauvegarde de la partie.\n");
    lire_nom_fichier(nomfichier, sizeof nomfichier);

    fichier=fopen(nomfichier,"w"); //ouvrir le fichier en ecriture (w : efface le fichier s'il existe)
    if (fichier == NULL) // fopen peut echouer (droits, disque plein, dossier protege...)
    {
        printf("\nImpossible de creer %s : la partie n'a pas ete sauvegardee.\n", nomfichier);
        return;
    }

    for (i=0 ; i< TAILLE_L ; i++)
    {
        for (j=0; j<TAILLE_C; j++)
        {
            fprintf ( fichier, "%d %d\n", tab2[i][j].couleur, tab2[i][j].symbole); //ecrire dans le fichier
        }
    }

    if (fclose(fichier) != 0) // l'ecriture reelle sur le disque peut echouer a la fermeture
    {
        printf("\nErreur pendant l'ecriture de %s : la sauvegarde est incomplete.\n", nomfichier);
        return;
    }
    printf("\nPartie sauvegardee dans %s\n", nomfichier);
}

//FONCTION CHARGEMENT
// Retourne 1 si la grille a ete chargee, 0 sinon (dans ce cas tab2 n'est pas modifie).
int CHARGEMENT (struct boule tab2[8][19])
{
    FILE *fichier;
    int i ;
    int j;
    char nomfichier [64];
    struct boule lu[TAILLE_L][TAILLE_C]; // on lit d'abord dans un tableau temporaire

    printf("\nChargement d'une partie.\n");
    lire_nom_fichier(nomfichier, sizeof nomfichier);

    fichier=fopen(nomfichier,"r"); //ouvrir le fichier en lecture
    if (fichier == NULL)
    {
        printf("\nImpossible d'ouvrir %s.\n", nomfichier);
        return 0;
    }

    for (i=0 ; i< TAILLE_L ; i++)
    {
        for (j=0; j<TAILLE_C; j++) // j < TAILLE_C (et non i < TAILLE_C)
        {
            // fscanf retourne le nombre de valeurs lues : 2 attendues, sinon le fichier est abime
            if (fscanf ( fichier,  "%d%d", &(lu[i][j].couleur), &(lu[i][j].symbole)) != 2
                || lu[i][j].couleur < 0 || lu[i][j].couleur > 15)
            {
                printf("\nLe fichier %s est incomplet ou abime.\n", nomfichier);
                fclose(fichier);
                return 0;
            }
        }
    }
    fclose(fichier); //fermer le fichier

    memcpy(tab2, lu, sizeof lu); // tout est valide : on remplace la grille
    return 1;
}
