#include "storage.h"

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

static int parse_strict_int(const char *str, int *valueOut) {
    char *endPtr = NULL;
    long val;

    if (str == NULL || valueOut == NULL || *str == '\0') {
        return 0;
    }
    if (*str == '+' || *str == '-' || isspace((unsigned char)*str)) {
        return 0;
    }

    errno = 0;
    val = strtol(str, &endPtr, 10);
    if (errno == ERANGE || endPtr == str || *endPtr != '\0') {
        return 0;
    }
    if (val < INT_MIN || val > INT_MAX) {
        return 0;
    }

    *valueOut = (int)val;
    return 1;
}

static void strip_newline(char *line) {
    size_t len = strlen(line);
    while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r')) {
        line[--len] = '\0';
    }
}

static int replace_file_safe(const char *tmpPath, const char *targetPath) {
#ifdef _WIN32
    return (MoveFileExA(tmpPath, targetPath,
                        MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0);
#else
    return (rename(tmpPath, targetPath) == 0);
#endif
}

ResStatus storage_save_csv(const Seat seats[], int count, const char *path) {
    char tmpPath[512];
    FILE *fp;
    int i;
    int written;

    if (seats == NULL || path == NULL || count <= 0 || path[0] == '\0') {
        return RES_ERR_NULL_ARG;
    }

    written = snprintf(tmpPath, sizeof(tmpPath), "%s.tmp", path);
    if (written < 0 || (size_t)written >= sizeof(tmpPath)) {
        return RES_ERR_IO;
    }

    fp = fopen(tmpPath, "w");
    if (fp == NULL) {
        return RES_ERR_IO;
    }

    if (fprintf(fp, "seatNo,age,passengerName\n") < 0) {
        (void)fclose(fp);
        (void)remove(tmpPath);
        return RES_ERR_IO;
    }

    for (i = 0; i < count; ++i) {
        if (seats[i].isBooked != 0) {
            if (fprintf(fp, "%d,%d,%s\n",
                        seats[i].seatNo,
                        seats[i].age,
                        seats[i].passengerName) < 0) {
                (void)fclose(fp);
                (void)remove(tmpPath);
                return RES_ERR_IO;
            }
        }
    }

    if (fflush(fp) != 0 || ferror(fp) != 0) {
        (void)fclose(fp);
        (void)remove(tmpPath);
        return RES_ERR_IO;
    }

    if (fclose(fp) != 0) {
        (void)remove(tmpPath);
        return RES_ERR_IO;
    }

    if (!replace_file_safe(tmpPath, path)) {
        (void)remove(tmpPath);
        return RES_ERR_IO;
    }

    return RES_OK;
}

ResStatus storage_load_csv(Seat seats[], int count, const char *path,
                           int *loadedCountOut) {
    FILE *fp;
    Seat *staging;
    char line[256];
    int lineNo = 0;
    int loaded = 0;

    if (seats == NULL || path == NULL || count <= 0 || path[0] == '\0') {
        return RES_ERR_NULL_ARG;
    }

    fp = fopen(path, "r");
    if (fp == NULL) {
        return RES_ERR_IO;
    }

    staging = (Seat *)malloc((size_t)count * sizeof(Seat));
    if (staging == NULL) {
        (void)fclose(fp);
        return RES_ERR_IO;
    }
    res_init_seats(staging, count);

    while (fgets(line, sizeof(line), fp) != NULL) {
        char *firstComma;
        char *secondComma;
        char *namePart;
        int seatNo = 0;
        int age = 0;
        ResStatus status;

        /* Reject lines truncated across the buffer boundary */
        if (strchr(line, '\n') == NULL && !feof(fp)) {
            free(staging);
            (void)fclose(fp);
            return RES_ERR_IO;
        }

        strip_newline(line);
        ++lineNo;

        if (line[0] == '\0') {
            continue;
        }
        if (lineNo == 1 && strcmp(line, "seatNo,age,passengerName") == 0) {
            continue;
        }

        firstComma = strchr(line, ',');
        if (firstComma == NULL) {
            free(staging);
            (void)fclose(fp);
            return RES_ERR_IO;
        }
        *firstComma = '\0';

        secondComma = strchr(firstComma + 1, ',');
        if (secondComma == NULL) {
            free(staging);
            (void)fclose(fp);
            return RES_ERR_IO;
        }
        *secondComma = '\0';

        namePart = secondComma + 1;

        if (!parse_strict_int(line, &seatNo) ||
            !parse_strict_int(firstComma + 1, &age)) {
            free(staging);
            (void)fclose(fp);
            return RES_ERR_IO;
        }

        status = res_book_seat(staging, count, seatNo, namePart, age);
        if (status != RES_OK) {
            free(staging);
            (void)fclose(fp);
            return RES_ERR_IO;
        }

        ++loaded;
    }

    if (ferror(fp) != 0) {
        free(staging);
        (void)fclose(fp);
        return RES_ERR_IO;
    }

    (void)fclose(fp);
    memcpy(seats, staging, (size_t)count * sizeof(Seat));
    free(staging);

    if (loadedCountOut != NULL) {
        *loadedCountOut = loaded;
    }
    return RES_OK;
}
