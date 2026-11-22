#ifndef HISTORY_H
#define HISTORY_H

#include <stdio.h>

FILE *initializeHistory(void);

void showHistory(FILE **fp);

void saveHistory(FILE *fp,
                 int hour,
                 int minute,
                 const char *message);

void saveHistoryLine(FILE *fp, const char *line);

#endif
