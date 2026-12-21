# Compilation de Bola sous Linux / macOS (et Windows avec MinGW + make)
CC      ?= cc
CFLAGS  ?= -std=c99 -Wall -Wextra -O2

bola: Bola.c
	$(CC) $(CFLAGS) -o $@ Bola.c

# Version graphique (fenetre + animations), necessite raylib 5.5.
# RAYLIB = dossier qui contient include/ et lib/ de raylib (par defaut ./raylib).
RAYLIB ?= raylib
ifeq ($(OS),Windows_NT)
GRAPHIQUE      = BolaGraphique.exe
LIBS_GRAPHIQUE = -lraylib -lopengl32 -lgdi32 -lwinmm -mwindows -static
else ifeq ($(shell uname -s),Darwin)
GRAPHIQUE      = bola_graphique
LIBS_GRAPHIQUE = -lraylib -framework OpenGL -framework Cocoa -framework IOKit -framework CoreVideo
else
GRAPHIQUE      = bola_graphique
LIBS_GRAPHIQUE = -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
endif

graphique: $(GRAPHIQUE)

$(GRAPHIQUE): graphique/bola_graphique.c graphique/police_fredoka.h
	$(CC) $(CFLAGS) -o $@ graphique/bola_graphique.c -I$(RAYLIB)/include -L$(RAYLIB)/lib $(LIBS_GRAPHIQUE)

clean:
	rm -f bola bola_graphique BolaGraphique.exe

.PHONY: clean graphique
