#include "reservation.h"
#include "storage.h"
#include "ui.h"

#include <stdio.h>
#include <string.h>

static void print_usage(const char *prog) {
    printf("Usage: %s [options]\n\n", prog);
    puts("VeloTransit - Bus / Train Coach Seat Reservation & Cancellation System");
    puts("\nOptions:");
    puts("  --demo       Preload 14 realistic sample bookings (35.0% occupancy)");
    puts("  --no-color   Disable ANSI color output");
    puts("  --ascii      Use pure ASCII borders instead of UTF-8 box drawing");
    puts("  -h, --help   Show this help message and exit");
}

static int read_passenger_details(const UiConfig *cfg,
                                  char *nameOut, size_t nameSize,
                                  int *ageOut) {
    char rawName[MAX_NAME_LEN];
    int truncated = 0;
    int age = 0;

    if (!ui_read_line("Enter passenger name (max 39 chars): ",
                      rawName, sizeof(rawName), &truncated)) {
        return 0;
    }
    if (truncated) {
        ui_print_error(cfg, "Passenger name exceeds 39 characters.");
        return -1;
    }
    if (res_normalize_name(rawName, nameOut, nameSize) != RES_OK) {
        ui_print_error(cfg, res_status_message(RES_ERR_INVALID_NAME));
        return -1;
    }

    if (!ui_read_int("Enter passenger age (1-120): ", &age)) {
        return 0;
    }
    if (age < MIN_AGE || age > MAX_AGE) {
        ui_print_error(cfg, res_status_message(RES_ERR_INVALID_AGE));
        return -1;
    }

    *ageOut = age;
    return 1;
}

static int handle_book_specific(const UiConfig *cfg, Seat seats[], int count) {
    int seatNo = 0;
    int age = 0;
    int rc;
    char name[MAX_NAME_LEN];
    ResStatus status;

    ui_print_seat_map(cfg, seats, count);
    if (!ui_read_int("Enter seat number to book (1-40): ", &seatNo)) {
        return 0;
    }
    if (!res_is_valid_seat_no(seatNo, count)) {
        ui_print_error(cfg, res_status_message(RES_ERR_INVALID_SEAT));
        return 1;
    }
    if (seats[seatNo - 1].isBooked != 0) {
        ui_print_error(cfg, res_status_message(RES_ERR_SEAT_ALREADY_BOOKED));
        return 1;
    }

    rc = read_passenger_details(cfg, name, sizeof(name), &age);
    if (rc <= 0) {
        return (rc == 0) ? 0 : 1;
    }

    status = res_book_seat(seats, count, seatNo, name, age);
    if (status == RES_OK) {
        ui_print_ticket(cfg, &seats[seatNo - 1], 0);
    } else {
        ui_print_error(cfg, res_status_message(status));
    }
    return 1;
}

static int handle_auto_assign(const UiConfig *cfg, Seat seats[], int count) {
    int firstFree = res_find_first_available(seats, count);
    int assignedSeat = 0;
    int age = 0;
    int rc;
    char name[MAX_NAME_LEN];
    char info[96];
    ResStatus status;

    if (firstFree == 0) {
        ui_print_error(cfg, res_status_message(RES_ERR_COACH_FULL));
        return 1;
    }

    (void)snprintf(info, sizeof(info),
                   "Next available seat: #%02d (Row %02d, %s)",
                   firstFree, res_seat_row(firstFree),
                   res_position_label(res_seat_position(firstFree)));
    ui_print_info(cfg, info);

    rc = read_passenger_details(cfg, name, sizeof(name), &age);
    if (rc <= 0) {
        return (rc == 0) ? 0 : 1;
    }

    status = res_auto_assign(seats, count, name, age, &assignedSeat);
    if (status == RES_OK) {
        ui_print_ticket(cfg, &seats[assignedSeat - 1], 1);
    } else {
        ui_print_error(cfg, res_status_message(status));
    }
    return 1;
}

static int handle_cancel_seat(const UiConfig *cfg, Seat seats[], int count) {
    int seatNo = 0;
    int confirmed = 0;
    char prompt[128];
    Seat snapshot;
    ResStatus status;

    if (!ui_read_int("Enter seat number to cancel (1-40): ", &seatNo)) {
        return 0;
    }
    if (!res_is_valid_seat_no(seatNo, count)) {
        ui_print_error(cfg, res_status_message(RES_ERR_INVALID_SEAT));
        return 1;
    }
    if (seats[seatNo - 1].isBooked == 0) {
        ui_print_error(cfg, res_status_message(RES_ERR_SEAT_NOT_BOOKED));
        return 1;
    }

    (void)snprintf(prompt, sizeof(prompt),
                   "Cancel Seat #%02d booked by %s (Age %d)? [y/N]: ",
                   seatNo, seats[seatNo - 1].passengerName,
                   seats[seatNo - 1].age);
    if (!ui_read_yes_no(prompt, &confirmed)) {
        return 0;
    }
    if (!confirmed) {
        ui_print_info(cfg, "Cancellation aborted. Seat remains booked.");
        return 1;
    }

    status = res_cancel_seat(seats, count, seatNo, &snapshot);
    if (status == RES_OK) {
        ui_print_cancellation_receipt(cfg, &snapshot);
    } else {
        ui_print_error(cfg, res_status_message(status));
    }
    return 1;
}

static int handle_search(const UiConfig *cfg, const Seat seats[], int count) {
    char query[MAX_NAME_LEN];
    int truncated = 0;
    int matches[TOTAL_SEATS];
    int matchCount = 0;
    ResStatus status;

    if (!ui_read_line("Enter passenger name (or partial match): ",
                      query, sizeof(query), &truncated)) {
        return 0;
    }
    if (truncated) {
        ui_print_warning(cfg, "Query trimmed to first 39 characters.");
    }

    status = res_search_by_name(seats, count, query,
                                matches, TOTAL_SEATS, &matchCount);
    if (status != RES_OK) {
        ui_print_error(cfg, res_status_message(status));
        return 1;
    }

    ui_print_search_results(cfg, seats, query, matches, matchCount);
    return 1;
}

static int handle_data_menu(const UiConfig *cfg, Seat seats[], int count) {
    int choice = 0;
    int confirmed = 0;
    int loadedCount = 0;
    char msg[128];
    ResStatus status;

    puts("\n--- Save / Load / Reset ---");
    puts("  [1] Save bookings to " DEFAULT_DATA_FILE);
    puts("  [2] Load bookings from " DEFAULT_DATA_FILE);
    puts("  [3] Reset coach (clear ALL bookings)");
    puts("  [0] Back to main menu");

    if (!ui_read_int("Select option (0-3): ", &choice)) {
        return 0;
    }

    switch (choice) {
        case 1:
            status = storage_save_csv(seats, count, DEFAULT_DATA_FILE);
            if (status == RES_OK) {
                ui_print_success(cfg, "Bookings saved cleanly to " DEFAULT_DATA_FILE ".");
            } else {
                ui_print_error(cfg, "Could not save bookings to " DEFAULT_DATA_FILE ".");
            }
            break;
        case 2:
            status = storage_load_csv(seats, count, DEFAULT_DATA_FILE, &loadedCount);
            if (status == RES_OK) {
                (void)snprintf(msg, sizeof(msg),
                               "Loaded %d booking%s from %s.",
                               loadedCount, (loadedCount == 1) ? "" : "s",
                               DEFAULT_DATA_FILE);
                ui_print_success(cfg, msg);
            } else {
                ui_print_error(cfg,
                               "Failed to load " DEFAULT_DATA_FILE
                               " (missing file or invalid format; current state unchanged).");
            }
            break;
        case 3:
            if (!ui_read_yes_no("Clear ALL bookings and reset all 40 seats? [y/N]: ",
                                &confirmed)) {
                return 0;
            }
            if (confirmed) {
                res_init_seats(seats, count);
                ui_print_success(cfg, "All 40 seats reset to available.");
            } else {
                ui_print_info(cfg, "Reset aborted.");
            }
            break;
        case 0:
            break;
        default:
            ui_print_error(cfg, "Invalid option. Please choose between 0 and 3.");
            break;
    }
    return 1;
}

int main(int argc, char *argv[]) {
    Seat seats[TOTAL_SEATS];
    UiConfig cfg;
    int forceNoColor = 0;
    int forceAscii = 0;
    int loadDemo = 0;
    int i;
    int running = 1;

    for (i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--demo") == 0) {
            loadDemo = 1;
        } else if (strcmp(argv[i], "--no-color") == 0) {
            forceNoColor = 1;
        } else if (strcmp(argv[i], "--ascii") == 0) {
            forceAscii = 1;
        } else if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
            print_usage(argv[0]);
            return 0;
        } else {
            fprintf(stderr, "Unknown option: %s\n", argv[i]);
            print_usage(argv[0]);
            return 1;
        }
    }

    ui_init(&cfg, forceNoColor, forceAscii);
    res_init_seats(seats, TOTAL_SEATS);
    if (loadDemo) {
        res_load_demo_data(seats, TOTAL_SEATS);
    }

    ui_print_banner(&cfg, loadDemo);

    while (running) {
        int choice = -1;

        ui_print_menu(&cfg, seats, TOTAL_SEATS);
        if (!ui_read_int("Select an option (0-8): ", &choice)) {
            printf("\n");
            ui_print_info(&cfg, "Input stream closed. Exiting gracefully.");
            break;
        }

        switch (choice) {
            case 1:
                running = handle_book_specific(&cfg, seats, TOTAL_SEATS);
                break;
            case 2:
                running = handle_auto_assign(&cfg, seats, TOTAL_SEATS);
                break;
            case 3:
                running = handle_cancel_seat(&cfg, seats, TOTAL_SEATS);
                break;
            case 4:
                running = handle_search(&cfg, seats, TOTAL_SEATS);
                break;
            case 5:
                ui_print_seat_map(&cfg, seats, TOTAL_SEATS);
                break;
            case 6:
                ui_print_manifest(&cfg, seats, TOTAL_SEATS);
                break;
            case 7:
                ui_print_analytics(&cfg, seats, TOTAL_SEATS);
                break;
            case 8:
                running = handle_data_menu(&cfg, seats, TOTAL_SEATS);
                break;
            case 0:
                printf("\n");
                ui_print_success(&cfg, "Thank you for using VeloTransit. Safe travels!");
                running = 0;
                break;
            default:
                ui_print_error(&cfg, "Invalid menu option. Please enter a number from 0 to 8.");
                break;
        }

        if (running && choice >= 1 && choice <= 8) {
            ui_pause_for_enter(&cfg);
        }
    }

    return 0;
}
