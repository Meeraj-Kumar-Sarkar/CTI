#include <stdio.h>
#include <errno.h>

#ifdef _WIN32
#include <direct.h>
#else
#include <sys/stat.h>
#include <sys/types.h>
#endif

#include "history.h"

FILE *initializeHistory()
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
                 const char *sender,
                 const char *message)
{
    fprintf(fp,
            "[%02d:%02d] %s : %s\n",
            hour,
            minute,
            sender,
            message);

    fflush(fp);
}

void showHistory(FILE **fp)
{
    fclose(*fp);

    *fp = fopen("history/hist.txt", "r");

    int ch;

    while ((ch = fgetc(*fp)) != EOF)
        putchar(ch);

    fclose(*fp);

    *fp = fopen("history/hist.txt", "a+");
}