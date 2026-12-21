#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h> // strcspn, strchr, strpbrk, memcpy
#include <ctype.h>  // toupper, isspace
#include <errno.h>  // errno (debordement de strtol)

#define TAILLE_L 8
#define TAILLE_C 19



struct boule // assemblage de variable
{
    int symbole ;
    int couleur ;

};

void COULEUR (int texte, int fond);
int lire_ligne(char *buffer, size_t taille);
int lire_entier(const char *question, int min, int max);
char lire_choix(const char *question, const char *choix_valides);
int lire_nom_fichier(char *chemin, size_t taille);
void AFF_TABLEAU (struct boule tab2[8][19]);
int CHARGEMENT (struct boule tab2[8][19]);
void SAUVEGARDE ( struct boule tab2[8][19]);
void BOULE_TOMBE (  struct boule tab2[8][19], struct boule tab1[8][19]);
void COMPARAISON_SCORE (struct boule tab2[8][19], int *score_total, int *k);
void PERMUTATION (struct boule tab2[8][19], int *w, int *v, int *x, int *y,char *action);
int a=0;


int main()
{
    srand(time(NULL)); // initialiser le generateur aleatoire UNE SEULE FOIS pour tout le programme



//fond blanc
    COULEUR(12,15);
    system("cls"); //effacer l ecran
    COULEUR(0,15);

    struct boule tab1[8][19] ;
    struct boule tab2[8][19] ;
    //int numcase;
    int i,j;
    char tabsymbole[]= {'\xA9','\xB6','\xF8','\x24','\x26','\x40','\x80','\xA5'};
    int tabcouleur[]= {1,2,4,9,10,11,13,0};
    int debut_barre = 0; // 0 ou 1 : colonne de la premiere barre de la ligne
    int k = 0; //indicateur si la comparison est vraie =1 ou fausse =0
    int score_total = 0;

    time_t  tdepart = 0, tarrivee = 0; // 2 variable de temps
    int duree = 0 ; // la duree sera calculee pendant la partie

    int niveau = 0;


menu: // label permettant de retourner au menu
    //tab[i][j]=tabsymbole[numcase];
    printf("\n   WELCOME TO BOLA GAME\n ");

    int Menu1 = lire_entier("\n 1) LANCER UNE PARTIE\n 2) LIRE LES REGLES\n", 1, 2);
    if (Menu1 == 2) //AFFICHER LES REGLES
    {
        printf("\nLa grille de jeu contient 8 lignes composees chacunes,alternativement, de 9 et 10 boules. \n\nPour jouer, le joueur doit selectionner deux boules qui se touchent.\n\nSi en les permutant, il se forme au moins une ligne (horizontale ou diagonale) de 3 boules de meme symbole,\n\nla permutation est acceptee. Toutes ces boules sont supprimees, \n\nles boules situees au-dessus dans la grille tombent et les cases vides sont remplies par d autres boules.");
        Menu1 = lire_entier("\n\n\n 1) LANCER UNE PARTIE\n 2) LIRE LES REGLES\n", 1, 2);
    }



    if(Menu1 == 1)
    {
        niveau = lire_entier("1 : Niveau 1\n2 : Niveau 2\n3 : Niveau 3\n", 1, 3);

        if(niveau == 1)
        {


        printf("CREATION DU TABLEAU, VEUILLEZ PATIENTER\n");
        Sleep(600); //attendre 600 ms

        for ( i=0 ; i <TAILLE_L ; i++ ) // tant qu'on pas remplie toute les colonnes
        {


            for (j=0; j<TAILLE_C; j++) // tant qu'on est pas arriv� jusqu'� la fin de la ligne

                tab1[i][j].symbole = 0; // remplir par des 0


        }

        for ( i=0 ; i <TAILLE_L ; i++ ) // tant qu'on pas remplie toute les colonnes

        {

            for (j=0; j<TAILLE_C; j++)
            {

                // tant qu'on est pas arriv� jusqu'� la fin de la ligne

                tab1[i][j].symbole=tabsymbole[i];

                tab1[i][j].couleur=tabcouleur[i];

            }

        }
        //MELANGER LE TABLEAU




        for ( i=0 ; i <TAILLE_L ; i++ ) // on se d�place dans le tableau
        {
            for (j=0; j<TAILLE_C; j++)
            {
                tab2[i][j] = tab1 [rand () %8][rand () %19]; // prend un symbole al�atoire dans le tableau
            }
        }
        debut_barre = 0;
        for(i=0; i<TAILLE_L; i++) // toute les barres valent 0
        {
            for (j=debut_barre; j<19; j+=2)
            {
                tab2[i][j].symbole = 0;
            }
            debut_barre = (debut_barre+1)%2; // soit 0 ou 1 pour les lignes pair on commence � 0 et pour les imapirs � 1
        }

        // TRAITEMENT DU TABLEAU CREER POUR QUE LE JOUEUR NE COMMENCE AVEC AUCUN ALIGEMENT

        COMPARAISON_SCORE (tab2, &score_total, &k);

        while (k == 1) //tant que la comparaison est vraie
        {// cond
            BOULE_TOMBE(tab2, tab1);
            COMPARAISON_SCORE (tab2, &score_total, &k); // variables auxquelles ont fait appel //adresse du pointeur    //k verifie la comparaison
        }
        AFF_TABLEAU (tab2);

        score_total = 0; //On r�initialise le score  du joueur � z�ro

        int x = 0; // les coordonn�es nous permettant de faire la permutation inverse lorsque le joueur effectue une permutation non autoris�e
        int y = 0;
        int v = 0 ;
        int w = 0;
        char action;

        duree=0;
        time(&tdepart);


        printf("\nvotre score est %d", score_total);
        printf("\n\nduree = %d", duree);
        system("PAUSE");

        while ((score_total < 20) && (duree < 120)) //
        {

            AFF_TABLEAU(tab2);

            PERMUTATION (tab2, &w, &v, &x, &y,&action);
            if(action=='Q'){
                goto menu;
            } // permutation de boules

            struct boule tampon2;

            COMPARAISON_SCORE (tab2, &score_total, &k); //on compare les aligements du tableau pour voir si la permutation  est bonne

            while( k != 1) //tant que la pemrutation est fausse
            {
                tampon2= tab2[w][v];
                tab2[w][v] =  tab2[x][y];
                tab2[x][y] = tampon2;

                AFF_TABLEAU (tab2);

                printf("\nVotre pemutation n'engendre aucun n'alignement de 3 boules ou plus. \n Veuillez recommencer");

                printf("votre score est %d", score_total);

                PERMUTATION (tab2, &w, &v, &x, &y,&action);
                if(action=='Q'){
                goto menu;
                }

                COMPARAISON_SCORE (tab2, &score_total, &k);

            }


            // La permutation est valide : COMPARAISON_SCORE vient deja de marquer
            // les boules et de compter les points. On ne la rappelle PAS ici
            // (sinon le score serait compte deux fois) : on fait tomber les boules.
            while (k == 1) // si il y a un alignement
        {
            BOULE_TOMBE(tab2, tab1);
            COMPARAISON_SCORE (tab2, &score_total, &k);
        }



            time(&tarrivee);// temps � la fin de la boucle
            duree= difftime( tarrivee, tdepart); // nbrre de secondes ecoulees entre t1 et t2

            printf("\n\nvotre score est %d", score_total);
            printf("\nduree = %d", duree);
        }


        //RESULTAT DE LA PARTIE
        if (score_total >= 20 && duree <= 120)
        {
            printf("\n\nVOUS AVEZ GAGNE LE NIVEAU 1 !!!"); //SI LE JOUEUR A FAIT 20 PERMUTATIONS DANS LE TEMPS IMPARTIE
        }
        else
        {
            printf("\n\n VOUS AVEZ PERDU");  //SI LE JOUEUR N'A PAS FAIT 20 PERMUTATIONS DANS LE TEMPS IMPARTIE
        }

    }

    //-----------------------------NIVEAU 2----------------------------


    if (niveau == 2)
    {
        printf("CREATION DU TABLEAU, VEUILLEZ PATIENTER\n");
        Sleep(600); //attendre 600 ms

        for ( i=0 ; i <TAILLE_L ; i++ ) // tant qu'on pas remplie toute les colonnes
        {


            for (j=0; j<TAILLE_C; j++) // tant qu'on est pas arriv� jusqu'� la fin de la ligne

                tab1[i][j].symbole = 0; // remplir par des 0


        }

        for ( i=0 ; i <TAILLE_L ; i++ ) // tant qu'on pas remplie toute les colonnes

        {

            for (j=0; j<TAILLE_C; j++)
            {

                // tant qu'on est pas arriv� jusqu'� la fin de la ligne

                tab1[i][j].symbole=tabsymbole[i];

                tab1[i][j].couleur=tabcouleur[i];

            }

        }
        //MELANGER LE TABLEAU




        for ( i=0 ; i <TAILLE_L ; i++ ) // on se d�place dans le tableau
        {
            for (j=0; j<TAILLE_C; j++)
            {
                tab2[i][j] = tab1 [rand () %8][rand () %19]; // prend un symbole al�atoire dans le tableau
            }
        }
        debut_barre = 0;
        for(i=0; i<TAILLE_L; i++) // toute les barres valent 0
        {
            for (j=debut_barre; j<19; j+=2)
            {
                tab2[i][j].symbole = 0;
            }
            debut_barre = (debut_barre+1)%2; // soit 0 ou 1 pour les lignes pair on commence � 0 et pour les imapirs � 1
        }

        // TRAITEMENT DU TABLEAU CREER POUR QUE LE JOUEUR NE COMMENCE AVEC AUCUN ALIGEMENT

        COMPARAISON_SCORE (tab2, &score_total, &k);

        while (k == 1) //tant que la comparaison est vraie
        {// cond
            BOULE_TOMBE(tab2, tab1);
            COMPARAISON_SCORE (tab2, &score_total, &k); // variables auxquelles ont fait appel //adresse du pointeur    //k verifie la comparaison
        }
        AFF_TABLEAU (tab2);

        score_total = 0; //On r�initialise le score  du joueur � z�ro

        int x = 0; // les coordonn�es nous permettant de faire la permutation inverse lorsque le joueur effectue une permutation non autoris�e
        int y = 0;
        int v = 0 ;
        int w = 0;
        char action;

        duree=0;
        time(&tdepart);


        printf("\nvotre score est %d", score_total);
        printf("\n\nduree = %d", duree);
        system("PAUSE");

        while ((score_total < 40) && (duree < 120)) //
        {

            AFF_TABLEAU(tab2);

            PERMUTATION (tab2, &w, &v, &x, &y,&action);
            if(action=='Q'){
                goto menu;
            } // permutation de boules

            struct boule tampon2;

            COMPARAISON_SCORE (tab2, &score_total, &k); //on compare les aligements du tableau pour voir si la permutation  est bonne

            while( k != 1) //tant que la pemrutation est fausse
            {
                tampon2= tab2[w][v];
                tab2[w][v] =  tab2[x][y];
                tab2[x][y] = tampon2;

                AFF_TABLEAU (tab2);

                printf("\nVotre pemutation n'engendre aucun n'alignement de 3 boules ou plus. \n Veuillez recommencer");

                printf("votre score est %d", score_total);

                PERMUTATION (tab2, &w, &v, &x, &y,&action);
                if(action=='Q'){
                goto menu;
                }

                COMPARAISON_SCORE (tab2, &score_total, &k);

            }


            // La permutation est valide : COMPARAISON_SCORE vient deja de marquer
            // les boules et de compter les points. On ne la rappelle PAS ici
            // (sinon le score serait compte deux fois) : on fait tomber les boules.
            while (k == 1) // si il y a un alignement
        {
            BOULE_TOMBE(tab2, tab1);
            COMPARAISON_SCORE (tab2, &score_total, &k);
        }



            time(&tarrivee);// temps � la fin de la boucle
            duree= difftime( tarrivee, tdepart); // nbrre de secondes ecoulees entre t1 et t2

            printf("\n\nvotre score est %d", score_total);
            printf("\nduree = %d", duree);
        }


        //RESULTAT DE LA PARTIE
        if (score_total >= 40 && duree <= 120)
        {
            printf("\n\nVOUS AVEZ GAGNE LE NIVEAU 2 !!!"); //SI LE JOUEUR A FAIT 20 PERMUTATIONS DANS LE TEMPS IMPARTIE
        }
        else
        {
            printf("\n\n VOUS AVEZ PERDU");  //SI LE JOUEUR N'A PAS FAIT 20 PERMUTATIONS DANS LE TEMPS IMPARTIE
        }
    }

    //------------------------NIVEAU 3-------------------------------------------------

    if (niveau == 3)
    {
        printf("CREATION DU TABLEAU, VEUILLEZ PATIENTER\n");
        Sleep(600); //attendre 600 ms

        for ( i=0 ; i <TAILLE_L ; i++ ) // tant qu'on pas remplie toute les colonnes
        {


            for (j=0; j<TAILLE_C; j++) // tant qu'on est pas arriv� jusqu'� la fin de la ligne

                tab1[i][j].symbole = 0; // remplir par des 0


        }

        for ( i=0 ; i <TAILLE_L ; i++ ) // tant qu'on pas remplie toute les colonnes

        {

            for (j=0; j<TAILLE_C; j++)
            {

                // tant qu'on est pas arriv� jusqu'� la fin de la ligne

                tab1[i][j].symbole=tabsymbole[i];

                tab1[i][j].couleur=tabcouleur[i];

            }

        }
        //MELANGER LE TABLEAU




        for ( i=0 ; i <TAILLE_L ; i++ ) // on se d�place dans le tableau
        {
            for (j=0; j<TAILLE_C; j++)
            {
                tab2[i][j] = tab1 [rand () %8][rand () %19]; // prend un symbole al�atoire dans le tableau
            }
        }
        debut_barre = 0;
        for(i=0; i<TAILLE_L; i++) // toute les barres valent 0
        {
            for (j=debut_barre; j<19; j+=2)
            {
                tab2[i][j].symbole = 0;
            }
            debut_barre = (debut_barre+1)%2; // soit 0 ou 1 pour les lignes pair on commence � 0 et pour les imapirs � 1
        }

        // TRAITEMENT DU TABLEAU CREER POUR QUE LE JOUEUR NE COMMENCE AVEC AUCUN ALIGEMENT

        COMPARAISON_SCORE (tab2, &score_total, &k);

        while (k == 1) //tant que la comparaison est vraie
        {// cond
            BOULE_TOMBE(tab2, tab1);
            COMPARAISON_SCORE (tab2, &score_total, &k); // variables auxquelles ont fait appel //adresse du pointeur    //k verifie la comparaison
        }
        AFF_TABLEAU (tab2);

        score_total = 0; //On r�initialise le score  du joueur � z�ro

        int x = 0; // les coordonn�es nous permettant de faire la permutation inverse lorsque le joueur effectue une permutation non autoris�e
        int y = 0;
        int v = 0 ;
        int w = 0;
        char action;

        duree=0;
        time(&tdepart);


        printf("\nvotre score est %d", score_total);
        printf("\n\nduree = %d", duree);
        system("PAUSE");

        while ((score_total < 80) && (duree < 120)) //
        {

            AFF_TABLEAU(tab2);

            PERMUTATION (tab2, &w, &v, &x, &y,&action);
            if(action=='Q'){
                goto menu;
            } // permutation de boules

            struct boule tampon2;

            COMPARAISON_SCORE (tab2, &score_total, &k); //on compare les aligements du tableau pour voir si la permutation  est bonne

            while( k != 1) //tant que la pemrutation est fausse
            {
                tampon2= tab2[w][v];
                tab2[w][v] =  tab2[x][y];
                tab2[x][y] = tampon2;

                AFF_TABLEAU (tab2);

                printf("\nVotre pemutation n'engendre aucun n'alignement de 3 boules ou plus. \n Veuillez recommencer");

                printf("votre score est %d", score_total);

                PERMUTATION (tab2, &w, &v, &x, &y,&action);
                if(action=='Q'){
                goto menu;
                }

                COMPARAISON_SCORE (tab2, &score_total, &k);

            }


            // La permutation est valide : COMPARAISON_SCORE vient deja de marquer
            // les boules et de compter les points. On ne la rappelle PAS ici
            // (sinon le score serait compte deux fois) : on fait tomber les boules.
            while (k == 1) // si il y a un alignement
        {
            BOULE_TOMBE(tab2, tab1);
            COMPARAISON_SCORE (tab2, &score_total, &k);
        }



            time(&tarrivee);// temps � la fin de la boucle
            duree= difftime( tarrivee, tdepart); // nbrre de secondes ecoulees entre t1 et t2

            printf("\n\nvotre score est %d", score_total);
            printf("\nduree = %d", duree);
        }


        //RESULTAT DE LA PARTIE
        if (score_total >= 80 && duree <= 120)
        {
            printf("\n\nVOUS AVEZ GAGNE LE NIVEAU 4 !!!"); //SI LE JOUEUR A FAIT 20 PERMUTATIONS DANS LE TEMPS IMPARTIE
        }
        else
        {
            printf("\n\n VOUS AVEZ PERDU");  //SI LE JOUEUR N'A PAS FAIT 20 PERMUTATIONS DANS LE TEMPS IMPARTIE
        }
    }
    }
    return 0;
}



void COULEUR (int texte, int fond)
{

//0=noir 15=blanc
//1=bleu fonc�, 2=vert fonc�, 3=turquoise fonc�, 4=rouge fonc�, 5=violet fonc�
//6=vert kaki, 7=gris clair, 8=gris fonc�
//9=bleu fluo, 10=vert fluo, 11=turquoise fluo, 12=rouge fluo, 13=violet fluo
//14=jaune

    HANDLE H = GetStdHandle(STD_OUTPUT_HANDLE);
    SetConsoleTextAttribute(H,fond*16+texte);
}

void AFF_TABLEAU (struct boule tab2[8][19])
{
    int i,j;
    printf("\n                     1 1 1 1 1 1 1 1 1 1   ");
    printf("\n   1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9   ");

    for ( i=0 ; i < TAILLE_L  ; i++ )
    {
        printf("\n");

        if (i%2==0) // lignes impaires pour l'affichage mais lignes paires sur la grille
        {
            printf("  ");

            for (j=1; j<TAILLE_C; j=j+2) // on commence � la case du premeier symbole jusqu'� taille-1 , de 2 en 2
            {
                if (tab2[i][j].symbole == '1') //
                {
                    printf(" |  ");
                }
                else
                {
                    COULEUR(tab2[i][j].couleur,15);
                    printf(" | %c", tab2[i][j].symbole);
                    COULEUR(0,15);
                }
            }

            printf(" |   %d",i+1 );
        }
        else
        {
            printf(" | ");
            COULEUR(0,15);

            for (j=0; j<TAILLE_C; j=j+2)
            {
                if (tab2[i][j].symbole == '1') // si il y une boule �xplos�e
                {
                    printf("  | ");
                }
                else
                {
                    COULEUR(tab2[i][j].couleur,15);

                    printf("%c | ", tab2[i][j].symbole);
                    COULEUR(0,15);
                }
            }
            printf("%d",i+1 );
        }
    }
}


//-----------------       FONCTION COMPARAISON        --------------------------------------------
//
// La grille est "en quinconce" : une case (i, j) contient une boule seulement
// si i + j est impair. Les autres cases sont des barres (symbole == 0).
//
//   - voisin horizontal  : (i, j+2)    -> direction "-"
//   - voisin en haut a droite : (i-1, j+1) -> direction "/"
//   - voisin en bas a droite  : (i+1, j+1) -> direction "\"
//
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

                //Faire tomber la boule � droite
                lignetombe = i;
                colonnetombe = j;
                while (lignetombe != 0 && colonnetombe != TAILLE_C-1) //tant que la case qui est au dessus est vide chercher la case encore auddessus, se placer sur la case encore au dessus sauf qi on a atteint la fin du tableau
                {
                    tab2[lignetombe][colonnetombe] = tab2[lignetombe-1][colonnetombe+1]; // la boule qui �tait au dessus a droite du vide descend
                    tab2[lignetombe-1][colonnetombe+1].symbole = '1' ; //Le vide monte en haut a droite
                    lignetombe -- ; //On change les indices tant qu'on est pas arriv� sur bord haut ou bord droit du tableau
                    colonnetombe ++ ;

                    //Animation des boules qui tombent
                    Sleep(150);
                    system("cls"); //Efface TABLEAU

                    AFF_TABLEAU(tab2);
                }
                //QUAND ON EST ARRIVE A UN BORD DU TABLEAU (EN HAUT ou A DROITE), ON FAIT APPARAITRE UNE NOUVELLE BOULE A LA PLACE DU VIDE
                tab2[lignetombe][colonnetombe] = tab1 [rand () %8][rand() %19]; //On tire une boule al�atoirement dans le tab1

            }

        }


    }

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


void PERMUTATION (struct boule tab2[8][19], int *w, int *v, int *x, int *y,char *action)    //ICI ON UTILISE DES POINTEURS CAR ON A BESOIN DE RETOURNER PLUSIEURS VALEURS
{
    int ligneboule1 = 0;
    int colonneboule1 = 0;
    int colonneboule2 = 0;
    int ligneboule2 = 0;
    int valide = 0;

    // VOULEZ VOUS CONTINUER DE JOUER ? C = continuer, Q = QUITTER
    *action = lire_choix("\n\n Que voulez vous faire ?\n C: CONTINUER\n Q: QUITTER\n", "CQ");
    if(*action=='Q')
    {
        SAUVEGARDE(tab2);
        return; // aucune boule choisie : on ne touche pas aux coordonnees (*v, *w, *x, *y)
    }

    printf("\n\n Quelles boules souhaitez vous permuter? \n ");

    // Premiere boule : lire_entier garantit des bornes correctes AVANT de lire tab2
    do
    {
        colonneboule1 = lire_entier("\n la premiere boule :  \n colonne : \n ", 1, TAILLE_C);
        ligneboule1 = lire_entier("\n la premiere boule :  \n ligne : \n ", 1, TAILLE_L);

        valide = tab2[ligneboule1-1][colonneboule1-1].symbole != 0;
        if (!valide)
        {
            printf("\n Cette case est une barre, choisissez une boule.\n");
        }
    }
    while (!valide);

    // Deuxieme boule : une boule voisine de la premiere, differente de la premiere
    do
    {
        colonneboule2 = lire_entier("\n la deuxieme boule :  \n colonne :  \n ", 1, TAILLE_C);
        ligneboule2 = lire_entier("\n la deuxieme boule :  \n ligne :  \n ", 1, TAILLE_L);

        valide = tab2[ligneboule2-1][colonneboule2-1].symbole != 0
                 && abs(colonneboule2 - colonneboule1) <= 2
                 && abs(ligneboule2 - ligneboule1) <= 1
                 && !(colonneboule2 == colonneboule1 && ligneboule2 == ligneboule1);
        if (!valide)
        {
            printf("\n Choisissez une boule voisine de la premiere (et pas la meme).\n");
        }
    }
    while (!valide);

    colonneboule1 = colonneboule1-1;
    ligneboule1 = ligneboule1-1;
    colonneboule2 = colonneboule2-1;
    ligneboule2 = ligneboule2-1;

    struct boule tampon;

    tampon= tab2[ligneboule1][colonneboule1];
    tab2[ligneboule1][colonneboule1] =  tab2[ligneboule2][colonneboule2];
    tab2[ligneboule2][colonneboule2] = tampon;

    *v = colonneboule1; //cooordonnees des boules qu'on doit permuter v : colonne de la premiere boule w : ligne premier boule etc
    *w = ligneboule1;
    *y = colonneboule2;
    *x = ligneboule2;
}
