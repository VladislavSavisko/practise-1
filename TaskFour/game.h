/*
 * Логіка гри «Вгадай Слово», спільна для консольної (main.c)
 * та графічної (gui.c) версій.
 */
#ifndef GAME_H
#define GAME_H

#include <stdbool.h>

#define MAX_WORD_LEN 16   /* найбільша довжина слова */
#define MAX_FAILS 5       /* дозволена кількість невдалих спроб */
#define HIDDEN '*'        /* символ, яким закрито невідгадану літеру */

typedef enum {
    GUESS_HIT,           /* літера є у вказаній позиції - відкрито */
    GUESS_MISS,          /* не вгадали - зараховано невдалу спробу */
    GUESS_ALREADY_OPEN,  /* ця позиція вже відкрита */
    GUESS_BAD_POSITION,  /* позиції немає в слові */
    GUESS_BAD_LETTER     /* введено не латинську літеру */
} GuessResult;

typedef struct {
    const char *word;              /* рядок матриці WORDS */
    int length;                    /* довжина слова */
    char mask[MAX_WORD_LEN + 1];   /* слово, яке бачить гравець: літери та '*' */
    int opened;                    /* скільки літер уже відкрито */
    int fails;                     /* скільки невдалих спроб */
} Game;

/* Випадково обирає слово з матриці і закриває всі його літери. */
void game_new(Game *game);

/* Перевіряє, чи стоїть літера letter у позиції position (рахуємо з 0). */
GuessResult game_guess(Game *game, char letter, int position);

bool game_is_won(const Game *game);
bool game_is_lost(const Game *game);

#endif
