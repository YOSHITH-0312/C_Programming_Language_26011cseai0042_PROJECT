#ifndef RESERVATION_H
#define RESERVATION_H

#include <stddef.h>

#define TOTAL_SEATS      40
#define SEATS_PER_ROW    4
#define TOTAL_ROWS       (TOTAL_SEATS / SEATS_PER_ROW)
#define MAX_NAME_LEN     40
#define MIN_AGE          1
#define MAX_AGE          120
#define COACH_CODE       "A1"
#define COACH_LABEL      "AC Chair Car / Express Coach (2x2)"
#define DEFAULT_DATA_FILE "bookings.csv"

/**
 * Required Seat record representing a single coach seat.
 */
typedef struct {
    int  seatNo;
    char passengerName[MAX_NAME_LEN];
    int  age;
    int  isBooked; /* 1 = booked, 0 = available */
} Seat;

/**
 * Seat placement within a 2x2 coach row.
 */
typedef enum {
    SEAT_WINDOW = 0,
    SEAT_AISLE  = 1
} SeatPosition;

/**
 * Status codes returned by all core reservation operations.
 */
typedef enum {
    RES_OK = 0,
    RES_ERR_NULL_ARG,
    RES_ERR_INVALID_SEAT,
    RES_ERR_SEAT_ALREADY_BOOKED,
    RES_ERR_SEAT_NOT_BOOKED,
    RES_ERR_COACH_FULL,
    RES_ERR_INVALID_NAME,
    RES_ERR_INVALID_AGE,
    RES_ERR_EMPTY_QUERY,
    RES_ERR_IO
} ResStatus;

/**
 * Aggregated coach occupancy and demographic statistics.
 */
typedef struct {
    int    totalSeats;
    int    bookedCount;
    int    availableCount;
    double occupancyPct;
    int    windowAvailable;
    int    aisleAvailable;
    int    nextFreeSeat;      /* 0 if coach is full */
    int    childCount;        /* age 1..17  */
    int    adultCount;        /* age 18..59 */
    int    seniorCount;       /* age 60..120 */
    double averageAge;        /* 0.0 if no passengers */
    int    rowBooked[TOTAL_ROWS];
} CoachStats;

/**
 * Initializes all seats in the coach as available (isBooked = 0).
 */
void res_init_seats(Seat seats[], int count);

/**
 * Returns 1 if seatNo is within [1, count], otherwise 0.
 */
int res_is_valid_seat_no(int seatNo, int count);

/**
 * Returns the row number (1..TOTAL_ROWS) for a 1-based seat number, or 0 if invalid.
 */
int res_seat_row(int seatNo);

/**
 * Returns SEAT_WINDOW or SEAT_AISLE for a 1-based seat number in a 2x2 layout.
 */
SeatPosition res_seat_position(int seatNo);

/**
 * Returns a human-readable label for a seat position ("Window" / "Aisle").
 */
const char *res_position_label(SeatPosition pos);

/**
 * Returns a human-readable demographic category ("Child", "Adult", "Senior").
 */
const char *res_age_category(int age);

/**
 * Returns the 1-based seat number of the first available seat, or 0 if full.
 */
int res_find_first_available(const Seat seats[], int count);

/**
 * Books a specific available seat after validating seat number, name, and age.
 */
ResStatus res_book_seat(Seat seats[], int count, int seatNo,
                        const char *passengerName, int age);

/**
 * Auto-assigns the lowest-numbered available seat and stores it in *assignedSeatNo.
 */
ResStatus res_auto_assign(Seat seats[], int count,
                          const char *passengerName, int age,
                          int *assignedSeatNo);

/**
 * Cancels a booked seat. If snapshotOut is non-NULL, copies the previous Seat
 * data into *snapshotOut before clearing the seat.
 */
ResStatus res_cancel_seat(Seat seats[], int count, int seatNo,
                          Seat *snapshotOut);

/**
 * Finds all booked seats whose passengerName contains query (case-insensitive).
 * Writes matching 0-based indices into outIndices (up to maxResults).
 * Stores the total match count in *matchCountOut.
 */
ResStatus res_search_by_name(const Seat seats[], int count,
                             const char *query,
                             int outIndices[], int maxResults,
                             int *matchCountOut);

/**
 * Computes occupancy, seat-type availability, row breakdown, and age stats.
 */
void res_compute_stats(const Seat seats[], int count, CoachStats *statsOut);

/**
 * Loads deterministic sample bookings for demo/preview mode.
 * Assumes seats has at least TOTAL_SEATS elements.
 */
void res_load_demo_data(Seat seats[], int count);

/**
 * Trims leading/trailing ASCII whitespace and validates passenger name.
 * Writes normalized name into outBuf (size outSize) on success.
 */
ResStatus res_normalize_name(const char *raw, char *outBuf, size_t outSize);

/**
 * Returns a concise human-readable message describing a ResStatus value.
 */
const char *res_status_message(ResStatus status);

/**
 * Generates a deterministic booking reference (PNR) code for a booked seat.
 */
void res_format_pnr(const Seat *seat, char *outBuf, size_t outSize);

#endif /* RESERVATION_H */
