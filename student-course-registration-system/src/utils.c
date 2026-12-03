#include "../include/utils.h"
#include "../include/ui.h"
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#ifdef _WIN32
#include <direct.h>
#define MKDIR(path) _mkdir(path)
#else
#include <sys/stat.h>
#include <sys/types.h>
#define MKDIR(path) mkdir(path, 0755)
#endif

void clearInputBuffer()
{
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF)
    {
    }
}

int readInt(const char *prompt)
{
    int value;
    int result;
    while (1)
    {
        ui_prompt(prompt);
        result = scanf("%d", &value);
        if (result == EOF)
            return 0;
        if (result == 1)
        {
            clearInputBuffer();
            return value;
        }
        clearInputBuffer();
        ui_error("Invalid number. Please try again.");
    }
}

int readIntRange(const char *prompt, int min, int max)
{
    int value;
    while (1)
    {
        value = readInt(prompt);
        if (feof(stdin))
            return min;
        if (value >= min && value <= max)
        {
            return value;
        }
        ui_error("Please enter a value between %d and %d.", min, max);
    }
}

float readFloat(const char *prompt)
{
    float value;
    int result;
    while (1)
    {
        ui_prompt(prompt);
        result = scanf("%f", &value);
        if (result == EOF)
            return 0.0f;
        if (result == 1)
        {
            clearInputBuffer();
            return value;
        }
        clearInputBuffer();
        ui_error("Invalid number. Please try again.");
    }
}

float readFloatRange(const char *prompt, float min, float max)
{
    float value;
    while (1)
    {
        value = readFloat(prompt);
        if (feof(stdin))
            return min;
        if (value >= min && value <= max)
        {
            return value;
        }
        ui_error("Please enter a value between %.1f and %.1f.", min, max);
    }
}

void readToken(const char *prompt, char *buffer, int width)
{
    char format[16];
    while (1)
    {
        ui_prompt(prompt);
        snprintf(format, sizeof(format), "%%%ds", width);
        int res = scanf(format, buffer);
        if (res == EOF)
        {
            buffer[0] = '\0';
            return;
        }
        if (res == 1)
        {
            clearInputBuffer();
            if (!isEmptyString(buffer))
            {
                return;
            }
        }
        else
        {
            clearInputBuffer();
        }
        ui_error("Input cannot be empty.");
    }
}

void readLine(const char *prompt, char *buffer, int size)
{
    char format[16];
    while (1)
    {
        ui_prompt(prompt);
        snprintf(format, sizeof(format), " %%%d[^\n]", size - 1);
        int res = scanf(format, buffer);
        if (res == EOF)
        {
            buffer[0] = '\0';
            return;
        }
        if (res == 1)
        {
            clearInputBuffer();
            if (!isEmptyString(buffer))
            {
                return;
            }
        }
        else
        {
            clearInputBuffer();
        }
        ui_error("Input cannot be empty.");
    }
}

int confirmYesNo(const char *prompt)
{
    char c;
    while (1)
    {
        ui_prompt(prompt);
        int res = scanf(" %c", &c);
        if (res == EOF)
            return 0;
        if (res == 1)
        {
            clearInputBuffer();
            if (c == 'Y' || c == 'y') return 1;
            if (c == 'N' || c == 'n') return 0;
        }
        else
        {
            clearInputBuffer();
        }
        ui_error("Please enter Y or N.");
    }
}

int isEmptyString(const char *s)
{
    while (*s)
    {
        if (!isspace((unsigned char)*s)) return 0;
        s++;
    }
    return 1;
}

int containsIgnoreCase(const char *haystack, const char *needle)
{
    if (!haystack || !needle) return 0;
    const char *h = haystack;
    while (*h)
    {
        const char *a = h;
        const char *b = needle;
        while (*a && *b && toupper((unsigned char)*a) == toupper((unsigned char)*b))
        {
            a++;
            b++;
        }
        if (*b == '\0') return 1;
        h++;
    }
    return 0;
}

int equalsIgnoreCase(const char *a, const char *b)
{
    if (!a || !b) return 0;
    while (*a && *b)
    {
        if (toupper((unsigned char)*a) != toupper((unsigned char)*b)) return 0;
        a++;
        b++;
    }
    return *a == *b;
}

void printSuccess(const char *msg)
{
    ui_success("%s", msg);
}

void printError(const char *msg)
{
    ui_error("%s", msg);
}

void printInfo(const char *msg)
{
    ui_info("%s", msg);
}

void ensureDataDir()
{
    MKDIR("data");
}

void ensureReportsDir()
{
    MKDIR("reports");
}
