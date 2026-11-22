#include <stdio.h>
#include <errno.h>

#ifdef _WIN32
#include <direct.h>
#else
#include <sys/stat.h>
#include <sys/types.h>
#endif

#include "history.h"

FILE *initializeHistory(void)
{
#ifdef _WIN32
    _mkdir("history");
#else
    mkdir("history", 0755);
#endif

    FILE *fp = fopen("history/hist.txt", "a+");

    return fp;
}

void saveHistory(FILE *fp,
                 int hour,
                 int minute,
                 const char *message)
{
    if (fp == NULL)
    {
        return;
    }

    fprintf(fp,
            "[%02d:%02d] You : %s\n",
            hour,
            minute,
            message);

    fflush(fp);
}

void saveHistoryLine(FILE *fp, const char *line)
{
    if (fp == NULL || line == NULL)
    {
        return;
    }

    fprintf(fp, "%s\n", line);
    fflush(fp);
}

void showHistory(FILE **fp)
{
    if (fp == NULL || *fp == NULL)
    {
        return;
    }

    fclose(*fp);

    *fp = fopen("history/hist.txt", "r");
    if (*fp != NULL)
    {
        int ch;
        while ((ch = fgetc(*fp)) != EOF)
        {
            putchar(ch);
        }
        fclose(*fp);
    }

    *fp = fopen("history/hist.txt", "a+");
}
