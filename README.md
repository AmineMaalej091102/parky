<p align="center">
  <img src="assets/logo.jpg" alt="Parky Logo" width="96" height="96"/>
</p>

<h1 align="center">Parky</h1>

<p align="center">
  <strong>v4.0.0 · Object-oriented desktop parking &amp; services management in C++17 with GTK+&nbsp;3.24, Cairo analytics, binary persistence, and automated GitHub Actions + SonarCloud CI/CD.</strong>
</p>

<p align="center">
  <a href="https://github.com/AmineMaalej091102/parky/actions/workflows/ci.yml"><img alt="GitHub Actions CI" src="https://github.com/AmineMaalej091102/parky/actions/workflows/ci.yml/badge.svg"/></a>
  <a href="https://sonarcloud.io/summary/new_code?id=AmineMaalej091102_parky"><img alt="Quality gate status" src="https://sonarcloud.io/api/project_badges/measure?project=AmineMaalej091102_parky&amp;metric=alert_status"/></a>
  <a href="https://sonarcloud.io/summary/new_code?id=AmineMaalej091102_parky"><img alt="Coverage" src="https://sonarcloud.io/api/project_badges/measure?project=AmineMaalej091102_parky&amp;metric=coverage"/></a>
  <img alt="C++17" src="https://img.shields.io/badge/C%2B%2B-17-00599C?logo=cplusplus&amp;logoColor=white"/>
  <img alt="GTK+ 3.24 + Cairo" src="https://img.shields.io/badge/GTK%2B-3.24%20%2B%20Cairo-4A90D9?logo=gnome&amp;logoColor=white"/>
  <img alt="Docker" src="https://img.shields.io/badge/Docker-enabled-2496ED?logo=docker&amp;logoColor=white"/>
  <img alt="License: MIT" src="https://img.shields.io/badge/License-MIT-10B981"/>
</p>

<p align="center">
  <a href="#visual-preview">Visual Preview</a> ·
  <a href="#core-features">Core Features</a> ·
  <a href="#architecture--project-structure">Architecture</a> ·
  <a href="#engineering-evolution-v100--v400">Evolution Matrix</a> ·
  <a href="#io-benchmark-highlights">Benchmark</a> ·
  <a href="#quick-start">Quick Start</a> ·
  <a href="#cicd--code-quality">CI/CD</a>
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
- **Five real-time KPI cards** refreshed every 2 seconds: Total Users, Total Parkings, Parking Agents, Pending Complaints, and global Occupancy Rate.
- **Native Cairo dual-bar analytics chart** comparing Occupancy % (emerald) against Revenue in TND (navy) per parking.
- **CSV report export** (Occupancy, Capacity, Revenue, Assigned Agent) with one click.
- Separate management panels for Citizens and Parking Agents with centered icon-only actions (Add / Edit / Delete / Assign).
- Full Parking CRUD (name, address, total spots, available spots) plus one-click agent-to-parking assignment.
- Complaint inbox with detail view, resolve and delete actions, and a live Occupancy & Revenue summary table with zebra-striped rows.

### Parking Agent Dashboard
- Color-coded hero card showing the assigned parking name, zone, hourly rate and three live spot counters (Available · Occupied · Total Capacity).
- **Free Spot** / **Spot Occupied** icon-only buttons with immediate binary `data/*.dat` persistence and cross-dashboard sync.
- **Assigned Parking Reservations** table with Approve / Reject actions; status changes reach the Citizen dashboard within 2 seconds.
- **Parking Services** management (Add, Edit, Toggle active/inactive, Delete) in a 240px side panel with TND pricing.
- Issue reporting form forwarded directly to the Admin complaint inbox.

### Citizen Dashboard
- Multi-criteria live search by parking name, address and availability, updating on every keystroke with an inline `N matched` badge.
- **Calendar picker** (`GtkCalendar` modal, pre-filled with today's date) and **clock spinners** (Hour 0–23, Minute 0–55 step 5) for precise booking.
- Booking card with selected parking, optional spot number, an extra-service dropdown populated from the active catalog, and a live **TND tariff estimate**.
- Single **Confirm Booking** action that reserves the spot and optionally attaches a service.
- **My Reservations** table (Parking Name, Spot, Date, Time, Total TND, color-coded Status) with **Cancel Reservation** (Pending only, confirmation required) and 2-second real-time sync.
- **Reviews & Complaints** tab with review submission, complaint reporting, and a community reviews table.
- **Printable HTML receipt export** with professional styling for any reservation.

### Security & UX
- **Strong password enforcement** on registration: at least 8 characters with one uppercase letter, one lowercase letter and one digit.
- **Live strength meter** on the Sign-Up card: an 8px `GtkProgressBar` and a Pango hint label transition Weak → Medium → Strong as the user types.
- Strict input sanitization: pipe `|` and whitespace delimiters rejected from all stored fields.
- Bounds-safe `safeCopy` and `localtime_r` replace unsafe string and time handling.
- Uniform `#1B2A4A` navy header, `#C5D3E6` slate background, role-colored badges, flat `GtkTreeView` cells with zebra striping, working row hover and selection across all dashboards at a fixed **1180 × 740** window.
- All icons use verified Adwaita `-symbolic` names; styling is delivered through an embedded `GtkCssProvider` with no Glade runtime dependency.

---

## Architecture & Project Structure

Parky v4.0.0 is a pure C++17, object-oriented application. `AppContext` owns one `StorageRepository` plus the `AdminService`, `AgentService` and `CitizenService` instances, and the GTK UI is split into focused modules that call those services directly. There is no C bridge and no Glade runtime.

```
parky/
├── include/
│   ├── models.hpp            User, Parking, Reservation, ParkingService, Review, Complaint (+ POD mirrors)
│   ├── storage.hpp           StorageRepository — std::vector-backed, RAII, binary .dat persistence
│   ├── admin_service.hpp     AdminService — CRUD, analytics, CSV export
│   ├── agent_service.hpp     AgentService — spot state, services, reservation approvals
│   ├── citizen_service.hpp   CitizenService — auth, search, booking, reviews, HTML receipt
│   └── ui.hpp / ui_internal.hpp   AppContext and shared UI helpers
├── src/
│   ├── main.cpp              Entry point — storage init and ui_run()
│   ├── ui.cpp                Lean shell: 1180×740 window, session header, view switcher
│   ├── ui_theme.cpp          GtkCssProvider theme and shared widget builders
│   ├── ui_auth.cpp           Sign-In / Sign-Up with live password strength meter
│   ├── ui_admin.cpp          Admin dashboard: 5 tabs, Cairo chart, CSV export
│   ├── ui_agent.cpp          Agent dashboard: 3 tabs, live spot counters
│   ├── ui_citoyen.cpp        Citizen dashboard: booking calendar and HTML receipt
│   ├── storage.cpp           StorageRepository — PKY2 binary .dat and legacy .txt migration
│   ├── admin.cpp             AdminService implementation
│   ├── agent.cpp             AgentService implementation
│   └── citoyen.cpp           CitizenService implementation
├── tests/
│   ├── test_suite.cpp        Headless C++17 assertions for storage and role workflows
│   └── benchmark.cpp         5,000-record ASCII .txt vs binary .dat I/O benchmark
├── .github/workflows/ci.yml  GitHub Actions: build, test, bench, coverage, cppcheck, Docker, SonarCloud
├── data/                     Runtime .dat files; legacy .txt files migrate automatically
├── assets/                   logo.jpg
├── docs/                     UI, GitHub Actions and SonarCloud screenshots
├── Dockerfile                Ubuntu 22.04 + libgtk-3-dev + Adwaita icons + cppcheck + python3
├── docker-compose.yml        X11 volume mount for WSLg / Linux GUI forwarding
├── sonar-project.properties  SonarCloud project and coverage settings
└── Makefile                  C++17 build plus headless test, bench and coverage targets
```

### Data Model

```
StorageRepository  (std::vector-backed, RAII, binary .dat persistence)
│
├── std::vector<User>            id · name · password · email · role · assignedParkingId · avatarPath
├── std::vector<Parking>         id · name · address · totalSpots · availableSpots · status
├── std::vector<Reservation>     id · citizenId · parkingId · date · time · spotNumber · status
├── std::vector<ParkingService>  id · name · description · price · status
├── std::vector<Review>          id · citizenId · parkingId · rating · comment
└── std::vector<Complaint>       id · citizenId · subject · description · status
```

Collections grow dynamically as `std::vector`s and are released automatically through RAII, with no manual `free()` calls. Persistence uses six versioned binary files (`data/users.dat`, `data/parkings.dat`, and others) read and written with `fwrite` and `fread`. Each file carries a `PKY2` magic header, a format version and a record count. When no v2 store exists, `StorageRepository::init()` imports legacy v1 text records and saves them in binary form.

---

## Engineering Evolution: v1.0.0 → v4.0.0

| Dimension | **v1.0.0 · Legacy Baseline** | **v2.0.0 · Systems & Binary Engine** | **v3.0.0 · Modern Modular UI & Business Analytics** | **v4.0.0 · Object-Oriented C++17 & Cloud CI/CD** |
|---|---|---|---|---|
| **Language** | Procedural C99 | Procedural C99 | Procedural C99 | **Object-Oriented C++17** (`g++ -std=c++17 -Wall -Wextra`) |
| **Platform & UI toolkit** | Ubuntu 18.04, GTK+ 2.24, Glade | Ubuntu 18.04, GTK+ 2.24, Glade | **Ubuntu 22.04, full migration to GTK+ 3.24 + native `GtkCssProvider` CSS styling** | **Ubuntu 22.04, GTK+ 3.24 + Cairo, pure programmatic UI** |
| **Architecture** | Procedural, monolithic `ui.c` | Modular C business modules | **Modular UI architecture** (`ui_*.c` shared internals) | **`StorageRepository`, `AdminService`, `AgentService`, `CitizenService`** behind `AppContext` |
| **Persistence & I/O** | ASCII `.txt` | **Binary `.dat` serialization (`2.5×–3.3×` faster I/O)** | Binary `.dat`, measured 2.5× faster I/O | Binary `.dat` (`PKY2` magic, version, record count) |
| **Memory management** | Fixed-size static arrays (`MAX_*`) | **Dynamic heap memory (`malloc` / `realloc` / `free`)** | Heap allocation with explicit cleanup | **`std::vector` + RAII**, no manual `free()` |
| **Analytics & export** | — | — | **Cairo dual-bar analytics chart (`Occupancy %` & `Revenue TND`)**, **Admin CSV report export**, **Citizen printable HTML receipt generator** | Same analytics and exports driven by the service layer |
| **Testing & QA** | Manual GUI testing | **Headless unit tests & benchmarks** | Headless tests plus Cairo chart validation | Headless C++17 suite + 5,000-record benchmark + `gcovr` coverage |
| **CI/CD & quality** | — | — | — | **Automated GitHub Actions CI/CD**, **`gcovr` code coverage (`88.4%`)**, **SonarQube Cloud Quality Gate Passed (0 Security Issues, Rating A)** |
| **Safety hardening** | Bounded static buffers | Manual bounds checks | Bounds checks in C modules | **`localtime_r`, bounds-safe `safeCopy`**, no raw C string bridge |

**Release narrative**

- **v1.0.0 — Legacy Baseline:** the authentic starting point: procedural C99, GTK+ 2.24, ASCII `.txt` persistence and fixed-size static arrays.
- **v2.0.0 — Systems & Binary Engine:** binary `.dat` serialization (`2.5×–3.3×` faster I/O), dynamic heap memory (`malloc` / `realloc` / `free`), and the first headless unit tests and benchmarks.
- **v3.0.0 — Modern Modular UI & Business Analytics:** Ubuntu 22.04 with a full migration to GTK+ 3.24 and native `GtkCssProvider` CSS, a modular UI architecture, a Cairo dual-bar analytics chart (Occupancy % & Revenue TND), Admin CSV report export, and a Citizen printable HTML receipt generator.
- **v4.0.0 — Object-Oriented C++17 & Cloud CI/CD:** full refactoring into C++17 OOP (`StorageRepository`, `AdminService`, `AgentService`, `CitizenService`, `std::vector`, RAII, `localtime_r`, bounds-safe `safeCopy`), automated GitHub Actions CI/CD, `gcovr` coverage at **88.4%**, and a **SonarQube Cloud Quality Gate Passed** result with **0 Security Issues** and **Rating A**.

---

## I/O Benchmark Highlights

`tests/benchmark.cpp` serializes **5,000 parking records and 5,000 reservation records** and compares the two persistence strategies used across the project's history:

| Format | Serialization time | Combined file size |
|---|---:|---:|
| ASCII `.txt` | ~**2.68 ms** | ~**466 KB** |
| Binary `.dat` | ~**1.07 ms** (**2.5× faster I/O**) | ~**1.78 MB** |

The binary path writes fixed-size structs directly with `fwrite` and reads them back with `fread`, so record throughput is high and there is **zero parsing** on load. The cost is that every record reserves fixed-width character arrays and struct padding even when most bytes are unused, which is why the `.dat` files are larger. The ASCII path stores only the characters and delimiters each value needs, producing compact text files, but every field must be formatted on write and parsed on read. This is the real engineering trade-off captured by the benchmark: **compact text storage versus zero-parsing struct throughput**. The v2 systems rewrite reported `2.5×–3.3×` faster binary I/O depending on hardware and dataset shape; the current recorded run is **2.5×**.

Run it yourself:

```bash
make bench
```

---

## Quick Start

### Prerequisites

Parky targets **Ubuntu 22.04 with GTK+ 3.24**. The Docker image bundles every dependency, so no local GTK installation is needed on the host.

### Option A — Docker + GUI (Recommended)

#### Linux

```bash
xhost +local:docker
docker compose build
docker compose run --rm parky bash -c "make && ./parky"
```

#### Windows (WSLg or VcXsrv / XLaunch)

1. Install [VcXsrv](https://sourceforge.net/projects/vcxsrv/) and launch **XLaunch** with *Multiple windows* → *Start no client* → tick **Disable access control** → Finish.
2. Find your host IP (`ipconfig`, look for the WSL adapter, for example `172.x.x.x`).
3. Build and run:

   ```bash
   docker compose build
   DISPLAY=<host-ip>:0.0 docker compose run --rm parky bash -c "make && ./parky"
   ```

   With WSLg, `DISPLAY` is provided automatically:

   ```bash
   docker compose run --rm parky bash -c "make && ./parky"
   ```

### Option B — Native Build (Ubuntu 22.04)

```bash
sudo apt-get update
sudo apt-get install g++ make pkg-config libgtk-3-dev libcairo2-dev
make
./parky
```

### Build, Test & Coverage

```bash
make            # build the GTK+ application
make test       # run the headless C++17 test suite
make bench      # run the 5,000-record I/O benchmark
make coverage   # gcovr → coverage.xml (SonarQube Generic Coverage)
```

The `make coverage` target excludes compiler-generated throw and unreachable branches (`--exclude-throw-branches --exclude-unreachable-branches`) so C++ exception and destructor edges do not distort branch coverage.

---

## Demo Credentials

On first run, Parky creates a demo dataset and stores it in binary `data/*.dat` files. Existing v1 `data/*.txt` records are imported automatically when no binary files exist. The seeded credentials are listed below; they do not meet the strong-password policy, which applies to new registrations.

| Role | Email | Password |
|---|---|---|
| Admin | `admin@parky.local` | `admin` |
| Parking Agent | `sami@parky.tn` | `agent123` |
| Parking Agent | `nadia@parky.tn` | `agent123` |
| Citizen | `yasmine@demo.tn` | `citizen123` |
| Citizen | `karim@demo.tn` | `citizen123` |

> **Note:** These passwords intentionally do not meet the strong-password policy, which applies only to **new registrations** through the Sign-Up form. Seeded accounts sign in normally.

The generated demo dataset includes **12 parking lots**, **5 agents**, **8 citizens**, **18 reservations** (Pending / Approved / Completed / Rejected), **6 services**, **10 reviews**, and **8 complaints**.

---

## CI/CD & Code Quality

Automation runs on **GitHub Actions** (`.github/workflows/ci.yml`) across three jobs:

1. **`build-and-test`** (`ubuntu-22.04`) — installs `g++`, `make`, `pkg-config`, `libgtk-3-dev`, `cppcheck` and `gcovr`; runs `make clean && make` and fails on any compiler warning under `-Wall -Wextra`; executes the headless `make test` suite and `make bench` benchmark; generates `coverage.xml` with `make coverage`; then runs `cppcheck` (warning, style, performance, portability) and converts the XML report to SonarCloud's Generic Issue Data JSON.
2. **`docker-verify`** — builds the `Dockerfile` (`docker build -t parky:ci .`) to guarantee container reproducibility.
3. **`sonarcloud`** — downloads the cppcheck and coverage artifacts and runs `SonarSource/sonarqube-scan-action@v4` against `https://sonarcloud.io`, authenticating with the `SONAR_TOKEN` secret.

### Quality Snapshot — v4.0.0

| Metric | Result |
|---|---|
| SonarQube Cloud Quality Gate | **Passed** |
| Security Issues | **0** |
| Maintainability / Reliability Rating | **A** |
| Unit-test code coverage (`gcovr`) | **88.4%** |
| Compiler warnings (`-Wall -Wextra`) | **0** |
| Docker image build | **Verified in CI** |

![SonarCloud Quality Gate](docs/sonarqube-quality-gate.png)

![GitHub Actions Pipeline](docs/githubactions-pipeline.png)

---

## License

MIT © 2026 Amine Maalej — see [LICENSE](LICENSE).
