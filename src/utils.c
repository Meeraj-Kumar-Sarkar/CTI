#include <stdio.h>
#include "utils.h"
#include "colors.h"

void clearScreen()
{
    printf("\033[2J\033[H");
}

void banner()
{
    clearScreen();

    printf(CYAN BOLD);
    printf("=========================================\n");
    printf("             TChat v0.0.1\n");
    printf("=========================================\n");
    printf(RESET);

    printf(GREEN "Status : Ready\n");
    printf(YELLOW "Type /help for commands.\n\n" RESET);
}