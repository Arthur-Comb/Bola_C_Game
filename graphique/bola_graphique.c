/*
 * BOLA - version graphique (fenetre, souris, animations) ecrite en C avec raylib.
 *
 * Meme jeu que Bola.c : une grille en quinconce de 8 lignes (9 ou 10 boules par ligne),
 * on echange deux boules voisines pour aligner au moins 3 boules de la meme couleur,
 * horizontalement ou en diagonale. Les boules alignees explosent, celles du dessus
 * glissent vers le bas et de nouvelles boules tombent depuis le haut.
 *
 * Compilation : voir le README (raylib 5.5 est la seule dependance).
 *   Windows (MinGW-w64) : gcc graphique/bola_graphique.c -o BolaGraphique.exe -O2 -Iraylib/include
 *                         -Lraylib/lib -lraylib -lopengl32 -lgdi32 -lwinmm -mwindows
 *   Linux               : make graphique
 */

#include "raylib.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "police_fredoka.h"

/* ------------------------------------------------------------------ */
/*  Reglages                                                          */
/* ------------------------------------------------------------------ */

#define LARGEUR_FENETRE 960
#define HAUTEUR_FENETRE 720

#define LIGNES 8
#define COLONNES 19
#define NB_COULEURS 7
#define VIDE (-1)
#define ALIGNEMENT_MIN 3

#define NB_NIVEAUX 3
#ifndef DUREE_NIVEAU            /* modifiable a la compilation : -DDUREE_NIVEAU=30 */
#define DUREE_NIVEAU 120        /* secondes par niveau */
#endif
static const int OBJECTIFS[NB_NIVEAUX] = { 20, 40, 80 };

/* geometrie de la grille en quinconce : deux boules voisines se touchent */
#define DIAMETRE 64.0f
#define RAYON (DIAMETRE / 2.0f)
#define PAS_X (DIAMETRE / 2.0f)             /* une colonne = une demi-boule */
#define PAS_Y (DIAMETRE * 0.8660254f)       /* hauteur d'un triangle equilateral */
#define PLATEAU_L (10.0f * DIAMETRE)
#define PLATEAU_H (7.0f * PAS_Y + DIAMETRE)
#define PLATEAU_X ((LARGEUR_FENETRE - PLATEAU_L) / 2.0f)
#define PLATEAU_Y 168.0f
#define MARGE_PLATEAU 16.0f

/* durees des animations (secondes) et physique de la chute */
#define DUREE_ECHANGE 0.20f
#define DUREE_ECHEC 0.42f
#define DUREE_EXPLOSION 0.40f
#define MOMENT_ECLAT 0.35f      /* part de l'explosion ou la boule "eclate" */
#define GRAVITE 2600.0f         /* pixels / s^2 */
#define DELAI_INDICE 7.0f       /* secondes d'inactivite avant de montrer un coup */

#define MAX_PARTICULES 1200
#define MAX_ONDES 128
#define MAX_TEXTES 24

/* ------------------------------------------------------------------ */
/*  Types                                                             */
/* ------------------------------------------------------------------ */

typedef struct
{
    int couleur;        /* 0 .. NB_COULEURS-1, ou VIDE */
    float y;            /* ordonnee affichee (differente de la case pendant la chute) */
    float vitesse;      /* vitesse verticale pendant la chute */
    int a_rebondi;
} Case;

typedef enum { ECRAN_MENU, ECRAN_REGLES, ECRAN_JEU } Ecran;
typedef enum { ANIM_AUCUNE, ANIM_ECHANGE, ANIM_ECHEC, ANIM_EXPLOSION, ANIM_CHUTE } Animation;
typedef enum { FIN_AUCUNE, FIN_GAGNEE, FIN_PERDUE } Fin;

typedef struct
{
    Vector2 pos, vitesse;
    float vie, vie_max, taille, delai;
    Color couleur;
    int etincelle;      /* 1 = petite lumiere blanche, 0 = eclat de boule */
} Particule;

typedef struct
{
    Vector2 pos;
    float t, delai;
    Color couleur;
} Onde;

typedef struct
{
    Vector2 pos;
    float t, duree, taille;
    Color couleur;
    char texte[48];
} TexteFlottant;

typedef struct
{
    Ecran ecran;
    int niveau;             /* 1 .. NB_NIVEAUX */
    int objectif;
    int score;
    float score_affiche;    /* compteur qui rattrape le score en douceur */
    float temps_restant;
    Fin fin;
    int en_pause;

    Animation anim;
    float t_anim;
    int l1, c1, l2, c2;     /* les deux boules echangees */
    int marque[LIGNES][COLONNES];
    int nb_marquees;
    int combo;

    int sel_l, sel_c;       /* boule selectionnee (-1 = aucune) */
    int appui_l, appui_c;   /* boule sous la souris au moment du clic */
    Vector2 appui_pos;
    int deselection;        /* recliquer la boule selectionnee la deselectionne */

    float inactivite;
    int indice;             /* 1 = on montre un coup possible */
    int il1, ic1, il2, ic2;

    char message[96];
    float t_message;
    float secousse;         /* tremblement de la boule refusee */
} Jeu;

/* ------------------------------------------------------------------ */
/*  Etat global                                                       */
/* ------------------------------------------------------------------ */

static Case grille[LIGNES][COLONNES];
static Jeu jeu;

static Particule particules[MAX_PARTICULES];
static Onde ondes[MAX_ONDES];
static TexteFlottant textes[MAX_TEXTES];

static Texture2D tex_boule[NB_COULEURS];
static Texture2D tex_ombre;
static Texture2D tex_lueur;
static Font police_petite, police_grande;
static int quitter = 0;

static const Color COULEURS[NB_COULEURS] = {
    { 232,  52,  64, 255 },   /* rouge  */
    { 255, 146,  28, 255 },   /* orange */
    { 250, 214,  40, 255 },   /* jaune  */
    {  56, 196,  88, 255 },   /* vert   */
    {  36, 150, 250, 255 },   /* bleu   */
    { 150,  84, 232, 255 },   /* violet */
    { 246, 104, 186, 255 },   /* rose   */
};

static const Color FOND_HAUT = {  28,  30,  72, 255 };
static const Color FOND_BAS  = {  70,  32,  96, 255 };
static const Color TEXTE_CLAIR = { 245, 244, 255, 255 };
static const Color TEXTE_DOUX  = { 190, 186, 230, 255 };
static const Color ACCENT      = { 255, 196,  60, 255 };

/* les 6 voisines d'une boule dans la quinconce */
static const int VOISINS[6][2] = { {0, 2}, {0, -2}, {1, 1}, {1, -1}, {-1, 1}, {-1, -1} };

/* ------------------------------------------------------------------ */
/*  Petits outils                                                     */
/* ------------------------------------------------------------------ */

static float aleatoire(float min, float max)
{
    return min + (max - min) * (float) rand() / (float) RAND_MAX;
}

static float limiter(float x, float min, float max)
{
    return x < min ? min : (x > max ? max : x);
}

/* debut rapide, arrivee douce */
static float adoucir(float t)
{
    t = limiter(t, 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

static Color assombrir(Color c, float k)
{
    Color r = { (unsigned char) (c.r * k), (unsigned char) (c.g * k), (unsigned char) (c.b * k), c.a };
    return r;
}

static Color transparence(Color c, float alpha)
{
    c.a = (unsigned char) (255.0f * limiter(alpha, 0.0f, 1.0f));
    return c;
}

static void message(const char *texte)
{
    snprintf(jeu.message, sizeof jeu.message, "%s", texte);
    jeu.t_message = 2.6f;
}

/* ------------------------------------------------------------------ */
/*  Grille : geometrie et detection des alignements                   */
/* ------------------------------------------------------------------ */

/* 1 si (i, j) est une case de la quinconce (et pas une "barre") */
static int est_case(int i, int j)
{
    return i >= 0 && i < LIGNES && j >= 0 && j < COLONNES && (i + j) % 2 == 1;
}

static Vector2 position_case(int i, int j)
{
    Vector2 p = { PLATEAU_X + j * PAS_X + RAYON, PLATEAU_Y + i * PAS_Y + RAYON };
    return p;
}

static int sont_voisines(int l1, int c1, int l2, int c2)
{
    int dl = abs(l2 - l1), dc = abs(c2 - c1);
    return (dl == 0 && dc == 2) || (dl == 1 && dc == 1);
}

static int meme_couleur(int i, int j, int couleur)
{
    return est_case(i, j) && grille[i][j].couleur != VIDE && grille[i][j].couleur == couleur;
}

/* Marque dans marque[][] les series de 3 boules ou plus dans la direction (di, dj).
   Meme principe que COMPARAISON_SCORE dans Bola.c : on ne demarre une serie que sur
   sa premiere boule, et toutes les lectures passent par est_case(). */
static void parcourir_direction(int marque[LIGNES][COLONNES], int di, int dj)
{
    int i, j, n, longueur, couleur;

    for (i = 0; i < LIGNES; i++)
    {
        for (j = 0; j < COLONNES; j++)
        {
            if (!est_case(i, j) || grille[i][j].couleur == VIDE)
                continue;
            couleur = grille[i][j].couleur;
            if (meme_couleur(i - di, j - dj, couleur))
                continue;                       /* serie deja comptee */

            longueur = 1;
            while (meme_couleur(i + longueur * di, j + longueur * dj, couleur))
                longueur++;

            if (longueur >= ALIGNEMENT_MIN)
                for (n = 0; n < longueur; n++)
                    marque[i + n * di][j + n * dj] = 1;
        }
    }
}

/* Remplit marque[][] et renvoie le nombre de boules alignees (chacune comptee une fois). */
static int chercher_alignements(int marque[LIGNES][COLONNES])
{
    int i, j, total = 0;

    memset(marque, 0, sizeof(int) * LIGNES * COLONNES);
    parcourir_direction(marque, 0, 2);      /* -  */
    parcourir_direction(marque, -1, 1);     /* /  */
    parcourir_direction(marque, 1, 1);      /* \  */

    for (i = 0; i < LIGNES; i++)
        for (j = 0; j < COLONNES; j++)
            total += marque[i][j];
    return total;
}

static void echanger_couleurs(int l1, int c1, int l2, int c2)
{
    int tmp = grille[l1][c1].couleur;
    grille[l1][c1].couleur = grille[l2][c2].couleur;
    grille[l2][c2].couleur = tmp;
}

/* 1 si echanger les deux boules cree un alignement (la grille n'est pas modifiee). */
static int echange_valide(int l1, int c1, int l2, int c2)
{
    int marque[LIGNES][COLONNES];
    int n;

    echanger_couleurs(l1, c1, l2, c2);
    n = chercher_alignements(marque);
    echanger_couleurs(l1, c1, l2, c2);
    return n > 0;
}

/* Cherche un coup qui marche. Renvoie 1 et ses coordonnees s'il en existe un. */
static int trouver_coup(int *l1, int *c1, int *l2, int *c2)
{
    /* on ne teste que 3 voisines (droite, bas-droite, bas-gauche) : les autres
       echanges sont les memes vus depuis l'autre boule */
    static const int DIRS[3][2] = { {0, 2}, {1, 1}, {1, -1} };
    int i, j, d;

    for (i = 0; i < LIGNES; i++)
        for (j = 0; j < COLONNES; j++)
            for (d = 0; d < 3; d++)
            {
                int i2 = i + DIRS[d][0], j2 = j + DIRS[d][1];
                if (est_case(i, j) && est_case(i2, j2) && echange_valide(i, j, i2, j2))
                {
                    *l1 = i; *c1 = j; *l2 = i2; *c2 = j2;
                    return 1;
                }
            }
    return 0;
}

/* Nouvelle grille sans alignement de depart et avec au moins un coup possible.
   Les boules partent d'au-dessus du plateau : elles tombent a l'ouverture du niveau. */
static void nouvelle_grille(void)
{
    int i, j, essais, c, a, b, d;

    do
    {
        for (i = 0; i < LIGNES; i++)
        {
            for (j = 0; j < COLONNES; j++)
            {
                grille[i][j].couleur = VIDE;
                if (!est_case(i, j))
                    continue;

                /* on remplit ligne par ligne : une couleur qui finirait une serie de 3
                   avec les deux boules deja posees (a gauche ou au-dessus) est refusee */
                for (essais = 0; essais < 50; essais++)
                {
                    c = rand() % NB_COULEURS;
                    a = meme_couleur(i, j - 2, c) && meme_couleur(i, j - 4, c);
                    b = meme_couleur(i - 1, j - 1, c) && meme_couleur(i - 2, j - 2, c);
                    d = meme_couleur(i - 1, j + 1, c) && meme_couleur(i - 2, j + 2, c);
                    if (!a && !b && !d)
                        break;
                }
                grille[i][j].couleur = c;
            }
        }
    }
    while (!trouver_coup(&a, &b, &c, &d));

    /* depart de la chute : chaque colonne tombe un peu apres sa voisine de gauche */
    for (i = 0; i < LIGNES; i++)
        for (j = 0; j < COLONNES; j++)
        {
            grille[i][j].y = position_case(i, j).y - PLATEAU_H - 40.0f - j * 14.0f - (LIGNES - i) * 10.0f;
            grille[i][j].vitesse = 0.0f;
            grille[i][j].a_rebondi = 0;
        }
}

/* ------------------------------------------------------------------ */
/*  Effets : particules, ondes de choc, textes                        */
/* ------------------------------------------------------------------ */

static void ajouter_particule(Vector2 pos, Vector2 vitesse, float vie, float taille,
                              Color couleur, float delai, int etincelle)
{
    int k;
    for (k = 0; k < MAX_PARTICULES; k++)
    {
        if (particules[k].vie <= 0.0f)
        {
            Particule p = { pos, vitesse, vie, vie, taille, delai, couleur, etincelle };
            particules[k] = p;
            return;
        }
    }
}

static void ajouter_onde(Vector2 pos, Color couleur, float delai)
{
    int k;
    for (k = 0; k < MAX_ONDES; k++)
    {
        if (ondes[k].t <= 0.0f && ondes[k].delai <= 0.0f)
        {
            Onde o = { pos, 0.0001f, delai, couleur };
            ondes[k] = o;
            return;
        }
    }
}

static void ajouter_texte(Vector2 pos, const char *texte, float taille, Color couleur)
{
    int k;
    for (k = 0; k < MAX_TEXTES; k++)
    {
        if (textes[k].t >= textes[k].duree)
        {
            textes[k].pos = pos;
            textes[k].t = 0.0f;
            textes[k].duree = 1.2f;
            textes[k].taille = taille;
            textes[k].couleur = couleur;
            snprintf(textes[k].texte, sizeof textes[k].texte, "%s", texte);
            return;
        }
    }
}

/* Une boule qui eclate : des eclats de sa couleur, des etincelles et une onde. */
static void eclater_boule(Vector2 c, int couleur)
{
    float delai = DUREE_EXPLOSION * MOMENT_ECLAT;
    int k;

    for (k = 0; k < 14; k++)
    {
        float angle = aleatoire(0.0f, 2.0f * PI);
        float v = aleatoire(140.0f, 420.0f);
        Vector2 pos = { c.x + cosf(angle) * RAYON * 0.4f, c.y + sinf(angle) * RAYON * 0.4f };
        Vector2 vit = { cosf(angle) * v, sinf(angle) * v - 120.0f };
        ajouter_particule(pos, vit, aleatoire(0.45f, 0.8f), aleatoire(7.0f, 14.0f),
                          COULEURS[couleur], delai, 0);
    }
    for (k = 0; k < 6; k++)
    {
        float angle = aleatoire(0.0f, 2.0f * PI);
        float v = aleatoire(60.0f, 220.0f);
        Vector2 vit = { cosf(angle) * v, sinf(angle) * v };
        ajouter_particule(c, vit, aleatoire(0.3f, 0.55f), aleatoire(8.0f, 16.0f), WHITE, delai, 1);
    }
    ajouter_onde(c, COULEURS[couleur], delai);
}

/* Confettis de victoire */
static void feu_d_artifice(void)
{
    int k;
    for (k = 0; k < 160; k++)
    {
        Vector2 pos = { aleatoire(0.0f, LARGEUR_FENETRE), aleatoire(-60.0f, -10.0f) };
        Vector2 vit = { aleatoire(-60.0f, 60.0f), aleatoire(0.0f, 200.0f) };
        ajouter_particule(pos, vit, aleatoire(1.8f, 3.2f), aleatoire(8.0f, 14.0f),
                          COULEURS[rand() % NB_COULEURS], aleatoire(0.0f, 1.2f), 0);
    }
}

static void mettre_a_jour_effets(float dt)
{
    int k;

    for (k = 0; k < MAX_PARTICULES; k++)
    {
        Particule *p = &particules[k];
        if (p->vie <= 0.0f)
            continue;
        if (p->delai > 0.0f)
        {
            p->delai -= dt;
            continue;
        }
        p->vie -= dt;
        p->vitesse.y += (p->etincelle ? 200.0f : 900.0f) * dt;
        p->vitesse.x *= 1.0f - 1.5f * dt;
        p->pos.x += p->vitesse.x * dt;
        p->pos.y += p->vitesse.y * dt;
    }
    for (k = 0; k < MAX_ONDES; k++)
    {
        if (ondes[k].delai > 0.0f)
            ondes[k].delai -= dt;
        else if (ondes[k].t > 0.0f)
        {
            ondes[k].t += dt;
            if (ondes[k].t > 0.45f)
                ondes[k].t = 0.0f;
        }
    }
    for (k = 0; k < MAX_TEXTES; k++)
        if (textes[k].t < textes[k].duree)
            textes[k].t += dt;
}

static void vider_effets(void)
{
    memset(particules, 0, sizeof particules);
    memset(ondes, 0, sizeof ondes);
    memset(textes, 0, sizeof textes);
}

/* ------------------------------------------------------------------ */
/*  Textures des boules (calculees pixel par pixel au demarrage)      */
/* ------------------------------------------------------------------ */

#define TAILLE_TEXTURE 128

static Texture2D texture_depuis_pixels(Color *pixels)
{
    Image image = { pixels, TAILLE_TEXTURE, TAILLE_TEXTURE, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8 };
    Texture2D t = LoadTextureFromImage(image);     /* copie les pixels dans la carte graphique */
    MemFree(pixels);
    GenTextureMipmaps(&t);                          /* reste net une fois reduite */
    SetTextureFilter(t, TEXTURE_FILTER_TRILINEAR);
    return t;
}

/* Une sphere eclairee en haut a gauche : lumiere diffuse + reflet speculaire
   + un peu de lumiere renvoyee par le bas, pour un vrai effet de bille. */
static Texture2D creer_texture_boule(Color base)
{
    Color *pixels = (Color *) MemAlloc(TAILLE_TEXTURE * TAILLE_TEXTURE * sizeof(Color));
    const float centre = TAILLE_TEXTURE / 2.0f;
    const float r = TAILLE_TEXTURE / 2.0f - 1.5f;
    /* direction de la lumiere (normalisee) et vecteur "a mi-chemin" pour le reflet */
    const float lx = -0.48f, ly = -0.62f, lz = 0.62f;
    float hx = lx, hy = ly, hz = lz + 1.0f, hn;
    int x, y;

    hn = sqrtf(hx * hx + hy * hy + hz * hz);
    hx /= hn; hy /= hn; hz /= hn;

    for (y = 0; y < TAILLE_TEXTURE; y++)
    {
        for (x = 0; x < TAILLE_TEXTURE; x++)
        {
            float nx = (x + 0.5f - centre) / r;
            float ny = (y + 0.5f - centre) / r;
            float d = sqrtf(nx * nx + ny * ny);
            float couverture = limiter((1.0f - d) * r + 0.5f, 0.0f, 1.0f);   /* bord anti-crenelage */
            float nz, diffus, reflet, rebond, k, cr, cg, cb;
            Color *p = &pixels[y * TAILLE_TEXTURE + x];

            if (d > 1.0f)
            {
                nx /= d; ny /= d;
            }
            nz = sqrtf(limiter(1.0f - nx * nx - ny * ny, 0.0f, 1.0f));

            diffus = limiter(nx * lx + ny * ly + nz * lz, 0.0f, 1.0f);
            reflet = powf(limiter(nx * hx + ny * hy + nz * hz, 0.0f, 1.0f), 70.0f);
            rebond = limiter(ny, 0.0f, 1.0f) * powf(1.0f - nz, 2.0f) * 0.45f;

            k = 0.30f + 0.85f * diffus + rebond;
            cr = base.r * k + 255.0f * (reflet * 0.95f);
            cg = base.g * k + 255.0f * (reflet * 0.95f);
            cb = base.b * k + 255.0f * (reflet * 0.95f);
            /* un second reflet large et doux, comme sur du verre */
            if (ny < -0.1f)
            {
                float voile = limiter(1.0f - powf((nx + 0.25f) * 1.6f, 2.0f) - powf((ny + 0.55f) * 2.6f, 2.0f),
                                      0.0f, 1.0f) * 0.28f;
                cr += (255.0f - cr) * voile;
                cg += (255.0f - cg) * voile;
                cb += (255.0f - cb) * voile;
            }

            p->r = (unsigned char) limiter(cr, 0.0f, 255.0f);
            p->g = (unsigned char) limiter(cg, 0.0f, 255.0f);
            p->b = (unsigned char) limiter(cb, 0.0f, 255.0f);
            p->a = (unsigned char) (255.0f * couverture);
        }
    }
    return texture_depuis_pixels(pixels);
}

/* forme: 0 = ombre douce noire, 1 = halo lumineux blanc */
static Texture2D creer_texture_douce(int forme)
{
    Color *pixels = (Color *) MemAlloc(TAILLE_TEXTURE * TAILLE_TEXTURE * sizeof(Color));
    const float centre = TAILLE_TEXTURE / 2.0f;
    int x, y;

    for (y = 0; y < TAILLE_TEXTURE; y++)
    {
        for (x = 0; x < TAILLE_TEXTURE; x++)
        {
            float dx = (x + 0.5f - centre) / centre, dy = (y + 0.5f - centre) / centre;
            float d = sqrtf(dx * dx + dy * dy);
            float a = forme == 0 ? (1.0f - adoucir((d - 0.55f) / 0.45f)) * 0.55f
                                 : powf(limiter(1.0f - d, 0.0f, 1.0f), 1.6f);
            Color c = forme == 0 ? BLACK : WHITE;
            c.a = (unsigned char) (255.0f * limiter(a, 0.0f, 1.0f));
            pixels[y * TAILLE_TEXTURE + x] = c;
        }
    }
    return texture_depuis_pixels(pixels);
}

static void dessiner_texture(Texture2D t, Vector2 centre, float rayon, Color teinte)
{
    Rectangle source = { 0, 0, (float) t.width, (float) t.height };
    Rectangle dest = { centre.x, centre.y, rayon * 2.0f, rayon * 2.0f };
    Vector2 origine = { rayon, rayon };
    DrawTexturePro(t, source, dest, origine, 0.0f, teinte);
}

static void dessiner_boule(int couleur, Vector2 c, float echelle, float alpha)
{
    dessiner_texture(tex_boule[couleur], c, RAYON * 0.96f * echelle, transparence(WHITE, alpha));
}

static void dessiner_ombre(Vector2 c, float echelle, float alpha)
{
    Vector2 o = { c.x + 3.0f, c.y + 6.0f };
    dessiner_texture(tex_ombre, o, RAYON * 1.12f * echelle, transparence(WHITE, alpha));
}

static void dessiner_lueur(Vector2 c, float rayon, Color couleur, float alpha)
{
    BeginBlendMode(BLEND_ADDITIVE);
    dessiner_texture(tex_lueur, c, rayon, transparence(couleur, alpha));
    EndBlendMode();
}

/* ------------------------------------------------------------------ */
/*  Texte et boutons                                                  */
/* ------------------------------------------------------------------ */

static Font police_pour(float taille)
{
    return taille <= 34.0f ? police_petite : police_grande;
}

static Vector2 mesurer(const char *texte, float taille)
{
    return MeasureTextEx(police_pour(taille), texte, taille, 0.0f);
}

static void texte(const char *t, float x, float y, float taille, Color couleur)
{
    Vector2 p = { x, y };
    DrawTextEx(police_pour(taille), t, p, taille, 0.0f, couleur);
}

static void texte_centre(const char *t, float cx, float y, float taille, Color couleur)
{
    texte(t, cx - mesurer(t, taille).x / 2.0f, y, taille, couleur);
}

static void texte_ombre_centre(const char *t, float cx, float y, float taille, Color couleur)
{
    texte_centre(t, cx + 2.0f, y + 3.0f, taille, transparence(BLACK, 0.35f * couleur.a / 255.0f));
    texte_centre(t, cx, y, taille, couleur);
}

static int souris_dans(Rectangle r)
{
    return CheckCollisionPointRec(GetMousePosition(), r);
}

/* Bouton : dessine et renvoie 1 quand on clique dessus. */
static int bouton(Rectangle r, const char *libelle, Color couleur)
{
    int survol = souris_dans(r);
    Rectangle ombre = { r.x, r.y + 5.0f, r.width, r.height };
    Rectangle haut = { r.x + 6.0f, r.y + 4.0f, r.width - 12.0f, r.height * 0.42f };
    Color fond = survol ? couleur : assombrir(couleur, 0.85f);
    float decalage = survol && IsMouseButtonDown(MOUSE_BUTTON_LEFT) ? 3.0f : 0.0f;

    r.y += decalage;
    haut.y += decalage;
    DrawRectangleRounded(ombre, 0.45f, 12, assombrir(couleur, 0.45f));
    DrawRectangleRounded(r, 0.45f, 12, fond);
    DrawRectangleRounded(haut, 0.5f, 12, transparence(WHITE, survol ? 0.22f : 0.14f));
    texte_centre(libelle, r.x + r.width / 2.0f, r.y + (r.height - 28.0f) / 2.0f, 28.0f, WHITE);

    if (survol)
        SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
    return survol && IsMouseButtonReleased(MOUSE_BUTTON_LEFT);
}

static void dessiner_fond(void)
{
    DrawRectangleGradientV(0, 0, LARGEUR_FENETRE, HAUTEUR_FENETRE, FOND_HAUT, FOND_BAS);
}

/* ------------------------------------------------------------------ */
/*  Deroulement d'une partie                                          */
/* ------------------------------------------------------------------ */

static void demarrer_niveau(int niveau)
{
    jeu.ecran = ECRAN_JEU;
    jeu.niveau = niveau;
    jeu.objectif = OBJECTIFS[niveau - 1];
    jeu.score = 0;
    jeu.score_affiche = 0.0f;
    jeu.temps_restant = (float) DUREE_NIVEAU;
    jeu.fin = FIN_AUCUNE;
    jeu.en_pause = 0;
    jeu.combo = 0;
    jeu.sel_l = jeu.appui_l = -1;
    jeu.inactivite = 0.0f;
    jeu.indice = 0;
    jeu.message[0] = '\0';
    jeu.t_message = 0.0f;
    vider_effets();

    nouvelle_grille();
    jeu.anim = ANIM_CHUTE;      /* les boules tombent dans le plateau */
}

static void lancer_explosion(void)
{
    int i, j;
    float sx = 0.0f, sy = 0.0f;
    char t[48];

    jeu.combo++;
    jeu.score += jeu.nb_marquees;   /* 1 point par boule, comme dans Bola.c */

    for (i = 0; i < LIGNES; i++)
        for (j = 0; j < COLONNES; j++)
            if (jeu.marque[i][j])
            {
                Vector2 c = position_case(i, j);
                eclater_boule(c, grille[i][j].couleur);
                sx += c.x;
                sy += c.y;
            }

    {
        Vector2 centre = { sx / jeu.nb_marquees, sy / jeu.nb_marquees - 10.0f };
        snprintf(t, sizeof t, "+%d", jeu.nb_marquees);
        ajouter_texte(centre, t, 44.0f, WHITE);
        if (jeu.combo >= 2)
        {
            Vector2 c2 = { centre.x, centre.y - 46.0f };
            snprintf(t, sizeof t, "Combo x%d !", jeu.combo);
            ajouter_texte(c2, t, 34.0f, ACCENT);
        }
    }

    jeu.anim = ANIM_EXPLOSION;
    jeu.t_anim = 0.0f;
}

/* Les boules glissent vers le bas dans leur colonne, les nouvelles arrivent par le haut. */
static void lancer_chute(void)
{
    int j, k, n, ecrit, i;
    int lignes[LIGNES];

    for (j = 0; j < COLONNES; j++)
    {
        n = 0;
        for (i = (j + 1) % 2; i < LIGNES; i += 2)   /* cases de la colonne, de haut en bas */
            lignes[n++] = i;

        /* on tasse les boules restantes vers le bas ; chacune garde son ordonnee
           affichee actuelle, elle part donc de sa place et tombe jusqu'a la nouvelle */
        ecrit = n - 1;
        for (k = n - 1; k >= 0; k--)
        {
            Case *c = &grille[lignes[k]][j];
            if (c->couleur == VIDE)
                continue;
            if (ecrit != k)
            {
                grille[lignes[ecrit]][j] = *c;
                c->couleur = VIDE;
            }
            ecrit--;
        }

        /* nouvelles boules, empilees au-dessus du plateau */
        for (k = ecrit; k >= 0; k--)
        {
            Case *c = &grille[lignes[k]][j];
            c->couleur = rand() % NB_COULEURS;
            c->y = position_case(lignes[0], j).y - (ecrit - k + 1) * 2.0f * PAS_Y - 30.0f;
        }

        for (k = 0; k < n; k++)
        {
            grille[lignes[k]][j].vitesse = 0.0f;
            grille[lignes[k]][j].a_rebondi = 0;
        }
    }

    jeu.anim = ANIM_CHUTE;
    jeu.t_anim = 0.0f;
}

/* Fait avancer la chute. Renvoie 1 quand toutes les boules sont posees. */
static int avancer_chute(float dt)
{
    int i, j, posees = 1;

    for (i = 0; i < LIGNES; i++)
        for (j = 0; j < COLONNES; j++)
        {
            Case *c = &grille[i][j];
            float cible;
            if (!est_case(i, j) || c->couleur == VIDE)
                continue;
            cible = position_case(i, j).y;
            if (c->y >= cible && c->vitesse == 0.0f)
                continue;

            c->vitesse += GRAVITE * dt;
            c->y += c->vitesse * dt;
            if (c->y >= cible)
            {
                c->y = cible;
                if (!c->a_rebondi && c->vitesse > 350.0f)
                {
                    c->vitesse = -c->vitesse * 0.22f;   /* petit rebond a l'arrivee */
                    c->a_rebondi = 1;
                }
                else
                {
                    c->vitesse = 0.0f;
                }
            }
            if (c->y != cible || c->vitesse != 0.0f)
                posees = 0;
        }
    return posees;
}

static void tenter_echange(int l1, int c1, int l2, int c2)
{
    jeu.l1 = l1; jeu.c1 = c1; jeu.l2 = l2; jeu.c2 = c2;
    jeu.t_anim = 0.0f;
    jeu.sel_l = -1;
    jeu.appui_l = -1;
    jeu.indice = 0;
    jeu.inactivite = 0.0f;
    if (echange_valide(l1, c1, l2, c2))
    {
        jeu.anim = ANIM_ECHANGE;
    }
    else
    {
        jeu.anim = ANIM_ECHEC;
        message("Pas d'alignement de 3 avec cet échange.");
    }
}

/* Appele quand toutes les boules sont posees : cascade, fin de niveau ou coup suivant. */
static void apres_chute(void)
{
    int a, b, c, d;

    jeu.nb_marquees = chercher_alignements(jeu.marque);
    if (jeu.nb_marquees > 0)
    {
        lancer_explosion();     /* reaction en chaine */
        return;
    }

    jeu.anim = ANIM_AUCUNE;
    jeu.combo = 0;

    if (jeu.score >= jeu.objectif)
    {
        jeu.fin = FIN_GAGNEE;
        feu_d_artifice();
        return;
    }
    if (!trouver_coup(&a, &b, &c, &d))
    {
        message("Plus aucun coup possible : nouvelles boules !");
        nouvelle_grille();
        jeu.anim = ANIM_CHUTE;
    }
}

/* Case sous la souris (renvoie 0 si aucune boule n'est visee). */
static int case_sous_souris(int *l, int *c)
{
    Vector2 m = GetMousePosition();
    int i, j;

    for (i = 0; i < LIGNES; i++)
        for (j = 0; j < COLONNES; j++)
            if (est_case(i, j) && CheckCollisionPointCircle(m, position_case(i, j), RAYON))
            {
                *l = i;
                *c = j;
                return 1;
            }
    return 0;
}

/* Glisser une boule : on choisit la voisine dans la direction du geste. */
static int voisine_dans_direction(int l, int c, Vector2 geste, int *l2, int *c2)
{
    float meilleur = 0.5f, longueur = sqrtf(geste.x * geste.x + geste.y * geste.y);
    int k, trouve = 0;
    Vector2 p = position_case(l, c);

    if (longueur < 1.0f)
        return 0;
    for (k = 0; k < 6; k++)
    {
        int i = l + VOISINS[k][0], j = c + VOISINS[k][1];
        Vector2 q;
        float dx, dy, score;
        if (!est_case(i, j))
            continue;
        q = position_case(i, j);
        dx = q.x - p.x;
        dy = q.y - p.y;
        score = (dx * geste.x + dy * geste.y) / (sqrtf(dx * dx + dy * dy) * longueur);
        if (score > meilleur)
        {
            meilleur = score;
            *l2 = i;
            *c2 = j;
            trouve = 1;
        }
    }
    return trouve;
}

static void gerer_souris_plateau(void)
{
    int l, c, l2, c2;

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
    {
        jeu.inactivite = 0.0f;
        jeu.indice = 0;
        if (!case_sous_souris(&l, &c))
        {
            jeu.sel_l = -1;
            return;
        }
        if (jeu.sel_l >= 0 && sont_voisines(jeu.sel_l, jeu.sel_c, l, c))
        {
            tenter_echange(jeu.sel_l, jeu.sel_c, l, c);     /* clic, puis clic sur une voisine */
            return;
        }
        jeu.deselection = (jeu.sel_l == l && jeu.sel_c == c);
        jeu.sel_l = l;
        jeu.sel_c = c;
        jeu.appui_l = l;
        jeu.appui_c = c;
        jeu.appui_pos = GetMousePosition();
    }

    if (jeu.appui_l >= 0 && IsMouseButtonDown(MOUSE_BUTTON_LEFT))
    {
        Vector2 m = GetMousePosition();
        Vector2 geste = { m.x - jeu.appui_pos.x, m.y - jeu.appui_pos.y };
        if (geste.x * geste.x + geste.y * geste.y > (RAYON * 0.6f) * (RAYON * 0.6f)
            && voisine_dans_direction(jeu.appui_l, jeu.appui_c, geste, &l2, &c2))
        {
            tenter_echange(jeu.appui_l, jeu.appui_c, l2, c2);
            return;
        }
    }

    if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT))
    {
        if (jeu.appui_l >= 0 && jeu.deselection)
            jeu.sel_l = -1;
        jeu.appui_l = -1;
    }
}

static void mettre_a_jour_jeu(float dt)
{
    if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_P))
    {
        if (jeu.fin == FIN_AUCUNE)
            jeu.en_pause = !jeu.en_pause;
    }
    if (jeu.en_pause || jeu.fin != FIN_AUCUNE)
        return;

    jeu.score_affiche += (jeu.score - jeu.score_affiche) * limiter(10.0f * dt, 0.0f, 1.0f);
    if (jeu.t_message > 0.0f)
        jeu.t_message -= dt;
    if (jeu.secousse > 0.0f)
        jeu.secousse -= dt;

    switch (jeu.anim)
    {
    case ANIM_AUCUNE:
        /* le chronometre ne tourne que quand le joueur a la main */
        jeu.temps_restant -= dt;
        if (jeu.temps_restant <= 0.0f)
        {
            jeu.temps_restant = 0.0f;
            jeu.fin = FIN_PERDUE;
            return;
        }
        jeu.inactivite += dt;
        if (!jeu.indice && (jeu.inactivite > DELAI_INDICE || IsKeyPressed(KEY_H)))
            jeu.indice = trouver_coup(&jeu.il1, &jeu.ic1, &jeu.il2, &jeu.ic2);
        gerer_souris_plateau();
        break;

    case ANIM_ECHANGE:
        jeu.t_anim += dt;
        if (jeu.t_anim >= DUREE_ECHANGE)
        {
            echanger_couleurs(jeu.l1, jeu.c1, jeu.l2, jeu.c2);
            jeu.combo = 0;
            jeu.nb_marquees = chercher_alignements(jeu.marque);
            lancer_explosion();
        }
        break;

    case ANIM_ECHEC:
        jeu.t_anim += dt;
        if (jeu.t_anim >= DUREE_ECHEC)
        {
            jeu.anim = ANIM_AUCUNE;
            jeu.secousse = 0.25f;
        }
        break;

    case ANIM_EXPLOSION:
        jeu.t_anim += dt;
        if (jeu.t_anim >= DUREE_EXPLOSION)
        {
            int i, j;
            for (i = 0; i < LIGNES; i++)
                for (j = 0; j < COLONNES; j++)
                    if (jeu.marque[i][j])
                        grille[i][j].couleur = VIDE;
            lancer_chute();
        }
        break;

    case ANIM_CHUTE:
        if (avancer_chute(dt))
            apres_chute();
        break;
    }
}

/* ------------------------------------------------------------------ */
/*  Dessin de la partie                                               */
/* ------------------------------------------------------------------ */

static void carte(Rectangle r)
{
    DrawRectangleRounded(r, 0.25f, 10, (Color) { 14, 14, 40, 150 });
}

static void barre(Rectangle r, float part, Color couleur)
{
    Rectangle plein = r;
    DrawRectangleRounded(r, 1.0f, 10, (Color) { 255, 255, 255, 30 });
    plein.width = r.width * limiter(part, 0.0f, 1.0f);
    if (plein.width > r.height)
        DrawRectangleRounded(plein, 1.0f, 10, couleur);
}

static void dessiner_entete(void)
{
    char t[48];
    float largeur = (PLATEAU_L + 2 * MARGE_PLATEAU - 2 * 16.0f) / 3.0f;
    float x0 = PLATEAU_X - MARGE_PLATEAU, y0 = 26.0f, h = 104.0f;
    Rectangle r1 = { x0, y0, largeur, h };
    Rectangle r2 = { x0 + largeur + 16.0f, y0, largeur, h };
    Rectangle r3 = { x0 + 2 * (largeur + 16.0f), y0, largeur, h };
    int secondes = (int) ceilf(jeu.temps_restant);
    float urgence = jeu.temps_restant < 10.0f && jeu.fin == FIN_AUCUNE
                    ? 0.5f + 0.5f * sinf((float) GetTime() * 10.0f) : 0.0f;
    Color couleur_temps = urgence > 0.0f ? ColorLerp(TEXTE_CLAIR, (Color) { 255, 80, 90, 255 }, 0.6f + 0.4f * urgence)
                                         : TEXTE_CLAIR;

    carte(r1);
    texte_centre("NIVEAU", r1.x + largeur / 2, y0 + 14, 22, TEXTE_DOUX);
    snprintf(t, sizeof t, "%d", jeu.niveau);
    texte_centre(t, r1.x + largeur / 2, y0 + 38, 54, TEXTE_CLAIR);

    carte(r2);
    texte_centre("SCORE", r2.x + largeur / 2, y0 + 14, 22, TEXTE_DOUX);
    snprintf(t, sizeof t, "%d / %d", (int) (jeu.score_affiche + 0.5f), jeu.objectif);
    texte_centre(t, r2.x + largeur / 2, y0 + 38, 40, TEXTE_CLAIR);
    barre((Rectangle) { r2.x + 20, y0 + h - 22, largeur - 40, 10 }, jeu.score_affiche / jeu.objectif, ACCENT);

    carte(r3);
    texte_centre("TEMPS", r3.x + largeur / 2, y0 + 14, 22, TEXTE_DOUX);
    snprintf(t, sizeof t, "%d:%02d", secondes / 60, secondes % 60);
    texte_centre(t, r3.x + largeur / 2, y0 + 38, 40, couleur_temps);
    barre((Rectangle) { r3.x + 20, y0 + h - 22, largeur - 40, 10 }, jeu.temps_restant / DUREE_NIVEAU,
          jeu.temps_restant < 10.0f ? (Color) { 255, 80, 90, 255 } : (Color) { 80, 210, 255, 255 });
}

/* position affichee d'une boule (differente de sa case pendant les animations) */
static Vector2 position_affichee(int i, int j, float *echelle)
{
    Vector2 p = position_case(i, j);
    *echelle = 1.0f;
    p.y = grille[i][j].y;

    if (jeu.anim == ANIM_ECHANGE || jeu.anim == ANIM_ECHEC)
    {
        int est1 = (i == jeu.l1 && j == jeu.c1), est2 = (i == jeu.l2 && j == jeu.c2);
        if (est1 || est2)
        {
            Vector2 depart = position_case(i, j);
            Vector2 arrivee = est1 ? position_case(jeu.l2, jeu.c2) : position_case(jeu.l1, jeu.c1);
            float u;
            if (jeu.anim == ANIM_ECHANGE)
                u = adoucir(jeu.t_anim / DUREE_ECHANGE);
            else    /* aller jusqu'a mi-chemin puis retour : l'echange est refuse */
                u = 0.55f * sinf(PI * limiter(jeu.t_anim / DUREE_ECHEC, 0.0f, 1.0f));
            p.x = depart.x + (arrivee.x - depart.x) * u;
            p.y = depart.y + (arrivee.y - depart.y) * u;
            /* la boule qui passe devant grossit un peu, l'autre passe derriere */
            *echelle = 1.0f + (est1 ? 0.14f : -0.06f) * sinf(PI * (jeu.anim == ANIM_ECHANGE ? u : u / 0.55f));
        }
    }
    if (jeu.secousse > 0.0f && ((i == jeu.l1 && j == jeu.c1) || (i == jeu.l2 && j == jeu.c2)))
        p.x += sinf(jeu.secousse * 70.0f) * 4.0f * (jeu.secousse / 0.25f);
    return p;
}

static int est_indice(int i, int j)
{
    return jeu.indice && jeu.anim == ANIM_AUCUNE
           && ((i == jeu.il1 && j == jeu.ic1) || (i == jeu.il2 && j == jeu.ic2));
}

static void dessiner_plateau(void)
{
    Rectangle cadre = { PLATEAU_X - MARGE_PLATEAU, PLATEAU_Y - MARGE_PLATEAU,
                        PLATEAU_L + 2 * MARGE_PLATEAU, PLATEAU_H + 2 * MARGE_PLATEAU };
    float temps = (float) GetTime();
    int survol_l = -1, survol_c = -1;
    int i, j, passe;

    DrawRectangleRounded((Rectangle) { cadre.x, cadre.y + 8, cadre.width, cadre.height }, 0.08f, 12,
                         (Color) { 0, 0, 0, 70 });
    DrawRectangleRounded(cadre, 0.08f, 12, (Color) { 16, 16, 44, 210 });
    DrawRectangleRoundedLinesEx(cadre, 0.08f, 12, 2.0f, (Color) { 255, 255, 255, 28 });

    /* les alveoles vides */
    for (i = 0; i < LIGNES; i++)
        for (j = 0; j < COLONNES; j++)
            if (est_case(i, j))
                DrawCircleV(position_case(i, j), RAYON * 0.86f, (Color) { 0, 0, 0, 60 });

    if (jeu.anim == ANIM_AUCUNE && !jeu.en_pause && jeu.fin == FIN_AUCUNE
        && case_sous_souris(&survol_l, &survol_c))
        SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);

    /* les boules sont coupees au bord du plateau : les nouvelles "entrent" par le haut */
    BeginScissorMode((int) cadre.x, (int) cadre.y, (int) cadre.width, (int) cadre.height);

    /* passe 0 : ombres ; passe 1 : boules ; passe 2 : boules echangees (au premier plan) */
    for (passe = 0; passe < 3; passe++)
    {
        for (i = 0; i < LIGNES; i++)
        {
            for (j = 0; j < COLONNES; j++)
            {
                float echelle, alpha = 1.0f, eclat = 0.0f;
                int devant;
                Vector2 p;

                if (!est_case(i, j) || grille[i][j].couleur == VIDE)
                    continue;

                devant = (jeu.anim == ANIM_ECHANGE || jeu.anim == ANIM_ECHEC)
                         && ((i == jeu.l1 && j == jeu.c1) || (i == jeu.l2 && j == jeu.c2));
                if ((passe == 2) != devant && passe != 0)
                    continue;

                p = position_affichee(i, j, &echelle);

                /* explosion : la boule gonfle en s'illuminant, puis eclate et disparait */
                if (jeu.anim == ANIM_EXPLOSION && jeu.marque[i][j])
                {
                    float u = jeu.t_anim / DUREE_EXPLOSION;
                    if (u < MOMENT_ECLAT)
                    {
                        float v = u / MOMENT_ECLAT;
                        echelle = 1.0f + 0.22f * adoucir(v) + 0.03f * sinf(v * 40.0f);
                        eclat = v;
                    }
                    else
                    {
                        float v = (u - MOMENT_ECLAT) / (1.0f - MOMENT_ECLAT);
                        echelle = 1.22f * (1.0f - adoucir(v));
                        alpha = 1.0f - v;
                        eclat = 1.0f - v;
                    }
                }

                if (passe == 0)
                {
                    dessiner_ombre(p, echelle, alpha);
                    continue;
                }

                if (i == jeu.sel_l && j == jeu.sel_c && jeu.anim == ANIM_AUCUNE)
                {
                    echelle *= 1.08f + 0.04f * sinf(temps * 7.0f);
                    dessiner_lueur(p, RAYON * 1.9f, COULEURS[grille[i][j].couleur], 0.9f);
                }
                else if (i == survol_l && j == survol_c)
                {
                    echelle *= 1.05f;
                }
                /* indice : les deux boules a echanger sautillent */
                if (est_indice(i, j))
                    echelle *= 1.0f + 0.07f * fabsf(sinf(temps * 4.0f));

                dessiner_boule(grille[i][j].couleur, p, echelle, alpha);

                if (eclat > 0.0f)
                {
                    dessiner_lueur(p, RAYON * 1.4f * echelle, WHITE, 0.9f * eclat);
                    dessiner_lueur(p, RAYON * 2.2f * echelle, COULEURS[grille[i][j].couleur], 0.8f * eclat);
                }
                if (i == jeu.sel_l && j == jeu.sel_c && jeu.anim == ANIM_AUCUNE)
                    DrawRing(p, RAYON * echelle - 1.0f, RAYON * echelle + 2.5f, 0, 360, 48,
                             transparence(WHITE, 0.9f));
                else if (est_indice(i, j))
                    DrawRing(p, RAYON * echelle - 1.0f, RAYON * echelle + 2.0f, 0, 360, 48,
                             transparence(ACCENT, 0.55f + 0.35f * sinf(temps * 4.0f)));
            }
        }
    }
    EndScissorMode();
}

static void dessiner_effets(void)
{
    int k;

    for (k = 0; k < MAX_ONDES; k++)
    {
        if (ondes[k].delai <= 0.0f && ondes[k].t > 0.0f)
        {
            float u = ondes[k].t / 0.45f;
            float r = RAYON * (0.6f + 1.6f * adoucir(u));
            DrawRing(ondes[k].pos, r - 4.0f * (1.0f - u) - 1.0f, r, 0, 360, 48,
                     transparence(ColorLerp(ondes[k].couleur, WHITE, 0.4f), 0.8f * (1.0f - u)));
        }
    }

    for (k = 0; k < MAX_PARTICULES; k++)
    {
        Particule *p = &particules[k];
        float u;
        if (p->vie <= 0.0f || p->delai > 0.0f)
            continue;
        u = p->vie / p->vie_max;
        if (p->etincelle)
        {
            dessiner_lueur(p->pos, p->taille * (0.5f + u), WHITE, u);
        }
        else
        {
            /* un petit eclat de bille de la meme couleur */
            DrawCircleV(p->pos, p->taille * 0.5f * (0.4f + 0.6f * u), transparence(p->couleur, fminf(1.0f, u * 1.6f)));
            DrawCircleV((Vector2) { p->pos.x - p->taille * 0.12f, p->pos.y - p->taille * 0.12f },
                        p->taille * 0.16f * (0.4f + 0.6f * u), transparence(WHITE, 0.7f * u));
        }
    }

    for (k = 0; k < MAX_TEXTES; k++)
    {
        TexteFlottant *t = &textes[k];
        float u, taille, alpha;
        if (t->t >= t->duree)
            continue;
        u = t->t / t->duree;
        taille = t->taille * (u < 0.15f ? 0.6f + 0.4f * adoucir(u / 0.15f) * 1.1f : 1.0f);
        alpha = u > 0.7f ? 1.0f - (u - 0.7f) / 0.3f : 1.0f;
        texte_ombre_centre(t->texte, t->pos.x, t->pos.y - 60.0f * adoucir(u) - taille / 2.0f, taille,
                           transparence(t->couleur, alpha));
    }
}

static void dessiner_bas(void)
{
    float y = PLATEAU_Y + PLATEAU_H + MARGE_PLATEAU + 26.0f;

    if (jeu.t_message > 0.0f)
        texte_centre(jeu.message, LARGEUR_FENETRE / 2.0f, y, 26, transparence(ACCENT, jeu.t_message / 0.5f));
    else
        texte_centre("Clique deux boules voisines, ou fais glisser une boule.   H : indice   Échap : pause",
                     LARGEUR_FENETRE / 2.0f, y + 4, 20, transparence(TEXTE_DOUX, 0.8f));
}

static void voile_sombre(void)
{
    DrawRectangle(0, 0, LARGEUR_FENETRE, HAUTEUR_FENETRE, (Color) { 8, 6, 24, 170 });
}

static Rectangle rect_centre(float cx, float y, float w, float h)
{
    Rectangle r = { cx - w / 2.0f, y, w, h };
    return r;
}

static void dessiner_pause(void)
{
    float cx = LARGEUR_FENETRE / 2.0f;

    voile_sombre();
    texte_ombre_centre("Pause", cx, 200, 80, WHITE);
    if (bouton(rect_centre(cx, 330, 320, 64), "Reprendre", (Color) { 60, 180, 110, 255 }))
        jeu.en_pause = 0;
    if (bouton(rect_centre(cx, 414, 320, 64), "Recommencer", (Color) { 70, 120, 230, 255 }))
        demarrer_niveau(jeu.niveau);
    if (bouton(rect_centre(cx, 498, 320, 64), "Menu", (Color) { 120, 90, 200, 255 }))
        jeu.ecran = ECRAN_MENU;
}

static void dessiner_fin(void)
{
    float cx = LARGEUR_FENETRE / 2.0f, y = 340.0f;
    char t[64];

    voile_sombre();
    if (jeu.fin == FIN_GAGNEE)
    {
        texte_ombre_centre("Bravo !", cx, 150, 96, ACCENT);
        snprintf(t, sizeof t, "Niveau %d réussi avec %d points", jeu.niveau, jeu.score);
    }
    else
    {
        texte_ombre_centre("Temps écoulé", cx, 150, 80, WHITE);
        snprintf(t, sizeof t, "%d points sur %d : encore un effort !", jeu.score, jeu.objectif);
    }
    texte_centre(t, cx, 270, 32, TEXTE_CLAIR);

    if (jeu.fin == FIN_GAGNEE && jeu.niveau < NB_NIVEAUX)
    {
        snprintf(t, sizeof t, "Niveau %d", jeu.niveau + 1);
        if (bouton(rect_centre(cx, y, 320, 64), t, (Color) { 60, 180, 110, 255 }))
        {
            demarrer_niveau(jeu.niveau + 1);
            return;
        }
        y += 84.0f;
    }
    if (bouton(rect_centre(cx, y, 320, 64), "Rejouer", (Color) { 70, 120, 230, 255 }))
    {
        demarrer_niveau(jeu.niveau);
        return;
    }
    if (bouton(rect_centre(cx, y + 84.0f, 320, 64), "Menu", (Color) { 120, 90, 200, 255 }))
        jeu.ecran = ECRAN_MENU;
}

static void dessiner_jeu(void)
{
    dessiner_entete();
    dessiner_plateau();
    dessiner_effets();
    if (jeu.en_pause)
        dessiner_pause();
    else if (jeu.fin != FIN_AUCUNE)
    {
        dessiner_fin();
        /* les confettis passent devant le voile */
        dessiner_effets();
    }
    else
        dessiner_bas();
}

/* ------------------------------------------------------------------ */
/*  Menu et regles                                                    */
/* ------------------------------------------------------------------ */

/* quelques boules qui flottent derriere le menu */
static void dessiner_boules_decor(void)
{
    float t = (float) GetTime();
    int k;

    for (k = 0; k < 16; k++)
    {
        float vitesse = 18.0f + (k * 37 % 23);
        float x = fmodf(k * 173.0f, LARGEUR_FENETRE) + sinf(t * 0.6f + k) * 20.0f;
        float y = HAUTEUR_FENETRE + 80.0f - fmodf(t * vitesse + k * 97.0f, HAUTEUR_FENETRE + 160.0f);
        float echelle = 0.6f + (k % 5) * 0.18f;
        dessiner_boule(k % NB_COULEURS, (Vector2) { x, y }, echelle, 0.35f);
    }
}

static void dessiner_menu(void)
{
    float cx = LARGEUR_FENETRE / 2.0f;
    float t = (float) GetTime();
    const char *lettres[4] = { "B", "O", "L", "A" };
    char libelle[48];
    int k;

    dessiner_boules_decor();

    /* le titre : une boule par lettre */
    for (k = 0; k < 4; k++)
    {
        Vector2 c = { cx + (k - 1.5f) * 108.0f, 150.0f + sinf(t * 2.0f + k * 0.8f) * 8.0f };
        dessiner_ombre(c, 1.55f, 1.0f);
        dessiner_boule((k * 2) % NB_COULEURS, c, 1.55f, 1.0f);
        texte_ombre_centre(lettres[k], c.x, c.y - 30.0f, 64, WHITE);
    }
    texte_centre("Aligne 3 boules de la même couleur", cx, 222, 26, TEXTE_DOUX);

    for (k = 0; k < NB_NIVEAUX; k++)
    {
        static const Color COULEURS_NIVEAUX[NB_NIVEAUX] = {
            { 60, 180, 110, 255 }, { 236, 140, 40, 255 }, { 226, 70, 86, 255 } };
        snprintf(libelle, sizeof libelle, "Niveau %d  -  %d points", k + 1, OBJECTIFS[k]);
        if (bouton(rect_centre(cx, 290.0f + k * 78.0f, 380, 62), libelle, COULEURS_NIVEAUX[k]))
            demarrer_niveau(k + 1);
    }
    if (bouton(rect_centre(cx - 98, 540, 184, 58), "Règles", (Color) { 70, 120, 230, 255 }))
        jeu.ecran = ECRAN_REGLES;
    if (bouton(rect_centre(cx + 98, 540, 184, 58), "Quitter", (Color) { 120, 90, 200, 255 }))
        quitter = 1;

    snprintf(libelle, sizeof libelle, "%d secondes par niveau", DUREE_NIVEAU);
    texte_centre(libelle, cx, 630, 20, transparence(TEXTE_DOUX, 0.7f));
}

static void dessiner_regles(void)
{
    static const char *lignes[] = {
        "Échange deux boules qui se touchent : sur la même ligne,",
        "ou en diagonale avec la ligne du dessus ou du dessous.",
        "",
        "L'échange n'est accepté que s'il aligne au moins 3 boules",
        "de la même couleur (à l'horizontale ou en diagonale).",
        "",
        "Les boules alignées explosent : 1 point par boule.",
        "Les boules du dessus glissent vers le bas et de nouvelles",
        "boules tombent du haut. Les réactions en chaîne comptent aussi !",
        "",
        "Atteins l'objectif du niveau avant la fin du temps.",
        "Le chrono s'arrête pendant les animations.",
        "",
        "Souris : clique une boule puis sa voisine, ou fais-la glisser.",
        "H : montrer un coup possible     Échap : pause",
    };
    float cx = LARGEUR_FENETRE / 2.0f;
    Rectangle panneau = { 90, 60, LARGEUR_FENETRE - 180, 560 };
    size_t k;

    dessiner_boules_decor();
    DrawRectangleRounded(panneau, 0.06f, 12, (Color) { 14, 14, 40, 220 });
    texte_ombre_centre("Règles du jeu", cx, 86, 52, ACCENT);
    for (k = 0; k < sizeof lignes / sizeof lignes[0]; k++)
        texte_centre(lignes[k], cx, 166.0f + k * 28.0f, 24, TEXTE_CLAIR);

    if (bouton(rect_centre(cx, 640, 240, 58), "Retour", (Color) { 70, 120, 230, 255 })
        || IsKeyPressed(KEY_ESCAPE))
        jeu.ecran = ECRAN_MENU;
}

/* ------------------------------------------------------------------ */
/*  Programme principal                                               */
/* ------------------------------------------------------------------ */

static Font charger_police(int taille)
{
    /* toutes les lettres latines (accents compris) */
    int codes[224];
    int k;
    Font f;

    for (k = 0; k < 224; k++)
        codes[k] = 32 + k;
    f = LoadFontFromMemory(".ttf", police_fredoka_ttf, police_fredoka_ttf_taille, taille, codes, 224);
    if (f.texture.id == 0)
        return GetFontDefault();
    GenTextureMipmaps(&f.texture);
    SetTextureFilter(f.texture, TEXTURE_FILTER_TRILINEAR);
    return f;
}

int main(void)
{
    int k;

    srand((unsigned) time(NULL));
    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT);
    InitWindow(LARGEUR_FENETRE, HAUTEUR_FENETRE, "Bola");
    SetExitKey(KEY_NULL);           /* Echap sert a la pause, pas a quitter */
    SetTargetFPS(60);

    for (k = 0; k < NB_COULEURS; k++)
        tex_boule[k] = creer_texture_boule(COULEURS[k]);
    tex_ombre = creer_texture_douce(0);
    tex_lueur = creer_texture_douce(1);
    police_petite = charger_police(36);
    police_grande = charger_police(100);

    jeu.ecran = ECRAN_MENU;
    jeu.sel_l = jeu.appui_l = -1;

    while (!quitter && !WindowShouldClose())
    {
        /* limite le pas de temps : si la fenetre est deplacee, les boules ne "sautent" pas */
        float dt = fminf(GetFrameTime(), 1.0f / 30.0f);

        SetMouseCursor(MOUSE_CURSOR_DEFAULT);
        mettre_a_jour_effets(dt);
        if (jeu.ecran == ECRAN_JEU)
            mettre_a_jour_jeu(dt);

        BeginDrawing();
        dessiner_fond();
        switch (jeu.ecran)
        {
        case ECRAN_MENU:   dessiner_menu();   break;
        case ECRAN_REGLES: dessiner_regles(); break;
        case ECRAN_JEU:    dessiner_jeu();    break;
        }
        EndDrawing();
    }

    for (k = 0; k < NB_COULEURS; k++)
        UnloadTexture(tex_boule[k]);
    UnloadTexture(tex_ombre);
    UnloadTexture(tex_lueur);
    if (police_petite.texture.id != GetFontDefault().texture.id)
        UnloadFont(police_petite);
    if (police_grande.texture.id != GetFontDefault().texture.id)
        UnloadFont(police_grande);
    CloseWindow();
    return 0;
}
