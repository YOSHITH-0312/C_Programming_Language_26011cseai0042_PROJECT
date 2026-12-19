#ifndef STORAGE_H
#define STORAGE_H

#include "reservation.h"

/**
 * Saves all currently booked seats to a CSV file.
 * Format: seatNo,age,passengerName
 * Uses a safe temporary file write before replacing the target file.
 */
ResStatus storage_save_csv(const Seat seats[], int count, const char *path);

/**
 * Loads bookings from a CSV file into the coach array.
 * Validates the entire file before replacing current seat state so a malformed
 * file never leaves the coach in a half-loaded state.
 * Stores the number of loaded bookings in *loadedCountOut if non-NULL.
 */
ResStatus storage_load_csv(Seat seats[], int count, const char *path,
                           int *loadedCountOut);

#endif /* STORAGE_H */
