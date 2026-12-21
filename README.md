# Bola_C_Game
Small game programmed in C

Jeu de type « match-3 » sur une grille en quinconce : échangez deux boules
voisines pour aligner au moins 3 symboles identiques (horizontalement ou en diagonale).

## Version graphique (recommandée)

`graphique/bola_graphique.c` est le même jeu dans une vraie fenêtre, toujours en C,
avec la bibliothèque [raylib](https://www.raylib.com) :

- de vraies boules en relief de 7 couleurs (ombrées pixel par pixel au démarrage) ;
- l'échange de deux boules animé (et un aller-retour quand l'échange est refusé) ;
- les boules alignées qui gonflent, s'illuminent puis éclatent en particules ;
- les boules du dessus qui glissent vers le bas avec un petit rebond, et les nouvelles
  qui tombent du haut ; les réactions en chaîne affichent « Combo x2 ! » ;
- à la souris : clic sur une boule puis sur sa voisine, ou glisser une boule vers sa voisine.
  `H` montre un coup possible (il s'affiche aussi après 7 s sans jouer), `Échap` met en pause.

### Compiler sous Windows (MinGW-w64 64 bits, ex. Code::Blocks récent ou w64devkit)

1. Téléchargez `raylib-5.5_win64_mingw-w64.zip` depuis
   <https://github.com/raysan5/raylib/releases/tag/5.5> et décompressez-le dans un dossier
   `raylib/` à la racine du dépôt (il doit contenir `raylib/include` et `raylib/lib`).
2. Depuis la racine du dépôt :

   ```
   gcc -std=c99 -O2 graphique/bola_graphique.c -o BolaGraphique.exe -Iraylib/include -Lraylib/lib -lraylib -lopengl32 -lgdi32 -lwinmm -mwindows -static
   ```

   (ou `mingw32-make graphique`). Le `.exe` obtenu se suffit à lui-même : la police est
   incluse dans le programme.

### Compiler sous Linux / macOS

Décompressez la version de raylib 5.5 pour votre système dans `raylib/`, puis `make graphique`
et `./bola_graphique` (ou `make graphique RAYLIB=/chemin/vers/raylib`).

## Version console : compiler et lancer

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

La police Fredoka utilisée par la version graphique est sous licence SIL OFL 1.1
(`graphique/OFL-Fredoka.txt`).
