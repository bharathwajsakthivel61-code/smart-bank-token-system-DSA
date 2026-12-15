#define _CRT_SECURE_NO_WARNINGS
#include "common.h"
#include <stdarg.h>

#ifdef _WIN32
#include <windows.h>
#ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
#define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
#endif
#endif

#define C_RESET   "\x1b[0m"
#define C_BOLD    "\x1b[1m"
#define C_DIM     "\x1b[2m"
#define C_CYAN    "\x1b[36m"
#define C_GREEN   "\x1b[32m"
#define C_RED     "\x1b[31m"
#define C_YELLOW  "\x1b[33m"
#define C_BLUE    "\x1b[34m"
#define C_WHITE   "\x1b[97m"

static int g_colorEnabled = 0;

static const char *paint(const char *code)
{
    return g_colorEnabled ? code : "";
}

void uiInit(void)
{
#ifdef _WIN32
    HANDLE output = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;

    SetConsoleTitleA(APP_NAME);
    if (output != INVALID_HANDLE_VALUE && GetConsoleMode(output, &mode)) {
        if (SetConsoleMode(output, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING)) {
            g_colorEnabled = 1;
        }
    }
#else
    g_colorEnabled = 1;
#endif
}

void uiClear(void)
{
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

void readLine(char *buffer, int size)
{
    int length;
    if (size <= 0) {
        return;
    }
    if (fgets(buffer, size, stdin) == NULL) {
        buffer[0] = '\0';
        return;
    }
    length = (int)strlen(buffer);
    while (length > 0 &&
           (buffer[length - 1] == '\n' || buffer[length - 1] == '\r')) {
        buffer[--length] = '\0';
    }
}

void uiPause(void)
{
    char line[8];
    printf("  %sPress Enter to continue...%s", paint(C_DIM), paint(C_RESET));
    readLine(line, (int)sizeof line);
}

void uiHeader(const char *subtitle)
{
    char stamp[64];
    uiClock(time(NULL), stamp, (int)sizeof stamp);

    printf("\n%s================================================================================%s\n",
           paint(C_CYAN), paint(C_RESET));
    printf("  %sSMART BANK%s  %s|%s  Token Management System\n",
           paint(C_BOLD C_WHITE), paint(C_RESET), paint(C_DIM), paint(C_RESET));
    if (subtitle != NULL && subtitle[0] != '\0') {
        printf("  %s%s%s\n", paint(C_BOLD C_CYAN), subtitle, paint(C_RESET));
    }
    printf("  %s%s%s\n", paint(C_DIM), stamp, paint(C_RESET));
    printf("%s================================================================================%s\n\n",
           paint(C_CYAN), paint(C_RESET));
}

void uiSectionTitle(const char *title)
{
    printf("\n  %s%s%s\n", paint(C_BOLD C_CYAN), title, paint(C_RESET));
}

void uiMenuRow(const char *key, const char *label)
{
    printf("   %s%2s%s   %s\n", paint(C_BOLD C_CYAN), key, paint(C_RESET), label);
}

static void message(const char *color, const char *tag, const char *format, va_list args)
{
    printf("  %s[%s]%s ", paint(color), tag, paint(C_RESET));
    vprintf(format, args);
    printf("\n");
}

void uiSuccess(const char *format, ...)
{
    va_list args;
    va_start(args, format);
    message(C_GREEN, "OK", format, args);
    va_end(args);
}

void uiError(const char *format, ...)
{
    va_list args;
    va_start(args, format);
    message(C_RED, "ERROR", format, args);
    va_end(args);
}

void uiWarning(const char *format, ...)
{
    va_list args;
    va_start(args, format);
    message(C_YELLOW, "NOTE", format, args);
    va_end(args);
}

void uiInfo(const char *format, ...)
{
    va_list args;
    va_start(args, format);
    message(C_BLUE, "INFO", format, args);
    va_end(args);
}

void uiTokenLabel(int number, char *buffer, int size)
{
    if (size <= 0) {
        return;
    }
    snprintf(buffer, (size_t)size, "T-%03d", number);
}

void uiDuration(long seconds, char *buffer, int size)
{
    if (size <= 0) {
        return;
    }
    if (seconds < 0) {
        seconds = 0;
    }
    if (seconds < 60) {
        snprintf(buffer, (size_t)size, "%lds", seconds);
    } else if (seconds < 3600) {
        snprintf(buffer, (size_t)size, "%02ld:%02ld", seconds / 60, seconds % 60);
    } else {
        snprintf(buffer, (size_t)size, "%ld:%02ld:%02ld",
                 seconds / 3600, (seconds / 60) % 60, seconds % 60);
    }
}

void uiClock(time_t moment, char *buffer, int size)
{
    struct tm *info;
    if (size <= 0) {
        return;
    }
    info = localtime(&moment);
    if (info == NULL) {
        snprintf(buffer, (size_t)size, "unknown time");
        return;
    }
    strftime(buffer, (size_t)size, "%a %d %b %Y  %H:%M:%S", info);
}

int readInt(const char *prompt, int minimum, int maximum)
{
    char line[64];
    for (;;) {
        long value;
        char *end;

        printf("%s", prompt);
        readLine(line, (int)sizeof line);
        if (line[0] == '\0') {
            printf("  Please enter a number.\n");
            continue;
        }
        value = strtol(line, &end, 10);
        while (*end == ' ' || *end == '\t') {
            end++;
        }
        if (*end != '\0' || value < minimum || value > maximum) {
            printf("  Invalid input. Enter a number between %d and %d.\n",
                   minimum, maximum);
            continue;
        }
        return (int)value;
    }
}

int readYesNo(const char *prompt, int defaultYes)
{
    char line[16];
    for (;;) {
        printf("%s", prompt);
        readLine(line, (int)sizeof line);
        if (line[0] == '\0') {
            return defaultYes;
        }
        if (line[0] == 'y' || line[0] == 'Y') {
            return 1;
        }
        if (line[0] == 'n' || line[0] == 'N') {
            return 0;
        }
        printf("  Please answer y or n.\n");
    }
}

int sanitizeText(char *text)
{
    char *source = text;
    char *destination = text;
    int length;

    if (text == NULL) {
        return 0;
    }

    while (*source != '\0') {
        unsigned char character = (unsigned char)(*source++);
        if (character == '|' || character == '\t' ||
            character == '\r' || character == '\n') {
            character = ' ';
        }
        if (character < 32) {
            character = ' ';
        }
        *destination++ = (char)character;
    }
    *destination = '\0';

    while (*text == ' ') {
        memmove(text, text + 1, strlen(text + 1) + 1);
    }
    length = (int)strlen(text);
    while (length > 0 && text[length - 1] == ' ') {
        text[--length] = '\0';
    }
    return length;
}
