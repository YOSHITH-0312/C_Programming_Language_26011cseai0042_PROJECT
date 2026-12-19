<div align="center">

<img src="assets/banner.svg" alt="VeloTransit Banner" width="100%"/>

*An elegant, zero-warning **Bus / Train Seat Reservation & Cancellation System** written in pure modular C11.*

**Roll No.:** 26011cseai0042 | **Author:** YOSHITH

[![CI](https://github.com/YOSHITH-0312/C_Programming_Language_26011cseai0042_PROJECT/actions/workflows/ci.yml/badge.svg)](https://github.com/YOSHITH-0312/C_Programming_Language_26011cseai0042_PROJECT/actions/workflows/ci.yml)
[![C Standard](https://img.shields.io/badge/C-C11-00599C?style=flat-square&logo=c&logoColor=white)](https://en.cppreference.com/w/c/11)
[![Warnings](https://img.shields.io/badge/Warnings-0%20with%20--Werror-22c55e?style=flat-square)](#build--run)
[![Unit Tests](https://img.shields.io/badge/Tests-474%20Passed-10b981?style=flat-square)](#testing)
[![License](https://img.shields.io/badge/License-MIT-38bdf8?style=flat-square)](LICENSE)

</div>

```bash
gcc -std=c11 -Iinclude src/*.c -o velotransit && ./velotransit --demo
```

<p align="center">
  <img src="assets/seat-map-preview.svg" alt="VeloTransit Live Seat Map Preview" width="88%"/>
</p>

<div align="center">
  <sub><a href="#-what-this-project-does">Overview</a> • <a href="#-features">Features</a> • <a href="#-build--run">Build &amp; Run</a> • <a href="#-sample-input--output">Sample I/O</a> • <a href="#-testing">Testing</a> • <a href="docs/ARCHITECTURE.md">Architecture</a></sub>
</div>

---

## 📌 What This Project Does

**VeloTransit** manages seat reservations for a **40-seat AC Chair Car / Express Coach (2×2 layout, 10 rows × 4 seats)** in the terminal. It covers every requirement of the Bus / Train Seat Reservation specification with defensive input handling, crisp terminal UI, persistent CSV storage, and a standalone unit test suite.

### Assignment Requirement Checklist

| Requirement | Status | Implementation |
| :--- | :---: | :--- |
| `Seat` struct with `seatNo`, `passengerName[40]`, `age`, `isBooked` | ✅ | Exact definition in [`include/reservation.h`](include/reservation.h) |
| Initialize fixed seats (40) as available (`isBooked = 0`) | ✅ | `res_init_seats()` initializes seats `1..40` cleanly on startup |
| Book a specific available seat | ✅ | Validates range, availability, trimmed name, and age (`1–120`) |
| Auto-assign the first free seat | ✅ | `res_auto_assign()` fills the lowest-numbered free seat (reuses cancelled gaps) |
| Cancel a booking by seat number | ✅ | Validates range & occupancy, asks `[y/N]` confirmation, prints receipt |
| Search bookings by passenger name | ✅ | Case-insensitive partial & exact substring lookup with PNR references |
| Visual seat map & occupancy percentage | ✅ | 2×2 coach diagram, Window/Aisle markers, row bars, and occupancy meter |
| Edge cases & validation | ✅ | Rejects double-booking, cancelling empty seats, invalid ranges, non-numeric input, overlong names, and EOF cleanly |

---

## ✨ Boarding Pass & Search Preview

<p align="center">
  <img src="assets/workflow-preview.svg" alt="VeloTransit Boarding Pass and Search Preview" width="90%"/>
</p>

---

## 🚀 Features

- **Core Reservation Engine** (`src/reservation.c`) — Pure, I/O-free C11 logic with deterministic status codes (`ResStatus`).
- **Auto-Assign Gap Reuse** — Always picks the lowest-numbered open seat, seamlessly filling cancellations.
- **Boarding Pass & Cancellation Receipts** — Stylized tickets complete with a deterministic FNV-1a **PNR reference** (e.g., `VT-A1-03-2002`), row number, seat position (`Window`/`Aisle`), and age category (`Child`/`Adult`/`Senior`).
- **Passenger Manifest & Coach Analytics** — Tabulated passenger roster plus a dashboard showing Window vs. Aisle availability, age demographics, average age, and per-row occupancy bars.
- **Safe CSV Persistence** — Save/load `bookings.csv` using temp-file replacement and staging validation so malformed files never corrupt active bookings.
- **Terminal-Smart Rendering** — Automatic ANSI color & UTF-8 setup on Windows/POSIX, respects `NO_COLOR` and non-TTY pipes, plus `--ascii` fallback for legacy consoles.
- **Showcase Demo Mode** — Run with `--demo` to preload 14 sample passengers (35.0% occupancy) and explore every view immediately.
- **Bulletproof Input Handling** — Zero `scanf` traps: uses `fgets` + `strtol` with overflow, truncation, trailing-character, whitespace, and EOF checks.

---

## 🧩 Core Data Structure

Defined in [`include/reservation.h`](include/reservation.h):

```c
#define TOTAL_SEATS  40
#define MAX_NAME_LEN 40

typedef struct {
    int  seatNo;
    char passengerName[MAX_NAME_LEN];
    int  age;
    int  isBooked; /* 1 = booked, 0 = available */
} Seat;
```

---

## 🛠️ Build & Run

Clone the repository:

```bash
git clone https://github.com/YOSHITH-0312/C_Programming_Language_26011cseai0042_PROJECT.git
cd C_Programming_Language_26011cseai0042_PROJECT
```

### Option 1: Direct GCC / Clang (single command, no `make` required)

Quick start:

```bash
gcc -std=c11 -Iinclude src/*.c -o velotransit && ./velotransit --demo
```

Strict zero-warning build:

```bash
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -Werror -Wshadow -Wconversion \
    -Iinclude src/*.c -o velotransit
```

Run it:

```bash
# Clean 40-seat coach (default)
./velotransit

# Preloaded demo mode (14 sample bookings)
./velotransit --demo

# On Windows PowerShell / CMD
.\velotransit.exe --demo
```

### Option 2: Using `Makefile`

```bash
make build   # Compile velotransit
make test    # Build & run all 474 unit test assertions
make demo    # Launch with 14 preloaded sample bookings
make run     # Launch with an empty 40-seat coach
make clean   # Remove compiled binaries & temp files
```

### CLI Options

| Flag | Description |
| :--- | :--- |
| `--demo` | Preload 14 realistic sample bookings (35.0% occupancy) |
| `--no-color` | Disable ANSI color escape sequences |
| `--ascii` | Use pure ASCII borders (`+`, `-`, `\|`, `#`, `.`) |
| `-h`, `--help` | Display usage help and exit |

---

## 💻 Sample Input & Output

```text
$ ./velotransit --no-color --ascii

+==============================================================+
|        VELOTRANSIT  |  COACH SEAT RESERVATION SYSTEM         |
|         Coach A1  -  AC Chair Car (2x2)  -  40 Seats         |
+==============================================================+

Select an option (0-8): 1
Enter seat number to book (1-40): 3
Enter passenger name (max 39 chars): Zoya Merchant
Enter passenger age (1-120): 27

+==============================================================+
|                 BOARDING PASS  -  CONFIRMED                  |
+==============================================================+
|  PNR Reference  :  VT-A1-03-2002                             |
|  Passenger      :  Zoya Merchant                             |
|  Age / Category :  27 yrs  (Adult)                           |
|  Coach / Seat   :  A1  |  Seat #03  (Row 01, Aisle)          |
+==============================================================+

Select an option (0-8): 1
Enter seat number to book (1-40): 3
[ERROR] That seat is already booked. Please select an available seat.

Select an option (0-8): 3
Enter seat number to cancel (1-40): 3
Cancel Seat #03 booked by Zoya Merchant (Age 27)? [y/N]: y

+--------------------------------------------------------------+
|            CANCELLATION RECEIPT  -  SEAT RELEASED            |
+--------------------------------------------------------------+
|  Cancelled PNR  :  VT-A1-03-2002                             |
|  Former Guest   :  Zoya Merchant (Age 27)                    |
|  Released Seat  :  #03  (Row 01, Aisle)  ->  AVAILABLE       |
+--------------------------------------------------------------+

Select an option (0-8): 3
Enter seat number to cancel (1-40): 3
[ERROR] That seat is currently empty and cannot be cancelled.

Select an option (0-8): 0
[OK] Thank you for using VeloTransit. Safe travels!
```

---

## 📂 Project Structure

```text
.
├── .github/workflows/ci.yml   # Cross-platform CI (Linux GCC/Clang + Windows GCC)
├── assets/
│   ├── banner.svg             # Project hero banner
│   ├── seat-map-preview.svg   # Live 2x2 coach seat map preview
│   └── workflow-preview.svg   # Boarding pass & search results preview
├── docs/
│   └── ARCHITECTURE.md        # Architecture diagram & safety invariants
├── include/
│   ├── reservation.h          # Seat struct & core reservation API
│   ├── storage.h              # Safe CSV persistence API
│   └── ui.h                   # Terminal rendering & input helpers
├── src/
│   ├── main.c                 # Entry point, CLI flags & menu loop
│   ├── reservation.c          # Pure reservation engine
│   ├── storage.c              # Atomic-style CSV save/load
│   └── ui.c                   # Seat map, e-ticket, manifest & analytics UI
├── tests/
│   └── test_reservation.c     # Standalone unit test suite (474 assertions)
├── .gitignore
├── LICENSE                    # MIT License
├── Makefile
└── README.md
```

---

## ✅ Testing

Zero external test frameworks required — compile and run directly:

```bash
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -Werror -Wshadow -Wconversion \
    -Iinclude tests/test_reservation.c src/reservation.c src/storage.c -lm -o test_reservation
./test_reservation
```

```text
=== VeloTransit Unit Test Suite ===

Running test_init_and_geometry...
Running test_booking_and_validation...
Running test_auto_assign_and_full_coach...
Running test_cancellation_edge_cases...
Running test_search_and_stats...
Running test_storage_roundtrip_and_corrupt...

Summary: 474 passed, 0 failed
```

### Edge Cases Covered
- Booking seat `0`, negative numbers, or `> 40`
- Double-booking an already-occupied seat (original passenger data preserved)
- Cancelling an empty seat or cancelling twice
- Non-integer input (`abc`), trailing garbage (`3abc`), and empty lines
- Whitespace-only names, control characters, and names exceeding 39 characters
- Age boundary checks (`1` and `120` accepted; `0`, `-5`, `121` rejected)
- Auto-assign reusing vacated gaps and rejecting requests when coach is 100% full
- Empty search queries and case-insensitive partial matches
- Corrupt/duplicate-seat CSV files rejected without altering live coach state
- Graceful exit on `EOF` (`Ctrl+D` / `Ctrl+Z`)

---

## 📄 License

Distributed under the **MIT License**. See [`LICENSE`](LICENSE) for full details.

---

<div align="center">
  <sub>Crafted with precision in C11 · Zero warnings · Zero leaks · Ready for production terminals</sub>
</div>
