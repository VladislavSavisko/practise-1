/*
 * Практична робота №4. Гра «Вгадай Слово» (консольна версія).
 *
 * Програма випадково обирає слово з матриці символів і показує його
 * зірочками. Гравець вводить літеру та її позицію в слові (рахуючи з 0).
 * Якщо літера стоїть у цій позиції, зірочка замінюється на літеру,
 * інакше зараховується невдала спроба.
 * Гра закінчується, коли відкрито всі літери або вичерпано MAX_FAILS
 * невдалих спроб.
 *
 * Компіляція в Linux:            gcc main.c game.c -o guess_word
 * Компіляція в Windows (MinGW):  gcc main.c game.c -o guess_word.exe
 */
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#endif

#include "game.h"

#define LINE_LEN 64

/* Виводить слово у вигляді { 'i', '*' } і під ним номери позицій. */
static void print_word(const Game *game)
{
    printf("\nСлово: {");
    for (int i = 0; i < game->length; i++)
        printf(" '%c'%s", game->mask[i], i + 1 < game->length ? "," : " ");
    printf("}\n");

    printf("Позиція:");
    for (int i = 0; i < game->length; i++)
        printf("  %-3d", i);
    printf("\nНевдалих спроб: %d з %d\n", game->fails, MAX_FAILS);
}

/* Читає рядок зі стандартного вводу. Повертає false, якщо ввід закінчився. */
static bool read_line(const char *prompt, char *buf, size_t size)
{
    printf("%s", prompt);
    fflush(stdout);
    if (fgets(buf, (int)size, stdin) == NULL)
        return false;
    buf[strcspn(buf, "\r\n")] = '\0';
    return true;
}

/* Читає одну літеру. */
static bool read_letter(char *letter)
{
    char line[LINE_LEN];
    for (;;) {
        if (!read_line("Введіть літеру: ", line, sizeof line))
            return false;
        char c;
        char extra;
        if (sscanf(line, " %c %c", &c, &extra) == 1) {
            *letter = c;
            return true;
        }
        printf("Потрібно ввести рівно одну літеру.\n");
    }
}

/* Читає ціле число - позицію літери. */
static bool read_position(int *position)
{
    char line[LINE_LEN];
    for (;;) {
        if (!read_line("Введіть позицію: ", line, sizeof line))
            return false;
        int value;
        char extra;
        if (sscanf(line, "%d %c", &value, &extra) == 1) {
            *position = value;
            return true;
        }
        printf("Позиція має бути цілим числом.\n");
    }
}

/* Одна партія. Повертає false, якщо ввід закінчився посеред гри. */
static bool play(void)
{
    Game game;
    game_new(&game);

    printf("\nЗагадано слово з %d літер. Можна помилитися %d раз(и).\n",
           game.length, MAX_FAILS);

    while (!game_is_won(&game) && !game_is_lost(&game)) {
        print_word(&game);

        char letter;
        int position;
        if (!read_letter(&letter) || !read_position(&position))
            return false;

        switch (game_guess(&game, letter, position)) {
        case GUESS_HIT:
            printf("Вгадали! Літера '%c' стоїть у позиції %d.\n",
                   game.mask[position], position);
            break;
        case GUESS_MISS:
            printf("Не вгадали. Залишилося спроб: %d.\n",
                   MAX_FAILS - game.fails);
            break;
        case GUESS_ALREADY_OPEN:
            printf("Позиція %d вже відкрита, оберіть іншу.\n", position);
            break;
        case GUESS_BAD_POSITION:
            printf("У слові немає позиції %d. Допустимі позиції: від 0 до %d.\n",
                   position, game.length - 1);
            break;
        case GUESS_BAD_LETTER:
            printf("Потрібно ввести латинську літеру.\n");
            break;
        }
    }

    print_word(&game);
    if (game_is_won(&game))
        printf("\nВітаємо! Ви відгадали слово \"%s\".\n", game.word);
    else
        printf("\nНевдалі спроби вичерпано. Загадане слово: \"%s\".\n", game.word);
    return true;
}

int main(void)
{
#ifdef _WIN32
    /* Щоб українські повідомлення правильно показувалися в консолі Windows. */
    SetConsoleOutputCP(CP_UTF8);
#endif

    printf("=== Гра «Вгадай Слово» ===\n");
    printf("Вводьте літеру та її позицію в слові (позиції рахуються з 0).\n");

    char answer[LINE_LEN];
    while (play()) {
        if (!read_line("\nЗіграти ще раз? (y/n): ", answer, sizeof answer))
            break;
        if (answer[0] != 'y' && answer[0] != 'Y')
            break;
    }

    printf("\nДо побачення!\n");
    return 0;
}
