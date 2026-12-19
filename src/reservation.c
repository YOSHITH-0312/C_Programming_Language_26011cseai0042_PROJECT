#include "reservation.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

static int contains_case_insensitive(const char *haystack, const char *needle) {
    size_t i;
    size_t j;

    if (haystack == NULL || needle == NULL || needle[0] == '\0') {
        return 0;
    }

    for (i = 0; haystack[i] != '\0'; ++i) {
        for (j = 0; needle[j] != '\0'; ++j) {
            unsigned char hc = (unsigned char)haystack[i + j];
            unsigned char nc = (unsigned char)needle[j];
            if (hc == '\0' || tolower(hc) != tolower(nc)) {
                break;
            }
        }
        if (needle[j] == '\0') {
            return 1;
        }
    }
    return 0;
}

static void clear_single_seat(Seat *seat, int seatNo) {
    seat->seatNo = seatNo;
    seat->passengerName[0] = '\0';
    seat->age = 0;
    seat->isBooked = 0;
}

void res_init_seats(Seat seats[], int count) {
    int i;

    if (seats == NULL || count <= 0) {
        return;
    }

    for (i = 0; i < count; ++i) {
        clear_single_seat(&seats[i], i + 1);
    }
}

int res_is_valid_seat_no(int seatNo, int count) {
    return (count > 0 && seatNo >= 1 && seatNo <= count);
}

int res_seat_row(int seatNo) {
    if (seatNo < 1 || seatNo > TOTAL_SEATS) {
        return 0;
    }
    return ((seatNo - 1) / SEATS_PER_ROW) + 1;
}

SeatPosition res_seat_position(int seatNo) {
    int col;

    if (seatNo < 1) {
        return SEAT_WINDOW;
    }
    col = (seatNo - 1) % SEATS_PER_ROW;
    /* In a 2x2 coach row: columns 0 & 3 are Window, columns 1 & 2 are Aisle */
    return (col == 0 || col == (SEATS_PER_ROW - 1)) ? SEAT_WINDOW : SEAT_AISLE;
}

const char *res_position_label(SeatPosition pos) {
    return (pos == SEAT_WINDOW) ? "Window" : "Aisle";
}

const char *res_age_category(int age) {
    if (age < 18) {
        return "Child";
    }
    if (age >= 60) {
        return "Senior";
    }
    return "Adult";
}

ResStatus res_normalize_name(const char *raw, char *outBuf, size_t outSize) {
    size_t start = 0;
    size_t end;
    size_t len;
    size_t i;
    int prevSpace = 0;
    size_t dst = 0;

    if (raw == NULL || outBuf == NULL || outSize < 2) {
        return RES_ERR_NULL_ARG;
    }

    while (raw[start] != '\0' && isspace((unsigned char)raw[start])) {
        ++start;
    }

    end = strlen(raw);
    while (end > start && isspace((unsigned char)raw[end - 1])) {
        --end;
    }

    len = end - start;
    if (len == 0) {
        return RES_ERR_INVALID_NAME;
    }

    /* Collapse internal consecutive whitespace into single spaces and validate chars */
    for (i = start; i < end; ++i) {
        unsigned char c = (unsigned char)raw[i];
        if (iscntrl(c)) {
            return RES_ERR_INVALID_NAME;
        }
        if (isspace(c)) {
            if (!prevSpace) {
                if (dst + 1 >= outSize) {
                    return RES_ERR_INVALID_NAME;
                }
                outBuf[dst++] = ' ';
                prevSpace = 1;
            }
        } else {
            if (dst + 1 >= outSize) {
                return RES_ERR_INVALID_NAME;
            }
            outBuf[dst++] = (char)c;
            prevSpace = 0;
        }
    }

    outBuf[dst] = '\0';
    return (dst > 0) ? RES_OK : RES_ERR_INVALID_NAME;
}

int res_find_first_available(const Seat seats[], int count) {
    int i;

    if (seats == NULL || count <= 0) {
        return 0;
    }

    for (i = 0; i < count; ++i) {
        if (seats[i].isBooked == 0) {
            return seats[i].seatNo;
        }
    }
    return 0;
}

ResStatus res_book_seat(Seat seats[], int count, int seatNo,
                        const char *passengerName, int age) {
    char cleanName[MAX_NAME_LEN];
    ResStatus status;
    Seat *target;

    if (seats == NULL || passengerName == NULL) {
        return RES_ERR_NULL_ARG;
    }
    if (!res_is_valid_seat_no(seatNo, count)) {
        return RES_ERR_INVALID_SEAT;
    }

    target = &seats[seatNo - 1];
    if (target->isBooked != 0) {
        return RES_ERR_SEAT_ALREADY_BOOKED;
    }

    status = res_normalize_name(passengerName, cleanName, sizeof(cleanName));
    if (status != RES_OK) {
        return RES_ERR_INVALID_NAME;
    }

    if (age < MIN_AGE || age > MAX_AGE) {
        return RES_ERR_INVALID_AGE;
    }

    target->seatNo = seatNo;
    memcpy(target->passengerName, cleanName, strlen(cleanName) + 1);
    target->age = age;
    target->isBooked = 1;

    return RES_OK;
}

ResStatus res_auto_assign(Seat seats[], int count,
                          const char *passengerName, int age,
                          int *assignedSeatNo) {
    int firstFree;
    ResStatus status;

    if (seats == NULL || passengerName == NULL) {
        return RES_ERR_NULL_ARG;
    }

    firstFree = res_find_first_available(seats, count);
    if (firstFree == 0) {
        return RES_ERR_COACH_FULL;
    }

    status = res_book_seat(seats, count, firstFree, passengerName, age);
    if (status == RES_OK && assignedSeatNo != NULL) {
        *assignedSeatNo = firstFree;
    }
    return status;
}

ResStatus res_cancel_seat(Seat seats[], int count, int seatNo,
                          Seat *snapshotOut) {
    Seat *target;

    if (seats == NULL) {
        return RES_ERR_NULL_ARG;
    }
    if (!res_is_valid_seat_no(seatNo, count)) {
        return RES_ERR_INVALID_SEAT;
    }

    target = &seats[seatNo - 1];
    if (target->isBooked == 0) {
        return RES_ERR_SEAT_NOT_BOOKED;
    }

    if (snapshotOut != NULL) {
        *snapshotOut = *target;
    }

    clear_single_seat(target, seatNo);
    return RES_OK;
}

ResStatus res_search_by_name(const Seat seats[], int count,
                             const char *query,
                             int outIndices[], int maxResults,
                             int *matchCountOut) {
    char cleanQuery[MAX_NAME_LEN];
    int totalMatches = 0;
    int i;

    if (seats == NULL || query == NULL || matchCountOut == NULL) {
        return RES_ERR_NULL_ARG;
    }

    *matchCountOut = 0;
    if (count <= 0) {
        return RES_OK;
    }

    if (res_normalize_name(query, cleanQuery, sizeof(cleanQuery)) != RES_OK) {
        return RES_ERR_EMPTY_QUERY;
    }

    for (i = 0; i < count; ++i) {
        if (seats[i].isBooked != 0 &&
            contains_case_insensitive(seats[i].passengerName, cleanQuery)) {
            if (outIndices != NULL && totalMatches < maxResults) {
                outIndices[totalMatches] = i;
            }
            ++totalMatches;
        }
    }

    *matchCountOut = totalMatches;
    return RES_OK;
}

void res_compute_stats(const Seat seats[], int count, CoachStats *statsOut) {
    int i;
    int ageSum = 0;

    if (statsOut == NULL) {
        return;
    }

    memset(statsOut, 0, sizeof(*statsOut));
    if (seats == NULL || count <= 0) {
        return;
    }

    statsOut->totalSeats = count;

    for (i = 0; i < count; ++i) {
        int row = res_seat_row(seats[i].seatNo);
        if (seats[i].isBooked != 0) {
            ++statsOut->bookedCount;
            ageSum += seats[i].age;
            if (seats[i].age < 18) {
                ++statsOut->childCount;
            } else if (seats[i].age >= 60) {
                ++statsOut->seniorCount;
            } else {
                ++statsOut->adultCount;
            }
            if (row >= 1 && row <= TOTAL_ROWS) {
                ++statsOut->rowBooked[row - 1];
            }
        } else {
            if (statsOut->nextFreeSeat == 0) {
                statsOut->nextFreeSeat = seats[i].seatNo;
            }
            if (res_seat_position(seats[i].seatNo) == SEAT_WINDOW) {
                ++statsOut->windowAvailable;
            } else {
                ++statsOut->aisleAvailable;
            }
        }
    }

    statsOut->availableCount = statsOut->totalSeats - statsOut->bookedCount;
    statsOut->occupancyPct =
        ((double)statsOut->bookedCount * 100.0) / (double)statsOut->totalSeats;
    if (statsOut->bookedCount > 0) {
        statsOut->averageAge = (double)ageSum / (double)statsOut->bookedCount;
    }
}

void res_load_demo_data(Seat seats[], int count) {
    static const struct {
        int seatNo;
        const char *name;
        int age;
    } demoPassengers[] = {
        {  1, "Aarav Sharma",       28 },
        {  2, "Ananya Iyer",        24 },
        {  4, "Rohan Mehta",        35 },
        {  5, "Meera Nair",         62 },
        {  8, "Kabir Verma",        12 },
        { 11, "Priya Deshmukh",     31 },
        { 12, "Siddharth Rao",      41 },
        { 14, "Diya Kulkarni",      19 },
        { 17, "Vikramaditya Joshi", 67 },
        { 20, "Neha Chatterjee",    29 },
        { 23, "Arjun Reddy",        38 },
        { 25, "Ishita Banerjee",    15 },
        { 30, "Karan Malhotra",     45 },
        { 36, "Sanya Kapoor",       26 }
    };
    size_t n = sizeof(demoPassengers) / sizeof(demoPassengers[0]);
    size_t i;

    if (seats == NULL || count <= 0) {
        return;
    }

    res_init_seats(seats, count);
    for (i = 0; i < n; ++i) {
        if (demoPassengers[i].seatNo <= count) {
            (void)res_book_seat(seats, count,
                                demoPassengers[i].seatNo,
                                demoPassengers[i].name,
                                demoPassengers[i].age);
        }
    }
}

const char *res_status_message(ResStatus status) {
    switch (status) {
        case RES_OK:
            return "Operation completed successfully.";
        case RES_ERR_NULL_ARG:
            return "Internal error: unexpected NULL argument.";
        case RES_ERR_INVALID_SEAT:
            return "Invalid seat number. Please choose a seat between 1 and 40.";
        case RES_ERR_SEAT_ALREADY_BOOKED:
            return "That seat is already booked. Please select an available seat.";
        case RES_ERR_SEAT_NOT_BOOKED:
            return "That seat is currently empty and cannot be cancelled.";
        case RES_ERR_COACH_FULL:
            return "Coach is completely full. No seats are available.";
        case RES_ERR_INVALID_NAME:
            return "Invalid passenger name (must be 1-39 printable characters).";
        case RES_ERR_INVALID_AGE:
            return "Invalid age. Please enter an age between 1 and 120.";
        case RES_ERR_EMPTY_QUERY:
            return "Search query cannot be empty.";
        case RES_ERR_IO:
            return "File I/O error while reading or writing booking data.";
        default:
            return "Unknown error.";
    }
}

void res_format_pnr(const Seat *seat, char *outBuf, size_t outSize) {
    unsigned int hash = 2166136261u;
    const unsigned char *p;

    if (seat == NULL || outBuf == NULL || outSize == 0) {
        return;
    }

    /* FNV-1a deterministic reference checksum so the same booking yields a stable PNR */
    hash ^= (unsigned int)seat->seatNo;
    hash *= 16777619u;
    hash ^= (unsigned int)seat->age;
    hash *= 16777619u;

    for (p = (const unsigned char *)seat->passengerName; *p != '\0'; ++p) {
        hash ^= (unsigned int)(*p);
        hash *= 16777619u;
    }

    (void)snprintf(outBuf, outSize, "VT-%s-%02d-%04u",
                   COACH_CODE, seat->seatNo, hash % 10000u);
}
