#ifndef UTILS_H
#define UTILS_H

#include <stdio.h>

void clearInputBuffer();
int readInt(const char *prompt);
int readIntRange(const char *prompt, int min, int max);
float readFloat(const char *prompt);
float readFloatRange(const char *prompt, float min, float max);
void readToken(const char *prompt, char *buffer, int width);
void readLine(const char *prompt, char *buffer, int size);
int confirmYesNo(const char *prompt);
int isEmptyString(const char *s);
int containsIgnoreCase(const char *haystack, const char *needle);
int equalsIgnoreCase(const char *a, const char *b);
void printSuccess(const char *msg);
void printError(const char *msg);
void printInfo(const char *msg);
void ensureDataDir();
void ensureReportsDir();

#endif
