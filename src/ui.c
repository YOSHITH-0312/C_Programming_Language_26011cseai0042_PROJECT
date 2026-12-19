#include "ui.h"

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <io.h>
#include <windows.h>
#else
#include <unistd.h>
#endif

#define BOX_INNER_W 62

/* ANSI escape helpers */
#define C_RESET    "\x1b[0m"
#define C_BOLD     "\x1b[1m"
#define C_DIM      "\x1b[2m"
#define C_CYAN     "\x1b[36m"
#define C_BCYAN    "\x1b[96m"
#define C_GREEN    "\x1b[32m"
#define C_BGREEN   "\x1b[92m"
#define C_RED      "\x1b[31m"
#define C_BRED     "\x1b[91m"
#define C_YELLOW   "\x1b[33m"
#define C_BYELLOW  "\x1b[93m"
#define C_WHITE    "\x1b[97m"
#define C_GRAY     "\x1b[90m"
#define C_BLUE     "\x1b[94m"
#define C_MAGENTA  "\x1b[95m"

static int stdout_is_tty(void) {
#ifdef _WIN32
    return _isatty(_fileno(stdout));
#else
    return isatty(STDOUT_FILENO);
#endif
}

static void enable_windows_console(int wantColor, int wantUnicode) {
#ifdef _WIN32
    if (wantUnicode) {
        (void)SetConsoleOutputCP(CP_UTF8);
        (void)SetConsoleCP(CP_UTF8);
    }
    if (wantColor) {
        HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
        if (hOut != INVALID_HANDLE_VALUE) {
            DWORD mode = 0;
            if (GetConsoleMode(hOut, &mode)) {
                mode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
                (void)SetConsoleMode(hOut, mode);
            }
        }
    }
#else
    (void)wantColor;
    (void)wantUnicode;
#endif
}

static const char *col(const UiConfig *cfg, const char *code) {
    return (cfg != NULL && cfg->useColor) ? code : "";
}

static void print_repeat(const char *s, int n) {
    int i;
    for (i = 0; i < n; ++i) {
        fputs(s, stdout);
    }
}

/* Box glyph accessors */
static const char *g_tl(const UiConfig *c)  { return c->useUnicode ? "\xe2\x95\xad" : "+"; } /* ╭ */
static const char *g_tr(const UiConfig *c)  { return c->useUnicode ? "\xe2\x95\xae" : "+"; } /* ╮ */
static const char *g_bl(const UiConfig *c)  { return c->useUnicode ? "\xe2\x95\xb0" : "+"; } /* ╰ */
static const char *g_br(const UiConfig *c)  { return c->useUnicode ? "\xe2\x95\xaf" : "+"; } /* ╯ */
static const char *g_h(const UiConfig *c)   { return c->useUnicode ? "\xe2\x94\x80" : "-"; } /* ─ */
static const char *g_v(const UiConfig *c)   { return c->useUnicode ? "\xe2\x94\x82" : "|"; } /* │ */
static const char *g_ml(const UiConfig *c)  { return c->useUnicode ? "\xe2\x94\x9c" : "+"; } /* ├ */
static const char *g_mr(const UiConfig *c)  { return c->useUnicode ? "\xe2\x94\xa4" : "+"; } /* ┤ */
static const char *g_dtl(const UiConfig *c) { return c->useUnicode ? "\xe2\x95\x94" : "+"; } /* ╔ */
static const char *g_dtr(const UiConfig *c) { return c->useUnicode ? "\xe2\x95\x97" : "+"; } /* ╗ */
static const char *g_dbl(const UiConfig *c) { return c->useUnicode ? "\xe2\x95\x9a" : "+"; } /* ╚ */
static const char *g_dbr(const UiConfig *c) { return c->useUnicode ? "\xe2\x95\x9d" : "+"; } /* ╝ */
static const char *g_dh(const UiConfig *c)  { return c->useUnicode ? "\xe2\x95\x90" : "="; } /* ═ */
static const char *g_dv(const UiConfig *c)  { return c->useUnicode ? "\xe2\x95\x91" : "|"; } /* ║ */
static const char *g_dml(const UiConfig *c) { return c->useUnicode ? "\xe2\x95\xa0" : "+"; } /* ╠ */
static const char *g_dmr(const UiConfig *c) { return c->useUnicode ? "\xe2\x95\xa3" : "+"; } /* ╣ */
static const char *g_full(const UiConfig *c){ return c->useUnicode ? "\xe2\x96\x88" : "#"; } /* █ */
static const char *g_emp(const UiConfig *c) { return c->useUnicode ? "\xe2\x96\x91" : "."; } /* ░ */

static void print_box_border(const UiConfig *cfg,
                             const char *left, const char *fill, const char *right,
                             const char *tint) {
    printf("%s%s", col(cfg, tint), left);
    print_repeat(fill, BOX_INNER_W);
    printf("%s%s\n", right, col(cfg, C_RESET));
}

static void print_padded_plain_row(const UiConfig *cfg,
                                   const char *vbar, const char *borderTint,
                                   const char *text, const char *textTint) {
    int len = (int)strlen(text);
    int pad = BOX_INNER_W - len;
    if (pad < 0) {
        pad = 0;
    }
    printf("%s%s%s%s%.*s%s",
           col(cfg, borderTint), vbar, col(cfg, C_RESET),
           col(cfg, textTint), BOX_INNER_W, text, col(cfg, C_RESET));
    print_repeat(" ", pad);
    printf("%s%s%s\n", col(cfg, borderTint), vbar, col(cfg, C_RESET));
}

static void print_centered_row(const UiConfig *cfg,
                               const char *vbar, const char *borderTint,
                               const char *text, const char *textTint) {
    int len = (int)strlen(text);
    int leftPad = (BOX_INNER_W - len) / 2;
    int rightPad = BOX_INNER_W - len - leftPad;
    if (leftPad < 0)  { leftPad = 0; }
    if (rightPad < 0) { rightPad = 0; }
    printf("%s%s%s", col(cfg, borderTint), vbar, col(cfg, C_RESET));
    print_repeat(" ", leftPad);
    printf("%s%.*s%s", col(cfg, textTint), BOX_INNER_W, text, col(cfg, C_RESET));
    print_repeat(" ", rightPad);
    printf("%s%s%s\n", col(cfg, borderTint), vbar, col(cfg, C_RESET));
}

static void print_bar(const UiConfig *cfg, int filled, int width,
                      const char *fillTint, const char *emptyTint) {
    int i;
    if (filled < 0)     { filled = 0; }
    if (filled > width) { filled = width; }
    fputs(col(cfg, fillTint), stdout);
    for (i = 0; i < filled; ++i) {
        fputs(g_full(cfg), stdout);
    }
    fputs(col(cfg, emptyTint), stdout);
    for (i = filled; i < width; ++i) {
        fputs(g_emp(cfg), stdout);
    }
    fputs(col(cfg, C_RESET), stdout);
}

static const char *occupancy_tint(double pct) {
    if (pct >= 80.0) { return C_BRED; }
    if (pct >= 45.0) { return C_BYELLOW; }
    return C_BGREEN;
}

void ui_init(UiConfig *cfg, int forceNoColor, int forceAscii) {
    int isTty;
    const char *envNoColor;

    if (cfg == NULL) {
        return;
    }

    isTty = stdout_is_tty();
    envNoColor = getenv("NO_COLOR");

    cfg->useColor = (!forceNoColor && isTty && envNoColor == NULL) ? 1 : 0;
    cfg->useUnicode = (!forceAscii) ? 1 : 0;

    enable_windows_console(cfg->useColor, cfg->useUnicode);
}

void ui_print_banner(const UiConfig *cfg, int demoLoaded) {
    printf("\n");
    print_box_border(cfg, g_dtl(cfg), g_dh(cfg), g_dtr(cfg), C_BCYAN);
    print_centered_row(cfg, g_dv(cfg), C_BCYAN,
                       "VELOTRANSIT  |  COACH SEAT RESERVATION SYSTEM",
                       C_BOLD C_WHITE);
    print_centered_row(cfg, g_dv(cfg), C_BCYAN,
                       "Coach A1  -  AC Chair Car (2x2)  -  40 Seats",
                       C_CYAN);
    if (demoLoaded) {
        print_centered_row(cfg, g_dv(cfg), C_BCYAN,
                           "[ DEMO MODE: 14 sample bookings preloaded ]",
                           C_BYELLOW);
    }
    print_box_border(cfg, g_dbl(cfg), g_dh(cfg), g_dbr(cfg), C_BCYAN);
    printf("\n");
}

void ui_print_menu(const UiConfig *cfg, const Seat seats[], int count) {
    CoachStats st;
    char statusLine[128];
    int barW = 16;
    int filled;
    int pctPad;

    res_compute_stats(seats, count, &st);
    filled = (int)((st.occupancyPct / 100.0) * (double)barW + 0.5);

    print_box_border(cfg, g_tl(cfg), g_h(cfg), g_tr(cfg), C_CYAN);

    /* Status summary bar inside the menu card */
    printf("%s%s%s  %sOCCUPANCY%s  ",
           col(cfg, C_CYAN), g_v(cfg), col(cfg, C_RESET),
           col(cfg, C_BOLD C_WHITE), col(cfg, C_RESET));
    print_bar(cfg, filled, barW, occupancy_tint(st.occupancyPct), C_GRAY);
    pctPad = snprintf(statusLine, sizeof(statusLine),
                      "  %5.1f%%  (%2d/%2d booked)",
                      st.occupancyPct, st.bookedCount, st.totalSeats);
    fputs(statusLine, stdout);
    if (BOX_INNER_W > (13 + barW + pctPad)) {
        print_repeat(" ", BOX_INNER_W - (13 + barW + pctPad));
    }
    printf("%s%s%s\n", col(cfg, C_CYAN), g_v(cfg), col(cfg, C_RESET));

    print_box_border(cfg, g_ml(cfg), g_h(cfg), g_mr(cfg), C_CYAN);
    print_padded_plain_row(cfg, g_v(cfg), C_CYAN,
                           "  [1] Book a Specific Seat        [5] Visual Seat Map",
                           C_WHITE);
    print_padded_plain_row(cfg, g_v(cfg), C_CYAN,
                           "  [2] Auto-Assign First Free      [6] Passenger Manifest",
                           C_WHITE);
    print_padded_plain_row(cfg, g_v(cfg), C_CYAN,
                           "  [3] Cancel Booking by Seat      [7] Coach Analytics",
                           C_WHITE);
    print_padded_plain_row(cfg, g_v(cfg), C_CYAN,
                           "  [4] Search by Passenger Name    [8] Save / Load / Reset",
                           C_WHITE);
    print_padded_plain_row(cfg, g_v(cfg), C_CYAN,
                           "  [0] Exit",
                           C_GRAY);
    print_box_border(cfg, g_bl(cfg), g_h(cfg), g_br(cfg), C_CYAN);
}

void ui_print_seat_map(const UiConfig *cfg, const Seat seats[], int count) {
    CoachStats st;
    int row;
    int barW = 28;
    int filled;
    char buf[128];

    res_compute_stats(seats, count, &st);
    filled = (int)((st.occupancyPct / 100.0) * (double)barW + 0.5);

    printf("\n");
    print_box_border(cfg, g_tl(cfg), g_h(cfg), g_tr(cfg), C_BCYAN);
    print_centered_row(cfg, g_v(cfg), C_BCYAN,
                       "COACH A1  -  LIVE SEAT MAP  (2x2 LAYOUT)",
                       C_BOLD C_WHITE);
    print_box_border(cfg, g_ml(cfg), g_h(cfg), g_mr(cfg), C_BCYAN);
    print_centered_row(cfg, g_v(cfg), C_BCYAN,
                       "FRONT  /  [ DRIVER ]                      [ ENTRY ]",
                       C_DIM C_WHITE);
    print_padded_plain_row(cfg, g_v(cfg), C_BCYAN,
                           "            Win   Aisle     AISLE     Aisle  Win",
                           C_GRAY);
    print_box_border(cfg, g_ml(cfg), g_h(cfg), g_mr(cfg), C_BCYAN);

    for (row = 0; row < TOTAL_ROWS; ++row) {
        int base = row * SEATS_PER_ROW;
        int colIdx;
        int rowFilled = st.rowBooked[row];

        printf("%s%s%s    %sR%02d%s  %sW%s  ",
               col(cfg, C_BCYAN), g_v(cfg), col(cfg, C_RESET),
               col(cfg, C_BOLD C_WHITE), row + 1, col(cfg, C_RESET),
               col(cfg, C_BLUE), col(cfg, C_RESET));

        for (colIdx = 0; colIdx < SEATS_PER_ROW; ++colIdx) {
            const Seat *s = &seats[base + colIdx];
            if (colIdx == 2) {
                printf("  %s%s  %s%s    ",
                       col(cfg, C_GRAY), g_v(cfg), g_v(cfg), col(cfg, C_RESET));
            }
            if (s->isBooked) {
                printf("%s[XX]%s", col(cfg, C_BOLD C_BRED), col(cfg, C_RESET));
            } else {
                printf("%s[%02d]%s", col(cfg, C_BGREEN), s->seatNo, col(cfg, C_RESET));
            }
            if (colIdx == 0 || colIdx == 2) {
                fputs("  ", stdout);
            } else if (colIdx == 1) {
                fputs("  ", stdout);
            }
        }

        printf("  %sW%s    ", col(cfg, C_BLUE), col(cfg, C_RESET));
        print_bar(cfg, rowFilled, SEATS_PER_ROW,
                  (rowFilled == SEATS_PER_ROW) ? C_BRED : C_BYELLOW, C_GRAY);
        printf(" %d/%d   %s%s%s\n",
               rowFilled, SEATS_PER_ROW,
               col(cfg, C_BCYAN), g_v(cfg), col(cfg, C_RESET));
    }

    print_box_border(cfg, g_ml(cfg), g_h(cfg), g_mr(cfg), C_BCYAN);

    /* Legend */
    printf("%s%s%s    Legend:  %s[01]%s Available   %s[XX]%s Booked   %sW%s Window          %s%s%s\n",
           col(cfg, C_BCYAN), g_v(cfg), col(cfg, C_RESET),
           col(cfg, C_BGREEN), col(cfg, C_RESET),
           col(cfg, C_BOLD C_BRED), col(cfg, C_RESET),
           col(cfg, C_BLUE), col(cfg, C_RESET),
           col(cfg, C_BCYAN), g_v(cfg), col(cfg, C_RESET));

    print_box_border(cfg, g_ml(cfg), g_h(cfg), g_mr(cfg), C_BCYAN);

    /* Occupancy meter */
    printf("%s%s%s    Occupancy  ",
           col(cfg, C_BCYAN), g_v(cfg), col(cfg, C_RESET));
    print_bar(cfg, filled, barW, occupancy_tint(st.occupancyPct), C_GRAY);
    printf("  %s%5.1f%%%s  (%2d/%2d)  %s%s%s\n",
           col(cfg, occupancy_tint(st.occupancyPct)), st.occupancyPct, col(cfg, C_RESET),
           st.bookedCount, st.totalSeats,
           col(cfg, C_BCYAN), g_v(cfg), col(cfg, C_RESET));

    if (st.nextFreeSeat > 0) {
        (void)snprintf(buf, sizeof(buf),
                       "    Free: %2d  (Window: %2d | Aisle: %2d)    Next Free: #%02d",
                       st.availableCount, st.windowAvailable,
                       st.aisleAvailable, st.nextFreeSeat);
    } else {
        (void)snprintf(buf, sizeof(buf),
                       "    Free:  0  (Window:  0 | Aisle:  0)    Coach: FULL");
    }
    print_padded_plain_row(cfg, g_v(cfg), C_BCYAN, buf, C_WHITE);
    print_box_border(cfg, g_bl(cfg), g_h(cfg), g_br(cfg), C_BCYAN);
    printf("\n");
}

void ui_print_ticket(const UiConfig *cfg, const Seat *seat, int autoAssigned) {
    char pnr[32];
    char line[128];
    const char *posLabel;

    if (seat == NULL) {
        return;
    }

    res_format_pnr(seat, pnr, sizeof(pnr));
    posLabel = res_position_label(res_seat_position(seat->seatNo));

    printf("\n");
    print_box_border(cfg, g_dtl(cfg), g_dh(cfg), g_dtr(cfg), C_BGREEN);
    print_centered_row(cfg, g_dv(cfg), C_BGREEN,
                       autoAssigned
                           ? "BOARDING PASS  -  CONFIRMED (AUTO-ASSIGNED)"
                           : "BOARDING PASS  -  CONFIRMED",
                       C_BOLD C_BGREEN);
    print_box_border(cfg, g_dml(cfg), g_dh(cfg), g_dmr(cfg), C_BGREEN);

    (void)snprintf(line, sizeof(line), "  PNR Reference  :  %s", pnr);
    print_padded_plain_row(cfg, g_dv(cfg), C_BGREEN, line, C_BOLD C_WHITE);

    (void)snprintf(line, sizeof(line), "  Passenger      :  %s", seat->passengerName);
    print_padded_plain_row(cfg, g_dv(cfg), C_BGREEN, line, C_WHITE);

    (void)snprintf(line, sizeof(line), "  Age / Category :  %d yrs  (%s)",
                   seat->age, res_age_category(seat->age));
    print_padded_plain_row(cfg, g_dv(cfg), C_BGREEN, line, C_WHITE);

    (void)snprintf(line, sizeof(line), "  Coach / Seat   :  %s  |  Seat #%02d  (Row %02d, %s)",
                   COACH_CODE, seat->seatNo, res_seat_row(seat->seatNo), posLabel);
    print_padded_plain_row(cfg, g_dv(cfg), C_BGREEN, line, C_BCYAN);

    print_box_border(cfg, g_dbl(cfg), g_dh(cfg), g_dbr(cfg), C_BGREEN);
    printf("\n");
}

void ui_print_cancellation_receipt(const UiConfig *cfg, const Seat *seat) {
    char pnr[32];
    char line[128];

    if (seat == NULL) {
        return;
    }

    res_format_pnr(seat, pnr, sizeof(pnr));

    printf("\n");
    print_box_border(cfg, g_tl(cfg), g_h(cfg), g_tr(cfg), C_BYELLOW);
    print_centered_row(cfg, g_v(cfg), C_BYELLOW,
                       "CANCELLATION RECEIPT  -  SEAT RELEASED",
                       C_BOLD C_BYELLOW);
    print_box_border(cfg, g_ml(cfg), g_h(cfg), g_mr(cfg), C_BYELLOW);

    (void)snprintf(line, sizeof(line), "  Cancelled PNR  :  %s", pnr);
    print_padded_plain_row(cfg, g_v(cfg), C_BYELLOW, line, C_WHITE);

    (void)snprintf(line, sizeof(line), "  Former Guest   :  %s (Age %d)",
                   seat->passengerName, seat->age);
    print_padded_plain_row(cfg, g_v(cfg), C_BYELLOW, line, C_WHITE);

    (void)snprintf(line, sizeof(line), "  Released Seat  :  #%02d  (Row %02d, %s)  ->  AVAILABLE",
                   seat->seatNo, res_seat_row(seat->seatNo),
                   res_position_label(res_seat_position(seat->seatNo)));
    print_padded_plain_row(cfg, g_v(cfg), C_BYELLOW, line, C_BGREEN);

    print_box_border(cfg, g_bl(cfg), g_h(cfg), g_br(cfg), C_BYELLOW);
    printf("\n");
}

void ui_print_manifest(const UiConfig *cfg, const Seat seats[], int count) {
    CoachStats st;
    int i;
    char line[128];

    res_compute_stats(seats, count, &st);

    printf("\n");
    print_box_border(cfg, g_tl(cfg), g_h(cfg), g_tr(cfg), C_CYAN);
    print_centered_row(cfg, g_v(cfg), C_CYAN,
                       "PASSENGER MANIFEST  -  COACH A1",
                       C_BOLD C_WHITE);
    print_box_border(cfg, g_ml(cfg), g_h(cfg), g_mr(cfg), C_CYAN);

    if (st.bookedCount == 0) {
        print_centered_row(cfg, g_v(cfg), C_CYAN,
                           "No seats are currently booked.", C_GRAY);
        print_box_border(cfg, g_bl(cfg), g_h(cfg), g_br(cfg), C_CYAN);
        printf("\n");
        return;
    }

    print_padded_plain_row(cfg, g_v(cfg), C_CYAN,
                           "  Seat  Row  Type    Passenger Name             Age  Group",
                           C_BOLD C_CYAN);
    print_box_border(cfg, g_ml(cfg), g_h(cfg), g_mr(cfg), C_CYAN);

    for (i = 0; i < count; ++i) {
        if (seats[i].isBooked) {
            (void)snprintf(line, sizeof(line),
                           "   #%02d  R%02d  %-6s  %-25.25s  %3d  %-6s",
                           seats[i].seatNo,
                           res_seat_row(seats[i].seatNo),
                           res_position_label(res_seat_position(seats[i].seatNo)),
                           seats[i].passengerName,
                           seats[i].age,
                           res_age_category(seats[i].age));
            print_padded_plain_row(cfg, g_v(cfg), C_CYAN, line, C_WHITE);
        }
    }

    print_box_border(cfg, g_ml(cfg), g_h(cfg), g_mr(cfg), C_CYAN);
    (void)snprintf(line, sizeof(line),
                   "  Total Booked: %2d / %2d (%.1f%%)   |   Avg Age: %.1f yrs",
                   st.bookedCount, st.totalSeats, st.occupancyPct, st.averageAge);
    print_padded_plain_row(cfg, g_v(cfg), C_CYAN, line, C_BYELLOW);
    print_box_border(cfg, g_bl(cfg), g_h(cfg), g_br(cfg), C_CYAN);
    printf("\n");
}

void ui_print_analytics(const UiConfig *cfg, const Seat seats[], int count) {
    CoachStats st;
    int row;
    int barW = 24;
    char line[128];

    res_compute_stats(seats, count, &st);

    printf("\n");
    print_box_border(cfg, g_tl(cfg), g_h(cfg), g_tr(cfg), C_MAGENTA);
    print_centered_row(cfg, g_v(cfg), C_MAGENTA,
                       "COACH ANALYTICS  &  AVAILABILITY DASHBOARD",
                       C_BOLD C_WHITE);
    print_box_border(cfg, g_ml(cfg), g_h(cfg), g_mr(cfg), C_MAGENTA);

    (void)snprintf(line, sizeof(line),
                   "  Booked: %2d   |   Available: %2d   |   Occupancy: %5.1f%%",
                   st.bookedCount, st.availableCount, st.occupancyPct);
    print_padded_plain_row(cfg, g_v(cfg), C_MAGENTA, line, C_WHITE);

    (void)snprintf(line, sizeof(line),
                   "  Window Free: %2d / 20   |   Aisle Free: %2d / 20",
                   st.windowAvailable, st.aisleAvailable);
    print_padded_plain_row(cfg, g_v(cfg), C_MAGENTA, line, C_BCYAN);

    if (st.bookedCount > 0) {
        (void)snprintf(line, sizeof(line),
                       "  Age Groups  ->  Child: %2d   Adult: %2d   Senior: %2d",
                       st.childCount, st.adultCount, st.seniorCount);
        print_padded_plain_row(cfg, g_v(cfg), C_MAGENTA, line, C_BYELLOW);
        (void)snprintf(line, sizeof(line),
                       "  Average Passenger Age: %.1f years", st.averageAge);
        print_padded_plain_row(cfg, g_v(cfg), C_MAGENTA, line, C_WHITE);
    } else {
        print_padded_plain_row(cfg, g_v(cfg), C_MAGENTA,
                               "  Age Groups  ->  No passengers booked yet.",
                               C_GRAY);
    }

    print_box_border(cfg, g_ml(cfg), g_h(cfg), g_mr(cfg), C_MAGENTA);
    print_padded_plain_row(cfg, g_v(cfg), C_MAGENTA,
                           "  Row-by-Row Occupancy Breakdown:", C_BOLD C_WHITE);

    for (row = 0; row < TOTAL_ROWS; ++row) {
        int booked = st.rowBooked[row];
        int filled = (booked * barW) / SEATS_PER_ROW;
        double rowPct = ((double)booked * 100.0) / (double)SEATS_PER_ROW;

        printf("%s%s%s    Row %02d  ",
               col(cfg, C_MAGENTA), g_v(cfg), col(cfg, C_RESET), row + 1);
        print_bar(cfg, filled, barW, occupancy_tint(rowPct), C_GRAY);
        printf("  %d/%d  (%3.0f%%)             %s%s%s\n",
               booked, SEATS_PER_ROW, rowPct,
               col(cfg, C_MAGENTA), g_v(cfg), col(cfg, C_RESET));
    }

    print_box_border(cfg, g_bl(cfg), g_h(cfg), g_br(cfg), C_MAGENTA);
    printf("\n");
}

void ui_print_search_results(const UiConfig *cfg, const Seat seats[],
                             const char *query,
                             const int matchIndices[], int matchCount) {
    char line[128];
    int i;

    printf("\n");
    print_box_border(cfg, g_tl(cfg), g_h(cfg), g_tr(cfg), C_BLUE);
    (void)snprintf(line, sizeof(line),
                   "SEARCH RESULTS FOR: \"%.35s\" (%d match%s)",
                   query, matchCount, (matchCount == 1) ? "" : "es");
    print_centered_row(cfg, g_v(cfg), C_BLUE, line, C_BOLD C_WHITE);
    print_box_border(cfg, g_ml(cfg), g_h(cfg), g_mr(cfg), C_BLUE);

    if (matchCount == 0) {
        print_centered_row(cfg, g_v(cfg), C_BLUE,
                           "No matching bookings found.", C_GRAY);
        print_box_border(cfg, g_bl(cfg), g_h(cfg), g_br(cfg), C_BLUE);
        printf("\n");
        return;
    }

    print_padded_plain_row(cfg, g_v(cfg), C_BLUE,
                           "  Seat  Type    Passenger Name            Age  PNR",
                           C_BOLD C_BCYAN);
    print_box_border(cfg, g_ml(cfg), g_h(cfg), g_mr(cfg), C_BLUE);

    for (i = 0; i < matchCount; ++i) {
        const Seat *s = &seats[matchIndices[i]];
        char pnr[32];
        res_format_pnr(s, pnr, sizeof(pnr));
        (void)snprintf(line, sizeof(line),
                       "   #%02d  %-6s  %-24.24s  %3d  %s",
                       s->seatNo,
                       res_position_label(res_seat_position(s->seatNo)),
                       s->passengerName,
                       s->age,
                       pnr);
        print_padded_plain_row(cfg, g_v(cfg), C_BLUE, line, C_WHITE);
    }

    print_box_border(cfg, g_bl(cfg), g_h(cfg), g_br(cfg), C_BLUE);
    printf("\n");
}

void ui_print_success(const UiConfig *cfg, const char *msg) {
    printf("%s[OK]%s %s\n", col(cfg, C_BOLD C_BGREEN), col(cfg, C_RESET), msg);
}

void ui_print_error(const UiConfig *cfg, const char *msg) {
    printf("%s[ERROR]%s %s\n", col(cfg, C_BOLD C_BRED), col(cfg, C_RESET), msg);
}

void ui_print_warning(const UiConfig *cfg, const char *msg) {
    printf("%s[WARN]%s %s\n", col(cfg, C_BOLD C_BYELLOW), col(cfg, C_RESET), msg);
}

void ui_print_info(const UiConfig *cfg, const char *msg) {
    printf("%s[INFO]%s %s\n", col(cfg, C_BOLD C_BCYAN), col(cfg, C_RESET), msg);
}

int ui_read_line(const char *prompt, char *buf, size_t size, int *truncatedOut) {
    int truncated = 0;
    size_t len;

    if (buf == NULL || size == 0) {
        return 0;
    }

    if (prompt != NULL) {
        fputs(prompt, stdout);
        (void)fflush(stdout);
    }

    if (fgets(buf, (int)size, stdin) == NULL) {
        buf[0] = '\0';
        if (truncatedOut != NULL) {
            *truncatedOut = 0;
        }
        return 0;
    }

    len = strlen(buf);
    if (len > 0 && buf[len - 1] == '\n') {
        buf[--len] = '\0';
        if (len > 0 && buf[len - 1] == '\r') {
            buf[--len] = '\0';
        }
    } else if (!feof(stdin)) {
        /* Discard remaining characters on this line */
        int ch;
        truncated = 1;
        while ((ch = getchar()) != '\n' && ch != EOF) {
            /* drain */
        }
    }

    if (truncatedOut != NULL) {
        *truncatedOut = truncated;
    }
    return 1;
}

int ui_read_int(const char *prompt, int *valueOut) {
    char buf[64];
    int truncated = 0;
    char *p;
    char *endPtr = NULL;
    long val;

    if (valueOut == NULL) {
        return 0;
    }

    for (;;) {
        if (!ui_read_line(prompt, buf, sizeof(buf), &truncated)) {
            return 0;
        }
        if (truncated) {
            puts("[ERROR] Input too long. Please enter a valid integer.");
            continue;
        }

        p = buf;
        while (*p != '\0' && isspace((unsigned char)*p)) {
            ++p;
        }
        if (*p == '\0') {
            puts("[ERROR] Please enter a valid integer.");
            continue;
        }

        errno = 0;
        val = strtol(p, &endPtr, 10);
        if (errno == ERANGE || endPtr == p || val < INT_MIN || val > INT_MAX) {
            puts("[ERROR] Invalid number. Please enter an integer.");
            continue;
        }

        while (*endPtr != '\0' && isspace((unsigned char)*endPtr)) {
            ++endPtr;
        }
        if (*endPtr != '\0') {
            puts("[ERROR] Unexpected trailing characters. Please enter an integer.");
            continue;
        }

        *valueOut = (int)val;
        return 1;
    }
}

int ui_read_yes_no(const char *prompt, int *yesOut) {
    char buf[32];
    char *p;
    int truncated = 0;

    if (yesOut == NULL) {
        return 0;
    }

    if (!ui_read_line(prompt, buf, sizeof(buf), &truncated)) {
        return 0;
    }

    p = buf;
    while (*p != '\0' && isspace((unsigned char)*p)) {
        ++p;
    }

    if (*p == 'y' || *p == 'Y') {
        *yesOut = 1;
    } else {
        *yesOut = 0;
    }
    return 1;
}

void ui_pause_for_enter(const UiConfig *cfg) {
    char dummy[8];
    int truncated = 0;

    if (!stdout_is_tty()) {
        return;
    }
    printf("%sPress Enter to continue...%s",
           col(cfg, C_DIM C_WHITE), col(cfg, C_RESET));
    (void)fflush(stdout);
    (void)ui_read_line(NULL, dummy, sizeof(dummy), &truncated);
}
