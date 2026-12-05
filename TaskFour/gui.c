/*
 * Практична робота №4. Гра «Вгадай Слово» (графічна версія для Windows).
 *
 * Слово показано рядом клітинок: закриті літери - зірочки.
 * Гравець вводить літеру й позицію (або натискає на клітинку, щоб
 * обрати позицію) і натискає «Перевірити» чи Enter.
 * Гра закінчується, коли відкрито всі літери або вичерпано MAX_FAILS
 * невдалих спроб. Логіка гри - у game.c, спільна з консольною версією.
 *
 * Компіляція (MinGW у Windows):
 *     windres gui.rc -O coff -o gui_res.o
 *     gcc gui.c game.c gui_res.o -o guess_word_gui.exe -mwindows -municode
 * Крос-компіляція з Linux:
 *     x86_64-w64-mingw32-windres gui.rc -O coff -o gui_res.o
 *     x86_64-w64-mingw32-gcc gui.c game.c gui_res.o -o guess_word_gui.exe -mwindows -municode
 */
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif

#include <windows.h>
#include <stdio.h>
#include <wchar.h>

#include "game.h"

#define WIN_W 600
#define WIN_H 350
#define CELL_SIZE 46
#define CELL_GAP 6

/* Ідентифікатори елементів керування. */
#define ID_CHECK    IDOK   /* Enter у вікні натискає саме цю кнопку */
#define ID_NEW_GAME 101
#define ID_LETTER   102
#define ID_POSITION 103
#define ID_CELL     200    /* 200..200+MAX_WORD_LEN-1 - клітинки слова */

static Game game;
static bool game_over;

static HWND hwnd_main;
static HWND hwnd_info, hwnd_fails, hwnd_status;
static HWND hwnd_letter, hwnd_position, hwnd_check;
static HWND hwnd_cells[MAX_WORD_LEN];
static HWND hwnd_indexes[MAX_WORD_LEN];

static HFONT font_ui, font_title, font_cell, font_small;
static HBRUSH brush_bg;
static COLORREF status_color;

static HFONT make_font(int height, int weight, const wchar_t *face)
{
    return CreateFontW(-height, 0, 0, 0, weight, FALSE, FALSE, FALSE,
                       DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                       CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, face);
}

static HWND add_control(const wchar_t *cls, const wchar_t *text, DWORD style,
                        int x, int y, int w, int h, int id, HFONT font)
{
    HWND h_ctl = CreateWindowExW(0, cls, text, WS_CHILD | WS_VISIBLE | style,
                                 x, y, w, h, hwnd_main, (HMENU)(INT_PTR)id,
                                 GetModuleHandleW(NULL), NULL);
    SendMessageW(h_ctl, WM_SETFONT, (WPARAM)font, TRUE);
    return h_ctl;
}

static void set_status(const wchar_t *text, COLORREF color)
{
    status_color = color;
    SetWindowTextW(hwnd_status, text);
    InvalidateRect(hwnd_status, NULL, TRUE);
}

/* Оновлює клітинки слова та лічильник невдалих спроб. */
static void refresh_word(bool reveal)
{
    int total_w = game.length * CELL_SIZE + (game.length - 1) * CELL_GAP;
    int x0 = (WIN_W - total_w) / 2;

    for (int i = 0; i < MAX_WORD_LEN; i++) {
        if (i < game.length) {
            int x = x0 + i * (CELL_SIZE + CELL_GAP);
            char c = reveal ? game.word[i] : game.mask[i];
            wchar_t text[2] = { (wchar_t)(c >= 'a' && c <= 'z' ? c - 'a' + 'A' : c), 0 };
            wchar_t index[8];
            swprintf(index, 8, L"%d", i);

            SetWindowTextW(hwnd_cells[i], text);
            SetWindowTextW(hwnd_indexes[i], index);
            MoveWindow(hwnd_cells[i], x, 70, CELL_SIZE, CELL_SIZE, TRUE);
            MoveWindow(hwnd_indexes[i], x, 70 + CELL_SIZE + 2, CELL_SIZE, 18, TRUE);
            ShowWindow(hwnd_cells[i], SW_SHOW);
            ShowWindow(hwnd_indexes[i], SW_SHOW);
            EnableWindow(hwnd_cells[i], !game_over && game.mask[i] == HIDDEN);
        } else {
            ShowWindow(hwnd_cells[i], SW_HIDE);
            ShowWindow(hwnd_indexes[i], SW_HIDE);
        }
    }

    wchar_t fails[64];
    swprintf(fails, 64, L"Невдалих спроб: %d з %d", game.fails, MAX_FAILS);
    SetWindowTextW(hwnd_fails, fails);
}

static void set_input_enabled(bool enabled)
{
    EnableWindow(hwnd_letter, enabled);
    EnableWindow(hwnd_position, enabled);
    EnableWindow(hwnd_check, enabled);
}

static void start_new_game(void)
{
    game_new(&game);
    game_over = false;

    wchar_t info[96];
    swprintf(info, 96, L"Загадано слово з %d літер. Можна помилитися %d раз(и).",
             game.length, MAX_FAILS);
    SetWindowTextW(hwnd_info, info);

    SetWindowTextW(hwnd_letter, L"");
    SetWindowTextW(hwnd_position, game.length == 1 ? L"0" : L"");
    set_input_enabled(true);
    refresh_word(false);
    set_status(L"Введіть літеру та її позицію (позиції рахуються з 0).",
               GetSysColor(COLOR_WINDOWTEXT));
    SetFocus(hwnd_letter);
}

static void finish_game(void)
{
    game_over = true;
    set_input_enabled(false);
    refresh_word(true);

    wchar_t word[MAX_WORD_LEN + 1];
    for (int i = 0; i <= game.length; i++)
        word[i] = (wchar_t)game.word[i];

    wchar_t text[128];
    if (game_is_won(&game)) {
        swprintf(text, 128, L"Вітаємо! Ви відгадали слово \"%ls\".", word);
        set_status(text, RGB(0, 128, 0));
        MessageBoxW(hwnd_main, text, L"Перемога", MB_OK | MB_ICONINFORMATION);
    } else {
        swprintf(text, 128, L"Невдалі спроби вичерпано. Загадане слово: \"%ls\".", word);
        set_status(text, RGB(192, 0, 0));
        MessageBoxW(hwnd_main, text, L"Гру завершено", MB_OK | MB_ICONWARNING);
    }
    SetFocus(GetDlgItem(hwnd_main, ID_NEW_GAME));
}

static void check_guess(void)
{
    if (game_over)
        return;

    wchar_t letter_text[8], position_text[16];
    GetWindowTextW(hwnd_letter, letter_text, 8);
    GetWindowTextW(hwnd_position, position_text, 16);

    if (letter_text[0] == 0) {
        set_status(L"Введіть літеру.", RGB(192, 0, 0));
        SetFocus(hwnd_letter);
        return;
    }
    if (position_text[0] == 0) {
        set_status(L"Введіть позицію або натисніть на клітинку слова.", RGB(192, 0, 0));
        SetFocus(hwnd_position);
        return;
    }

    /* Не-латинські символи передаємо як 0 - game_guess їх відхилить. */
    char letter = letter_text[0] < 128 ? (char)letter_text[0] : 0;
    int position = _wtoi(position_text);

    wchar_t text[128];
    switch (game_guess(&game, letter, position)) {
    case GUESS_HIT:
        swprintf(text, 128, L"Вгадали! Літера '%lc' стоїть у позиції %d.",
                 (wchar_t)game.mask[position], position);
        set_status(text, RGB(0, 128, 0));
        break;
    case GUESS_MISS:
        swprintf(text, 128, L"Не вгадали. Залишилося спроб: %d.", MAX_FAILS - game.fails);
        set_status(text, RGB(192, 0, 0));
        break;
    case GUESS_ALREADY_OPEN:
        swprintf(text, 128, L"Позиція %d вже відкрита, оберіть іншу.", position);
        set_status(text, RGB(200, 120, 0));
        break;
    case GUESS_BAD_POSITION:
        swprintf(text, 128, L"У слові немає позиції %d. Допустимі позиції: від 0 до %d.",
                 position, game.length - 1);
        set_status(text, RGB(200, 120, 0));
        break;
    case GUESS_BAD_LETTER:
        set_status(L"Потрібно ввести латинську літеру.", RGB(200, 120, 0));
        break;
    }

    refresh_word(false);
    SetWindowTextW(hwnd_letter, L"");
    SetFocus(hwnd_letter);

    if (game_is_won(&game) || game_is_lost(&game))
        finish_game();
}

static void create_controls(void)
{
    font_ui = make_font(16, FW_NORMAL, L"Segoe UI");
    font_title = make_font(24, FW_BOLD, L"Segoe UI");
    font_cell = make_font(26, FW_BOLD, L"Consolas");
    font_small = make_font(13, FW_NORMAL, L"Segoe UI");

    add_control(L"STATIC", L"Вгадай Слово", SS_CENTER, 0, 10, WIN_W, 32, -1, font_title);
    hwnd_info = add_control(L"STATIC", L"", SS_CENTER, 0, 42, WIN_W, 22, -1, font_ui);

    for (int i = 0; i < MAX_WORD_LEN; i++) {
        hwnd_cells[i] = add_control(L"BUTTON", L"*", BS_PUSHBUTTON,
                                    0, 70, CELL_SIZE, CELL_SIZE, ID_CELL + i, font_cell);
        hwnd_indexes[i] = add_control(L"STATIC", L"", SS_CENTER,
                                      0, 0, CELL_SIZE, 18, -1, font_small);
    }

    int y = 160;
    add_control(L"STATIC", L"Літера:", SS_RIGHT, 90, y + 4, 70, 22, -1, font_ui);
    hwnd_letter = add_control(L"EDIT", L"", WS_BORDER | WS_TABSTOP | ES_CENTER,
                              166, y, 50, 28, ID_LETTER, font_cell);
    SendMessageW(hwnd_letter, EM_LIMITTEXT, 1, 0);

    add_control(L"STATIC", L"Позиція:", SS_RIGHT, 222, y + 4, 76, 22, -1, font_ui);
    hwnd_position = add_control(L"EDIT", L"", WS_BORDER | WS_TABSTOP | ES_CENTER | ES_NUMBER,
                                304, y, 60, 28, ID_POSITION, font_cell);
    SendMessageW(hwnd_position, EM_LIMITTEXT, 2, 0);

    hwnd_check = add_control(L"BUTTON", L"Перевірити", BS_DEFPUSHBUTTON | WS_TABSTOP,
                             378, y - 1, 130, 30, ID_CHECK, font_ui);

    hwnd_fails = add_control(L"STATIC", L"", SS_CENTER, 0, 212, WIN_W, 22, -1, font_ui);
    hwnd_status = add_control(L"STATIC", L"", SS_CENTER, 20, 240, WIN_W - 40, 44, -1, font_ui);

    add_control(L"BUTTON", L"Нова гра", BS_PUSHBUTTON | WS_TABSTOP,
                (WIN_W - 140) / 2, 300, 140, 32, ID_NEW_GAME, font_ui);
}

static LRESULT CALLBACK window_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    switch (msg) {
    case WM_CREATE:
        hwnd_main = hwnd;
        create_controls();
        start_new_game();
        return 0;

    case WM_COMMAND: {
        int id = LOWORD(wparam);
        if (id == ID_CHECK) {
            check_guess();
        } else if (id == ID_NEW_GAME) {
            start_new_game();
        } else if (id >= ID_CELL && id < ID_CELL + MAX_WORD_LEN) {
            /* Натискання на клітинку обирає позицію. */
            wchar_t index[8];
            swprintf(index, 8, L"%d", id - ID_CELL);
            SetWindowTextW(hwnd_position, index);
            SetFocus(hwnd_letter);
        }
        return 0;
    }

    case WM_CTLCOLORSTATIC: {
        HDC hdc = (HDC)wparam;
        SetBkColor(hdc, GetSysColor(COLOR_WINDOW));
        SetTextColor(hdc, (HWND)lparam == hwnd_status ? status_color
                                                      : GetSysColor(COLOR_WINDOWTEXT));
        return (LRESULT)brush_bg;
    }

    case WM_DESTROY:
        DeleteObject(font_ui);
        DeleteObject(font_title);
        DeleteObject(font_cell);
        DeleteObject(font_small);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wparam, lparam);
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE prev, PWSTR cmd_line, int show)
{
    (void)prev;
    (void)cmd_line;

    brush_bg = GetSysColorBrush(COLOR_WINDOW);

    WNDCLASSW wc = { 0 };
    wc.lpfnWndProc = window_proc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW);
    wc.hIcon = LoadIconW(NULL, (LPCWSTR)IDI_QUESTION);
    wc.hbrBackground = brush_bg;
    wc.lpszClassName = L"GuessWordWindow";
    RegisterClassW(&wc);

    /* Розмір вікна підбираємо так, щоб клієнтська область була WIN_W x WIN_H. */
    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    RECT rc = { 0, 0, WIN_W, WIN_H };
    AdjustWindowRect(&rc, style, FALSE);

    HWND hwnd = CreateWindowW(wc.lpszClassName, L"Вгадай Слово", style,
                              CW_USEDEFAULT, CW_USEDEFAULT,
                              rc.right - rc.left, rc.bottom - rc.top,
                              NULL, NULL, instance, NULL);
    ShowWindow(hwnd, show);
    UpdateWindow(hwnd);

    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        /* IsDialogMessage дає перехід Tab-ом між полями та Enter = «Перевірити». */
        if (!IsDialogMessageW(hwnd, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
    return (int)msg.wParam;
}
