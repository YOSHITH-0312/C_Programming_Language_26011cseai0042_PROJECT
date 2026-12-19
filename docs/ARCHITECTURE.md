# Architecture Overview

**VeloTransit** separates pure reservation business logic, terminal presentation, and file persistence into clean, loosely coupled C11 modules.

```mermaid
flowchart TD
    Main["src/main.c<br/>CLI flags &amp; menu controller"] --> Engine["src/reservation.c<br/>Pure booking engine (no I/O)"]
    Main --> UI["src/ui.c<br/>ANSI/UTF-8 renderer &amp; safe input"]
    Main --> Storage["src/storage.c<br/>Transactional CSV persistence"]
    UI --> Engine
    Storage --> Engine
    Tests["tests/test_reservation.c<br/>474 unit assertions"] --> Engine
    Tests --> Storage
```

## Module Responsibilities

| Module | Purpose | Dependencies |
| :--- | :--- | :--- |
| `include/reservation.h` / `src/reservation.c` | Defines the required `Seat` struct, initializes 40 coach seats, handles booking, auto-assignment, cancellation, case-insensitive search, occupancy statistics, name normalization, and deterministic FNV-1a PNR codes. | Standard C11 only |
| `include/storage.h` / `src/storage.c` | Saves booked seats to CSV via temp-file replacement (`MoveFileExA` on Windows, `rename` on POSIX). Loads into a staging buffer first so corrupt files never leave half-loaded state. | `reservation.h`, OS file replace |
| `include/ui.h` / `src/ui.c` | Renders box-aligned cards, 2×2 visual seat map, occupancy meters, boarding pass, cancellation receipt, manifest, and analytics. Provides TTY/NO_COLOR detection, Windows VT/UTF-8 setup, and `--ascii` fallback. | `reservation.h`, TTY API |
| `src/main.c` | Parses optional flags (`--demo`, `--no-color`, `--ascii`, `--help`) and drives the interactive menu loop with EOF-safe input handling. | All headers |
| `tests/test_reservation.c` | Standalone dependency-free test runner verifying geometry, boundaries, validation, gap reuse, full coach, search, stats, and corrupt-file rejection. | `reservation.h`, `storage.h` |

## Validation & Safety Invariants

1. **No `scanf` pitfalls**: All interactive reads use `fgets` + `strtol` with overflow (`ERANGE`), trailing-character, empty-line, and truncation checks.
2. **No silent corruption**: Invalid seat numbers, duplicate bookings, cancelling empty seats, control characters, overlong names (>39 chars), and invalid ages (outside `1..120`) are rejected before mutating any `Seat`.
3. **Strict `unsigned char` casts**: Every `<ctype.h>` call casts characters to `unsigned char` to avoid undefined behavior.
4. **Atomic-style persistence**: Saves write to `<file>.tmp` before replacing the target. Loads validate every CSV row in a temporary staging buffer before replacing live coach state.
5. **Zero-warning strict build**: Compiles cleanly under `-std=c11 -O2 -Wall -Wextra -Wpedantic -Werror -Wshadow -Wconversion`.
