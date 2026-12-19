#ifndef UI_H
#define UI_H

#include "reservation.h"

/**
 * Runtime display configuration for terminal rendering.
 */
typedef struct {
    int useColor;   /* 1 = ANSI colors enabled, 0 = plain text */
    int useUnicode; /* 1 = UTF-8 box drawing, 0 = pure ASCII fallback */
} UiConfig;

/**
 * Initializes terminal capabilities (UTF-8 & VT sequences on Windows) and
 * resolves color/unicode defaults respecting NO_COLOR and TTY detection.
 */
void ui_init(UiConfig *cfg, int forceNoColor, int forceAscii);

/**
 * Prints the startup hero banner.
 */
void ui_print_banner(const UiConfig *cfg, int demoLoaded);

/**
 * Prints the interactive main menu and current coach occupancy indicator.
 */
void ui_print_menu(const UiConfig *cfg, const Seat seats[], int count);

/**
 * Prints the full visual 2x2 coach seat map, legend, occupancy bar,
 * and quick availability metrics.
 */
void ui_print_seat_map(const UiConfig *cfg, const Seat seats[], int count);

/**
 * Prints a formatted boarding pass / e-ticket for a booked seat.
 */
void ui_print_ticket(const UiConfig *cfg, const Seat *seat, int autoAssigned);

/**
 * Prints a formatted cancellation receipt for a previously booked seat.
 */
void ui_print_cancellation_receipt(const UiConfig *cfg, const Seat *seat);

/**
 * Prints a tabular passenger manifest sorted by seat number.
 */
void ui_print_manifest(const UiConfig *cfg, const Seat seats[], int count);

/**
 * Prints the analytics & availability dashboard (row bars, age buckets).
 */
void ui_print_analytics(const UiConfig *cfg, const Seat seats[], int count);

/**
 * Prints matching search results cleanly.
 */
void ui_print_search_results(const UiConfig *cfg, const Seat seats[],
                             const char *query,
                             const int matchIndices[], int matchCount);

/**
 * Prints a styled status message (success, error, warning, info).
 */
void ui_print_success(const UiConfig *cfg, const char *msg);
void ui_print_error(const UiConfig *cfg, const char *msg);
void ui_print_warning(const UiConfig *cfg, const char *msg);
void ui_print_info(const UiConfig *cfg, const char *msg);

/**
 * Safe input helpers (return 1 on valid read, 0 on EOF).
 */
int ui_read_line(const char *prompt, char *buf, size_t size, int *truncatedOut);
int ui_read_int(const char *prompt, int *valueOut);
int ui_read_yes_no(const char *prompt, int *yesOut);
void ui_pause_for_enter(const UiConfig *cfg);

#endif /* UI_H */
