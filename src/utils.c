#include <stdio.h>
#include "utils.h"
#include "colors.h"

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

void enableAnsiColors(void)
{
#ifdef _WIN32
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut != INVALID_HANDLE_VALUE)
    {
        DWORD mode = 0;
        if (GetConsoleMode(hOut, &mode))
        {
            SetConsoleMode(hOut, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
        }
    }
    SetConsoleOutputCP(CP_UTF8);
#endif
}

void clearScreen(void)
{
    printf("\033[2J\033[H");
}

void banner(void)
{
    clearScreen();

    printf(CYAN BOLD);
    printf("=========================================\n");
    printf("             TChat v0.1.0\n");
    printf("=========================================\n");
    printf(RESET);

    printf(GREEN "Status : Ready (Multi-Client TCP Chat)\n");
    printf(YELLOW "Type /help for commands.\n\n" RESET);
}
