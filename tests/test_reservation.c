#include "reservation.h"
#include "storage.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static int g_passed = 0;
static int g_failed = 0;

#define EXPECT_TRUE(cond, msg)                                                 \
    do {                                                                       \
        if (cond) {                                                            \
            ++g_passed;                                                        \
        } else {                                                               \
            ++g_failed;                                                        \
            printf("  [FAIL] line %d: %s\n", __LINE__, (msg));                 \
        }                                                                      \
    } while (0)

#define EXPECT_EQ_INT(actual, expected, msg)                                   \
    do {                                                                       \
        int a_ = (actual);                                                     \
        int e_ = (expected);                                                   \
        if (a_ == e_) {                                                        \
            ++g_passed;                                                        \
        } else {                                                               \
            ++g_failed;                                                        \
            printf("  [FAIL] line %d: %s (expected %d, got %d)\n",             \
                   __LINE__, (msg), e_, a_);                                   \
        }                                                                      \
    } while (0)

#define EXPECT_NEAR(actual, expected, tol, msg)                                \
    do {                                                                       \
        double a_ = (actual);                                                  \
        double e_ = (expected);                                                \
        if (fabs(a_ - e_) <= (tol)) {                                          \
            ++g_passed;                                                        \
        } else {                                                               \
            ++g_failed;                                                        \
            printf("  [FAIL] line %d: %s (expected %.4f, got %.4f)\n",         \
                   __LINE__, (msg), e_, a_);                                   \
        }                                                                      \
    } while (0)

#define EXPECT_STREQ(actual, expected, msg)                                    \
    do {                                                                       \
        const char *a_ = (actual);                                             \
        const char *e_ = (expected);                                           \
        if (a_ != NULL && strcmp(a_, e_) == 0) {                               \
            ++g_passed;                                                        \
        } else {                                                               \
            ++g_failed;                                                        \
            printf("  [FAIL] line %d: %s (expected \"%s\", got \"%s\")\n",     \
                   __LINE__, (msg), e_, a_ ? a_ : "(null)");                   \
        }                                                                      \
    } while (0)

static void test_init_and_geometry(void) {
    Seat seats[TOTAL_SEATS];
    int i;
    CoachStats st;

    puts("Running test_init_and_geometry...");
    res_init_seats(seats, TOTAL_SEATS);

    for (i = 0; i < TOTAL_SEATS; ++i) {
        EXPECT_EQ_INT(seats[i].seatNo, i + 1, "seatNo sequential 1..40");
        EXPECT_EQ_INT(seats[i].isBooked, 0, "isBooked initialized to 0");
        EXPECT_EQ_INT(seats[i].age, 0, "age initialized to 0");
        EXPECT_STREQ(seats[i].passengerName, "", "passengerName empty");
    }

    EXPECT_EQ_INT(res_seat_row(1), 1, "seat 1 in row 1");
    EXPECT_EQ_INT(res_seat_row(4), 1, "seat 4 in row 1");
    EXPECT_EQ_INT(res_seat_row(5), 2, "seat 5 in row 2");
    EXPECT_EQ_INT(res_seat_row(40), 10, "seat 40 in row 10");
    EXPECT_EQ_INT(res_seat_row(0), 0, "seat 0 invalid row");
    EXPECT_EQ_INT(res_seat_row(41), 0, "seat 41 invalid row");

    EXPECT_EQ_INT((int)res_seat_position(1), (int)SEAT_WINDOW, "seat 1 window");
    EXPECT_EQ_INT((int)res_seat_position(2), (int)SEAT_AISLE, "seat 2 aisle");
    EXPECT_EQ_INT((int)res_seat_position(3), (int)SEAT_AISLE, "seat 3 aisle");
    EXPECT_EQ_INT((int)res_seat_position(4), (int)SEAT_WINDOW, "seat 4 window");
    EXPECT_EQ_INT((int)res_seat_position(37), (int)SEAT_WINDOW, "seat 37 window");
    EXPECT_EQ_INT((int)res_seat_position(40), (int)SEAT_WINDOW, "seat 40 window");

    res_compute_stats(seats, TOTAL_SEATS, &st);
    EXPECT_EQ_INT(st.bookedCount, 0, "initial booked 0");
    EXPECT_EQ_INT(st.availableCount, TOTAL_SEATS, "initial available 40");
    EXPECT_EQ_INT(st.windowAvailable, 20, "20 window seats free");
    EXPECT_EQ_INT(st.aisleAvailable, 20, "20 aisle seats free");
    EXPECT_EQ_INT(st.nextFreeSeat, 1, "next free seat is 1");
    EXPECT_NEAR(st.occupancyPct, 0.0, 1e-6, "0% occupancy");
}

static void test_booking_and_validation(void) {
    Seat seats[TOTAL_SEATS];
    ResStatus s;

    puts("Running test_booking_and_validation...");
    res_init_seats(seats, TOTAL_SEATS);

    /* Valid booking with extra whitespace normalized */
    s = res_book_seat(seats, TOTAL_SEATS, 7, "  Aarav   Sharma  ", 28);
    EXPECT_EQ_INT((int)s, (int)RES_OK, "book valid seat 7");
    EXPECT_EQ_INT(seats[6].isBooked, 1, "seat 7 marked booked");
    EXPECT_EQ_INT(seats[6].age, 28, "seat 7 age stored");
    EXPECT_STREQ(seats[6].passengerName, "Aarav Sharma", "name normalized");

    /* Reject double booking without mutating original passenger */
    s = res_book_seat(seats, TOTAL_SEATS, 7, "Intruder Name", 45);
    EXPECT_EQ_INT((int)s, (int)RES_ERR_SEAT_ALREADY_BOOKED, "reject double booking");
    EXPECT_STREQ(seats[6].passengerName, "Aarav Sharma", "original passenger kept");
    EXPECT_EQ_INT(seats[6].age, 28, "original age kept");

    /* Out-of-range seats */
    EXPECT_EQ_INT((int)res_book_seat(seats, TOTAL_SEATS, 0, "Test", 20),
                  (int)RES_ERR_INVALID_SEAT, "reject seat 0");
    EXPECT_EQ_INT((int)res_book_seat(seats, TOTAL_SEATS, -3, "Test", 20),
                  (int)RES_ERR_INVALID_SEAT, "reject negative seat");
    EXPECT_EQ_INT((int)res_book_seat(seats, TOTAL_SEATS, 41, "Test", 20),
                  (int)RES_ERR_INVALID_SEAT, "reject seat 41");

    /* Invalid names */
    EXPECT_EQ_INT((int)res_book_seat(seats, TOTAL_SEATS, 1, "", 20),
                  (int)RES_ERR_INVALID_NAME, "reject empty name");
    EXPECT_EQ_INT((int)res_book_seat(seats, TOTAL_SEATS, 1, "    \t ", 20),
                  (int)RES_ERR_INVALID_NAME, "reject whitespace name");
    EXPECT_EQ_INT((int)res_book_seat(seats, TOTAL_SEATS, 1,
                  "ThisNameIsDefinitelyFarTooLongForThirtyNineCharsBuffer", 20),
                  (int)RES_ERR_INVALID_NAME, "reject overlong name");
    EXPECT_EQ_INT((int)res_book_seat(seats, TOTAL_SEATS, 1, "Bad\nName", 20),
                  (int)RES_ERR_INVALID_NAME, "reject control char in name");

    /* Invalid ages & boundaries */
    EXPECT_EQ_INT((int)res_book_seat(seats, TOTAL_SEATS, 1, "Baby", 0),
                  (int)RES_ERR_INVALID_AGE, "reject age 0");
    EXPECT_EQ_INT((int)res_book_seat(seats, TOTAL_SEATS, 1, "Neg", -5),
                  (int)RES_ERR_INVALID_AGE, "reject negative age");
    EXPECT_EQ_INT((int)res_book_seat(seats, TOTAL_SEATS, 1, "Old", 121),
                  (int)RES_ERR_INVALID_AGE, "reject age 121");
    EXPECT_EQ_INT((int)res_book_seat(seats, TOTAL_SEATS, 1, "Infant", 1),
                  (int)RES_OK, "accept age 1 boundary");
    EXPECT_EQ_INT((int)res_book_seat(seats, TOTAL_SEATS, 40, "Centenarian", 120),
                  (int)RES_OK, "accept age 120 boundary");
}

static void test_auto_assign_and_full_coach(void) {
    Seat seats[TOTAL_SEATS];
    Seat snap;
    CoachStats st;
    int assigned = 0;
    int i;

    puts("Running test_auto_assign_and_full_coach...");
    res_init_seats(seats, TOTAL_SEATS);

    EXPECT_EQ_INT((int)res_auto_assign(seats, TOTAL_SEATS, "First", 22, &assigned),
                  (int)RES_OK, "auto-assign 1st seat");
    EXPECT_EQ_INT(assigned, 1, "assigned seat #1");

    EXPECT_EQ_INT((int)res_auto_assign(seats, TOTAL_SEATS, "Second", 25, &assigned),
                  (int)RES_OK, "auto-assign 2nd seat");
    EXPECT_EQ_INT(assigned, 2, "assigned seat #2");

    EXPECT_EQ_INT((int)res_auto_assign(seats, TOTAL_SEATS, "Third", 30, &assigned),
                  (int)RES_OK, "auto-assign 3rd seat");
    EXPECT_EQ_INT(assigned, 3, "assigned seat #3");

    /* Cancel seat 2 and confirm auto-assign reuses the gap */
    EXPECT_EQ_INT((int)res_cancel_seat(seats, TOTAL_SEATS, 2, &snap),
                  (int)RES_OK, "cancel seat #2");
    EXPECT_STREQ(snap.passengerName, "Second", "snapshot captured cancelled guest");
    EXPECT_EQ_INT(snap.age, 25, "snapshot captured age");
    EXPECT_EQ_INT(seats[1].isBooked, 0, "seat #2 cleared");

    EXPECT_EQ_INT((int)res_auto_assign(seats, TOTAL_SEATS, "GapFiller", 33, &assigned),
                  (int)RES_OK, "auto-assign fills gap");
    EXPECT_EQ_INT(assigned, 2, "gap filler received seat #2");

    /* Fill remaining seats to 100% */
    for (i = 4; i <= TOTAL_SEATS; ++i) {
        EXPECT_EQ_INT((int)res_auto_assign(seats, TOTAL_SEATS, "Guest", 20 + (i % 40), &assigned),
                      (int)RES_OK, "fill coach seat");
        EXPECT_EQ_INT(assigned, i, "sequential fill");
    }

    res_compute_stats(seats, TOTAL_SEATS, &st);
    EXPECT_EQ_INT(st.bookedCount, TOTAL_SEATS, "coach full count");
    EXPECT_EQ_INT(st.availableCount, 0, "zero seats left");
    EXPECT_EQ_INT(st.nextFreeSeat, 0, "no next free seat");
    EXPECT_NEAR(st.occupancyPct, 100.0, 1e-6, "100% occupancy");

    EXPECT_EQ_INT((int)res_auto_assign(seats, TOTAL_SEATS, "Latecomer", 28, &assigned),
                  (int)RES_ERR_COACH_FULL, "reject auto-assign when full");
}

static void test_cancellation_edge_cases(void) {
    Seat seats[TOTAL_SEATS];

    puts("Running test_cancellation_edge_cases...");
    res_init_seats(seats, TOTAL_SEATS);

    EXPECT_EQ_INT((int)res_cancel_seat(seats, TOTAL_SEATS, 5, NULL),
                  (int)RES_ERR_SEAT_NOT_BOOKED, "reject cancelling empty seat");
    EXPECT_EQ_INT((int)res_cancel_seat(seats, TOTAL_SEATS, 0, NULL),
                  (int)RES_ERR_INVALID_SEAT, "reject cancel seat 0");
    EXPECT_EQ_INT((int)res_cancel_seat(seats, TOTAL_SEATS, 41, NULL),
                  (int)RES_ERR_INVALID_SEAT, "reject cancel seat 41");

    (void)res_book_seat(seats, TOTAL_SEATS, 5, "Meera Nair", 62);
    EXPECT_EQ_INT((int)res_cancel_seat(seats, TOTAL_SEATS, 5, NULL),
                  (int)RES_OK, "cancel booked seat");
    EXPECT_EQ_INT((int)res_cancel_seat(seats, TOTAL_SEATS, 5, NULL),
                  (int)RES_ERR_SEAT_NOT_BOOKED, "reject double cancel");
}

static void test_search_and_stats(void) {
    Seat seats[TOTAL_SEATS];
    int matches[TOTAL_SEATS];
    int count = 0;
    CoachStats st;

    puts("Running test_search_and_stats...");
    res_init_seats(seats, TOTAL_SEATS);
    res_load_demo_data(seats, TOTAL_SEATS);

    res_compute_stats(seats, TOTAL_SEATS, &st);
    EXPECT_EQ_INT(st.bookedCount, 14, "demo loads 14 bookings");
    EXPECT_NEAR(st.occupancyPct, 35.0, 1e-6, "demo occupancy 35.0%");
    EXPECT_EQ_INT(st.childCount, 2, "demo has 2 children");
    EXPECT_EQ_INT(st.seniorCount, 2, "demo has 2 seniors");
    EXPECT_EQ_INT(st.adultCount, 10, "demo has 10 adults");
    EXPECT_EQ_INT(st.nextFreeSeat, 3, "demo next free seat is 3");

    /* Case-insensitive partial match */
    EXPECT_EQ_INT((int)res_search_by_name(seats, TOTAL_SEATS, "sharma",
                                          matches, TOTAL_SEATS, &count),
                  (int)RES_OK, "search sharma succeeds");
    EXPECT_EQ_INT(count, 1, "one sharma match");
    EXPECT_EQ_INT(seats[matches[0]].seatNo, 1, "sharma in seat 1");

    /* Multiple matches for "an" */
    EXPECT_EQ_INT((int)res_search_by_name(seats, TOTAL_SEATS, "AN",
                                          matches, TOTAL_SEATS, &count),
                  (int)RES_OK, "search AN succeeds");
    EXPECT_TRUE(count >= 3, "multiple partial matches found");

    /* Zero matches */
    EXPECT_EQ_INT((int)res_search_by_name(seats, TOTAL_SEATS, "ZzzNoSuchPerson",
                                          matches, TOTAL_SEATS, &count),
                  (int)RES_OK, "search nonexistent succeeds");
    EXPECT_EQ_INT(count, 0, "zero matches for nonexistent");

    /* Empty query rejected */
    EXPECT_EQ_INT((int)res_search_by_name(seats, TOTAL_SEATS, "   ",
                                          matches, TOTAL_SEATS, &count),
                  (int)RES_ERR_EMPTY_QUERY, "reject empty search query");
}

static void test_storage_roundtrip_and_corrupt(void) {
    const char *tmpCsv = "test_tmp_bookings.csv";
    const char *badCsv = "test_bad_bookings.csv";
    Seat src[TOTAL_SEATS];
    Seat dst[TOTAL_SEATS];
    int loaded = 0;
    int i;
    FILE *fp;

    puts("Running test_storage_roundtrip_and_corrupt...");
    res_load_demo_data(src, TOTAL_SEATS);
    EXPECT_EQ_INT((int)storage_save_csv(src, TOTAL_SEATS, tmpCsv),
                  (int)RES_OK, "save demo CSV");

    res_init_seats(dst, TOTAL_SEATS);
    EXPECT_EQ_INT((int)storage_load_csv(dst, TOTAL_SEATS, tmpCsv, &loaded),
                  (int)RES_OK, "load saved CSV");
    EXPECT_EQ_INT(loaded, 14, "loaded 14 records");

    for (i = 0; i < TOTAL_SEATS; ++i) {
        EXPECT_EQ_INT(dst[i].seatNo, src[i].seatNo, "roundtrip seatNo");
        EXPECT_EQ_INT(dst[i].isBooked, src[i].isBooked, "roundtrip isBooked");
        EXPECT_EQ_INT(dst[i].age, src[i].age, "roundtrip age");
        EXPECT_STREQ(dst[i].passengerName, src[i].passengerName, "roundtrip name");
    }

    /* Duplicate seat in corrupt CSV must fail atomically without overwriting dst */
    fp = fopen(badCsv, "w");
    EXPECT_TRUE(fp != NULL, "create corrupt test csv");
    if (fp != NULL) {
        fputs("seatNo,age,passengerName\n1,25,Alice\n1,30,Duplicate\n", fp);
        (void)fclose(fp);
    }

    EXPECT_EQ_INT((int)storage_load_csv(dst, TOTAL_SEATS, badCsv, &loaded),
                  (int)RES_ERR_IO, "reject corrupt CSV with duplicate seat");
    EXPECT_EQ_INT(dst[0].isBooked, 1, "existing state preserved on load failure");
    EXPECT_STREQ(dst[0].passengerName, "Aarav Sharma", "original guest untouched");

    (void)remove(tmpCsv);
    (void)remove(badCsv);
}

int main(void) {
    puts("=== VeloTransit Unit Test Suite ===\n");
    test_init_and_geometry();
    test_booking_and_validation();
    test_auto_assign_and_full_coach();
    test_cancellation_edge_cases();
    test_search_and_stats();
    test_storage_roundtrip_and_corrupt();

    printf("\nSummary: %d passed, %d failed\n", g_passed, g_failed);
    return (g_failed == 0) ? 0 : 1;
}
