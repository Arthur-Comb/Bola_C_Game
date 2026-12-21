# Bola_C_Game
Small game programmed in C

Jeu console de type « match-3 » sur une grille en quinconce : échangez deux boules
voisines pour aligner au moins 3 symboles identiques (horizontalement ou en diagonale).

## Compiler et lancer

- **Linux / macOS** : `make` puis `./bola`
- **Windows (MinGW / Code::Blocks)** : `gcc Bola.c -o Bola.exe` puis `Bola.exe`

Pour tester plus vite, la durée d'un niveau se change à la compilation :
`make CFLAGS="-std=c99 -Wall -Wextra -DDUREE_NIVEAU=30"`.

## Jouer

- Le score, l'objectif et le temps restant sont affichés au-dessus de la grille.
- Tapez deux boules voisines, colonne (lettre) puis ligne (chiffre) : `B1 D1`, `c2 d3`…
- `S` sauvegarde la grille, `Q` revient au menu. Le menu permet de recharger une grille.
- Niveaux 1 / 2 / 3 : 20 / 40 / 80 points en 120 secondes. Le chronomètre est en
  pause pendant la chute des boules et pendant la sauvegarde.
- À la fin d'un niveau : rejouer, passer au niveau suivant (si gagné) ou revenir au menu.
