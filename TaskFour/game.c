#include "game.h"

#include <ctype.h>
#include <stdlib.h>
#include <time.h>

/*
 * Матриця символів: кожний рядок - окреме слово.
 * Невказані елементи рядка заповнюються '\0', тому довжину слова
 * визначаємо, рахуючи символи до першого '\0'.
 */
static const char WORDS[][MAX_WORD_LEN + 1] = {
    { 't', 'h', 'i', 's' },
    { 'i', 's' },
    { 'a' },
    { 'w', 'o', 'r', 'd' },
    { 'a', 'r', 'r', 'a', 'y' },
    { 'm', 'a', 't', 'r', 'i', 'x' },
    { 'l', 'e', 't', 't', 'e', 'r' },
    { 'r', 'a', 'n', 'd', 'o', 'm' },
    { 'p', 'r', 'o', 'g', 'r', 'a', 'm' },
    { 'c', 'o', 'n', 's', 'o', 'l', 'e' },
};

#define WORD_COUNT ((int)(sizeof(WORDS) / sizeof(WORDS[0])))

static int word_length(const char *word)
{
    int len = 0;
    while (len < MAX_WORD_LEN && word[len] != '\0')
        len++;
    return len;
}

void game_new(Game *game)
{
    static bool seeded = false;
    if (!seeded) {
        srand((unsigned)time(NULL));
        seeded = true;
    }

    game->word = WORDS[rand() % WORD_COUNT];
    game->length = word_length(game->word);
    for (int i = 0; i < game->length; i++)
        game->mask[i] = HIDDEN;
    game->mask[game->length] = '\0';
    game->opened = 0;
    game->fails = 0;
}

GuessResult game_guess(Game *game, char letter, int position)
{
    if (!isalpha((unsigned char)letter))
        return GUESS_BAD_LETTER;
    if (position < 0 || position >= game->length)
        return GUESS_BAD_POSITION;
    if (game->mask[position] != HIDDEN)
        return GUESS_ALREADY_OPEN;

    letter = (char)tolower((unsigned char)letter);
    if (game->word[position] == letter) {
        game->mask[position] = letter;
        game->opened++;
        return GUESS_HIT;
    }

    game->fails++;
    return GUESS_MISS;
}

bool game_is_won(const Game *game)
{
    return game->opened == game->length;
}

bool game_is_lost(const Game *game)
{
    return game->fails >= MAX_FAILS;
}
