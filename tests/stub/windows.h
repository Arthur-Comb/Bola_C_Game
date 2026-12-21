/* Faux windows.h : permet de compiler Bola.c sous Linux/macOS pour les tests.
   Ne sert QUE pour les tests, le jeu reel reste compile sous Windows. */
#ifndef FAUX_WINDOWS_H
#define FAUX_WINDOWS_H
#include <string.h>
typedef void *HANDLE;
#define STD_OUTPUT_HANDLE 0
static inline HANDLE GetStdHandle(int n) { (void)n; return 0; }
static inline void SetConsoleTextAttribute(HANDLE h, int a) { (void)h; (void)a; }
static inline void Sleep(unsigned ms) { (void)ms; }
#endif
