#ifndef HISTORY_H
#define HISTORY_H

#include <stdio.h>

FILE *initializeHistory();

void showHistory(FILE **fp);

void saveHistory(FILE *fp,
                 int hour,
                 int minute,
                 const char *sender,
                 const char *message);

#endif