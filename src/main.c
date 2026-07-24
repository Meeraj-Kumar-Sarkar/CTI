#include <stdio.h>
#include <string.h>
#include <time.h>

#include "../include/colors.h"
#include "../include/utils.h"
#include "../include/history.h"
#include "../include/commands.h"

int main()
{
    char message[50];

    time_t raw;
    struct tm *local;

    FILE *fp = initializeHistory();

    if (fp == NULL)
    {
        printf("Couldn't open history.\n");
        return 1;
    }

    banner();

    while (1)
    {
        printf(BLUE "You > " RESET);

        fgets(message, sizeof(message), stdin);

        message[strcspn(message, "\n")] = '\0';

        if (strcmp(message, "/help") == 0)
        {
            helpCommand();
            continue;
        }

        if (strcmp(message, "/clear") == 0)
        {
            banner();
            continue;
        }

        if (strcmp(message, "/history") == 0)
        {
            showHistory(&fp);
            continue;
        }

        if (strcmp(message, "/about") == 0)
        {
            aboutCommand();
            continue;
        }

        if (strcmp(message, "/time") == 0)
        {
            timeCommand();
            continue;
        }

        if (strcmp(message, "/exit") == 0)
        {
            fclose(fp);
            break;
        }

        time(&raw);

        local = localtime(&raw);

        printf(GREEN "[%02d:%02d]" RESET
                     " You : %s\n",
               local->tm_hour,
               local->tm_min,
               message);

        saveHistory(fp,
                    local->tm_hour,
                    local->tm_min,
                    message);
    }

    return 0;
}