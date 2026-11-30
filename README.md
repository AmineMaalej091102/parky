<p align="center">
  <img src="assets/logo.jpg" alt="Parky Logo" width="96" height="96"/>
</p>

<h1 align="center">Parky</h1>

<p align="center">
  <strong>v4.0.0 · A modern object-oriented desktop parking & services management system built in C++17 with GTK+&nbsp;3.24, Cairo graphics, and binary persistence — featuring three role-based dashboards (Admin, Agent, Citizen), real-time analytics, CSV/HTML export, and an automated GitHub Actions + SonarCloud CI/CD pipeline.</strong>
</p>

<p align="center">
  <img alt="GitHub Actions CI" src="https://github.com/AmineMaalej091102/parky/actions/workflows/ci.yml/badge.svg"/>
  <img alt="SonarCloud Quality Gate" src="https://sonarcloud.io/api/project_badges/measure?project=AmineMaalej091102_parky&metric=alert_status"/>
  <img alt="C++17" src="https://img.shields.io/badge/C%2B%2B-17-00599C?logo=cplusplus&logoColor=white"/>
  <img alt="GTK+ 3.24 + Cairo" src="https://img.shields.io/badge/GTK%2B-3.24%20%2B%20Cairo-4A90D9?logo=gnome&logoColor=white"/>
  <img alt="Docker" src="https://img.shields.io/badge/Docker-enabled-2496ED?logo=docker&logoColor=white"/>
  <img alt="License: MIT" src="https://img.shields.io/badge/License-MIT-10B981"/>
</p>

---

## Visual Preview

| Login · Live Password Strength | Admin Analytics & CRUD |
|:---:|:---:|
| ![Login](docs/screen-login.png) | ![Admin](docs/screen-admin.png) |

| Agent Real-Time Spot Management | Citizen Search, Booking & Tariff |
|:---:|:---:|
| ![Agent](docs/screen-agent.png) | ![Citizen](docs/screen-citoyen.png) |

| Printable HTML Parking Receipt |
|:---:|
| ![Receipt](docs/screen-receipt.png) |

---

## Core Features

### Admin Dashboard
- **Five real-time KPI cards** updated every 2 seconds: Total Users, Total Parkings, Parking Agents, Pending Complaints, and global Occupancy Rate.
- **Native Cairo dual-bar analytics chart** comparing Occupancy % (emerald) vs Revenue in TND (navy) per parking.
- **CSV report export** (Occupancy, Capacity, Revenue, Assigned Agent) with one click.
- Separate management panels for Citizens and Parking Agents with centered icon-only action buttons (Add / Edit / Delete / Assign) in a clean horizontal layout.
- Full Parking CRUD (name, address, total spots, available spots) and one-click agent-to-parking assignment.
- Complaint inbox with detail view, resolve, and delete actions; live Occupancy & Revenue summary table with zebra-striped rows.

### Parking Agent Dashboard
- Color-coded hero card showing assigned parking name, zone, hourly rate, and three live spot counters (Available · Occupied · Total Capacity).
- **Free Spot** / **Spot Occupied** icon-only buttons with immediate binary `data/*.dat` persistence and cross-dashboard sync.
- **Assigned Parking Reservations** table (~76% window width) with Approve / Reject actions; status changes reflect in the Citizen dashboard within 2 seconds.
- **Parking Services** management (Add, Edit, Toggle active/inactive, Delete) in a 240px side panel; TND pricing.
- Issue reporting form forwarded directly to the Admin complaint inbox.

### Citizen Dashboard
- Multi-criteria live search: filter by parking name, address, and availability — results update on every keystroke with an inline `N matched` badge.
- **Calendar picker** (`GtkCalendar` modal, pre-filled with today's date) and **clock spinners** (Hour 0–23, Minute 0–55 step 5) for precise booking.
- Booking card shows selected parking name, optional spot number, extra service dropdown (populated dynamically from active service catalog), and a live **TND tariff estimate**.
- Single **Confirm Booking** button reserves the spot and optionally attaches a service in one action.
- **My Reservations** table: Parking Name, Spot, Date, Time, Total TND, color-coded Status — with **Cancel Reservation** (Pending only, requires confirmation) and 2-second real-time sync.
- **Reviews & Complaints** tab: Submit Review (parking dropdown, 1–5 star spinner, comment), Report Complaint (subject + description), and Community Reviews table.
- **Printable HTML receipt export** with professional styling for any reservation.

### Security & UX
- **Strong password enforcement** on registration: ≥ 8 characters containing at least one uppercase letter, one lowercase letter, and one digit.
- **Live strength meter** on the Sign-Up card: an 8px `GtkProgressBar` and a Pango hint label transition Weak → Medium → Strong in real time as the user types.
- Strict input sanitization: pipe `|` and whitespace delimiters rejected from all stored fields.
- Uniform `#1B2A4A` navy header, `#C5D3E6` slate background, consistent role-colored badges, flat `GtkTreeView` cells with zebra striping (white `#FFFFFF` / soft gray `#EEF3F9`), working row hover (`#E2E8F0`) and selection (`#DBEAFE` / `#0F172A`) across all three dashboards at a fixed **1180 × 740** window.
- All icons use verified Adwaita `-symbolic` names; CSS delivered via embedded `GtkCssProvider` — no Glade runtime dependency.

---

## Project Structure

```
parky/
├── src/
│   ├── main.cpp            Entry point — owns AppContext, storage init, ui_run()
│   ├── ui.cpp              Lean shell: 1180x740 window, session header, view switcher
│   ├── ui_theme.cpp        GTK+ 3 CSS (GtkCssProvider) + shared widget builders
│   ├── ui_auth.cpp         Sign-In / Sign-Up + password strength meter
│   ├── ui_admin.cpp        Admin dashboard (5 tabs, Cairo chart, CSV export)
│   ├── ui_agent.cpp        Agent dashboard (3 tabs, live spot counters)
│   ├── ui_citoyen.cpp      Citizen dashboard (booking, HTML receipt)
│   ├── storage.cpp         StorageRepository — PKY2 binary .dat + legacy .txt migration
│   ├── admin.cpp           AdminService — user/agent/parking CRUD, analytics, CSV
│   ├── agent.cpp           AgentService — spot counters, services, reservations
│   └── citoyen.cpp         CitizenService — auth, search, booking, reviews, receipt
├── include/
│   ├── models.hpp          C++17 model: User, Parking, Reservation, ParkingService, Review, Complaint
│   ├── storage.hpp         StorageRepository (std::vector-backed, RAII)
│   ├── admin_service.hpp / agent_service.hpp / citizen_service.hpp
│   └── ui.hpp / ui_internal.hpp   AppContext (owns repository + services) and UI helpers
├── tests/
│   ├── test_suite.cpp      21 headless C++17 checks for storage and role workflows
│   └── benchmark.cpp       ASCII .txt vs binary .dat I/O benchmark
├── .github/workflows/ci.yml  GitHub Actions: build, test, bench, cppcheck, Docker, SonarCloud
├── data/                   Runtime .dat files; legacy .txt files migrate automatically
├── assets/                 logo.jpg
├── docs/                   UI, GitHub Actions, and SonarCloud quality gate screenshots
├── Dockerfile              Ubuntu 22.04 + libgtk-3-dev + Adwaita icons + cppcheck + python3
├── docker-compose.yml      X11 volume mount for WSLg / Linux GUI forwarding
├── sonar-project.properties  SonarCloud project and external issue report settings
└── Makefile                C++17 build plus headless `make test` and `make bench`
```

---

## Quick Start

### Prerequisites
Parky runs on **Ubuntu 22.04 with GTK+ 3.24**. The Docker image bundles everything; no local GTK install is needed on the host.

### Option A — Docker + GUI (Recommended)

#### Windows (WSLg or VcXsrv / XLaunch)

1. Install [VcXsrv](https://sourceforge.net/projects/vcxsrv/) and launch **XLaunch** with  
   *Multiple windows* → *Start no client* → tick **Disable access control** → Finish.

2. Find your host IP (`ipconfig`, look for the WSL adapter, e.g. `172.x.x.x`).

3. Build the image (Ubuntu 22.04 + GTK3, no Glade compilation needed):
   ```bash
   docker compose build
   ```

4. Run:
   ```bash
   DISPLAY=<host-ip>:0.0 docker compose run --rm parky bash -c "make && ./parky"
   ```
   Or set `DISPLAY` inside `docker-compose.yml` and simply run:
   ```bash
   docker compose run --rm parky bash -c "make && ./parky"
   ```

#### Linux
```bash
xhost +local:docker
docker compose run --rm parky bash -c "make && ./parky"
```

### Option B — Native Build (Ubuntu 22.04)
```bash
sudo apt-get update
sudo apt-get install g++ make pkg-config libgtk-3-dev libcairo2-dev
make
./parky
```

---

## Demo Credentials

On first run, Parky creates a demo dataset and stores it in binary `data/*.dat` files. Existing v1 `data/*.txt` records are imported automatically when no binary files exist. Seeded account credentials are listed below; they do not meet the strong-password policy, which applies to new registrations.

| Role | Email | Password |
|---|---|---|
| Admin | `admin@parky.local` | `admin` |
| Parking Agent | `sami@parky.tn` | `agent123` |
| Parking Agent | `nadia@parky.tn` | `agent123` |
| Citizen | `yasmine@demo.tn` | `citizen123` |
| Citizen | `karim@demo.tn` | `citizen123` |

> **Note:** These passwords intentionally do not meet the new strong-password policy, which applies only to **new registrations** via the Sign-Up form. Existing seeded accounts sign in normally.

The generated demo dataset includes **12 parking lots**, **5 agents**, **8 citizens**, **18 reservations** (Pending / Approved / Completed / Rejected), **6 services**, **10 reviews**, and **8 complaints**.

---

## Data Model

The v4.0.0 backend is fully object-oriented C++17. `AppContext` owns a single `StorageRepository` plus the `AdminService`, `AgentService`, and `CitizenService` instances, which all operate on that repository.

```
StorageRepository  (std::vector-backed, RAII, binary .dat persistence)
│
├── std::vector<User>          id · name · password · email · role · assignedParkingId · avatarPath
├── std::vector<Parking>       id · name · address · totalSpots · availableSpots · status
├── std::vector<Reservation>   id · citizenId · parkingId · date · time · spotNumber · status
├── std::vector<ParkingService> id · name · description · price · status
├── std::vector<Review>        id · citizenId · parkingId · rating · comment
└── std::vector<Complaint>     id · citizenId · subject · description · status
```

Collections grow dynamically as `std::vector`s and are released automatically via RAII — no manual `free()` calls. Persistence uses six versioned binary files (`data/users.dat`, `data/parkings.dat`, and others) written and read with `fwrite` and `fread`. Each file has a `PKY2` magic header, format version, and record count. When a v2 binary store is not present, `StorageRepository::init()` imports legacy v1 text records and saves them in binary format.

---

## Architecture Evolution: v1.0.0 → v4.0.0

| Area | v1.0.0 (Legacy Baseline) | v2.0.0 (Systems & CI/CD) | v3.0.0 (Modern Modular UI) | v4.0.0 (C++17 OOP & Cloud CI/CD) |
|---|---|---|---|---|
| **Language** | Procedural C99 | Procedural C99 | Procedural C99 | **Object-Oriented C++17** |
| **OS / Toolchain** | Ubuntu 18.04, GCC, GTK+ 2.24 | Ubuntu 18.04, GCC, GTK+ 2.24 | Ubuntu 22.04, GCC, GTK+ 3.24 | **Ubuntu 22.04, G++, GTK+ 3.24 + Cairo** |
| **UI Framework** | GTK+ 2 + Glade (.glade runtime) | GTK+ 2 + Glade (.glade runtime) | Pure GTK+ 3.24 programmatic UI | **Pure GTK+ 3.24 programmatic UI (C++17)** |
| **UI Architecture** | Monolithic `src/ui.c` | Monolithic `src/ui.c` | Modular `ui_*.c` sharing `ui_internal.h` | **Modular `ui_*.cpp`; `AppContext` owns repository + services** |
| **Business Logic** | Inline in `ui.c` | `admin.c` / `agent.c` / `citoyen.c` | Same C modules | **`AdminService` / `AgentService` / `CitizenService` on `StorageRepository&`** |
| **Persistence** | Whitespace ASCII `.txt` | Binary `.dat` (PKY2 magic, version, count) | Binary `.dat`; 2.5× faster I/O | **Binary `.dat`; `std::vector` + RAII, no C bridge** |
| **Memory Management** | Fixed static arrays (`MAX_*`) | Heap `malloc`/`realloc`/`free` | Heap, `storage_cleanup()` | **RAII `std::vector`, automatic cleanup** |
| **Testing & QA** | Manual GUI testing | 22 headless C checks + benchmarks | Same + Cairo chart validation | **21 headless C++17 checks + benchmark, cppcheck → SonarCloud** |
| **CI/CD** | — | Jenkins + SonarQube | Jenkins + SonarQube | **GitHub Actions + SonarCloud (build, test, bench, Docker, scan)** |
| **Analytics & Export** | — | — | Cairo chart, CSV, HTML receipt | **Same, driven by service-layer analytics** |

---

## I/O Benchmark Results

Serialization measurements for **5,000 parking and 5,000 reservation records**:

| Format | Serialization time | Combined file size |
|---|---:|---:|
| ASCII `.txt` | 2.68 ms | 466 KB |
| Binary `.dat` | 1.07 ms (**2.5× faster I/O**) | 1.78 MB |

The binary format writes fixed-size records directly, avoiding text parsing and formatting. That delivers higher throughput, but each record includes fixed-width character arrays and struct padding even when most bytes are unused. The text format stores only the characters and delimiters needed for each value, so it is more compact while requiring conversion during reads and writes. These figures show the measured speed-versus-size trade-off for this dataset.

---

## CI/CD & Code Quality

Automation runs on **GitHub Actions** (`.github/workflows/ci.yml`) across three jobs:

1. **`build-and-test`** (`ubuntu-22.04`) — installs `g++`, `make`, `pkg-config`, `libgtk-3-dev`, and `cppcheck`; runs `make clean && make` and fails on any compiler warning under `-Wall -Wextra`; executes the headless `make test` suite and `make bench` benchmark; then runs `cppcheck` (warning, style, performance, portability) and converts the XML report to SonarCloud's Generic Issue Data JSON, uploaded as a build artifact.
2. **`docker-verify`** — builds the `Dockerfile` (`docker build -t parky:ci .`) to guarantee container reproducibility.
3. **`sonarcloud`** — downloads the cppcheck artifact and runs `SonarSource/sonarqube-scan-action@v4` against `https://sonarcloud.io`, authenticating with the `SONAR_TOKEN` secret and blocking on scan failure when the token is configured.

The SonarCloud quality gate status **Failed** and reports **75 Issues, and 1.0% Duplications**.

![SonarCloud Quality Gate](docs/sonarqube-quality-gate.png)

![GitHub Actions Pipeline](docs/githubactions-pipeline.png)

---

## License

MIT © 2026 Amine Maalej — see [LICENSE](LICENSE).