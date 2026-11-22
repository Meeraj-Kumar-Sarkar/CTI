#include <stdio.h>
#include <time.h>

#include "commands.h"
#include "colors.h"

void helpCommand(void)
{
    printf(CYAN);
    printf("\n=============== Commands ===============\n");
    printf("/help                  - Show this help\n");
    printf("/list                  - List online users\n");
    printf("/msg <user> <message>  - Private message\n");
    printf("/rename <new_name>     - Change nickname\n");
    printf("/clear                 - Clear screen\n");
    printf("/history               - Show chat history\n");
    printf("/time                  - Show current time\n");
    printf("/about                 - About TChat\n");
    printf("/exit                  - Leave chat\n");
    printf("========================================\n\n");
    printf(RESET);
}

void aboutCommand(void)
{
    printf(CYAN);

    printf("\nTChat v0.1.0\n");
    printf("Developer : Meeraj (Miku)\n");
    printf("Language  : C (Cross-platform TCP Chat)\n\n");

    printf(RESET);
}

void timeCommand(void)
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
