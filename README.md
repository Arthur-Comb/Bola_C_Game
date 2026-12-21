# Bola_C_Game
Small game programmed in C

## Tests (Linux / macOS)

Les tests de la détection des alignements compilent `Bola.c` avec un faux `windows.h` :

```sh
gcc -Wall -Wextra -g -fsanitize=address,undefined -Itests/stub \
    tests/test_alignements.c -o test_alignements && ./test_alignements
```

`-fsanitize=address,undefined` arrête le programme à la moindre lecture hors du tableau.
