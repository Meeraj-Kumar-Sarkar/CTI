#include <stdio.h>
#include <time.h>

#include "commands.h"
#include "colors.h"

void helpCommand()
{
    printf(CYAN);
    printf("\n========== Commands ==========\n");

    printf("/help\n");
    printf("/clear\n");
    printf("/history\n");
    printf("/about\n");
    printf("/time\n");
    printf("/exit\n");

    printf("==============================\n\n");

    printf(RESET);
}

void aboutCommand()
{
    printf(CYAN);

    printf("\nTChat v0.0.1\n");
    printf("Developer : Meeraj (Miku)\n");
    printf("Language : C\n\n");

    printf(RESET);
}

void timeCommand()
{
    time_t raw;

    time(&raw);

    struct tm *t = localtime(&raw);

    printf(YELLOW);

    printf("\nCurrent Time : %02d:%02d:%02d\n\n",
           t->tm_hour,
           t->tm_min,
           t->tm_sec);

    printf(RESET);
}