<p align="center">
  <img src="assets/logo.jpg" alt="Parky Logo" width="96" height="96"/>
</p>

<h1 align="center">Parky</h1>

<p align="center">
  <strong>v3.0.0 · A modern modular desktop parking & services management system built in C99 with GTK+&nbsp;3.24, Cairo graphics, and binary persistence — featuring three role-based dashboards (Admin, Agent, Citizen), real-time analytics, CSV/HTML export, and a Docker + Jenkins CI/CD pipeline.</strong>
</p>

<p align="center">
  <img alt="C99" src="https://img.shields.io/badge/C-C99-blue?logo=c&logoColor=white"/>
  <img alt="GTK+ 3.24" src="https://img.shields.io/badge/GTK%2B-3.24-4A90D9?logo=gnome&logoColor=white"/>
  <img alt="Cairo Graphics" src="https://img.shields.io/badge/Cairo-1.16-00C48C?logo=cairo&logoColor=white"/>
  <img alt="Ubuntu 22.04" src="https://img.shields.io/badge/Ubuntu-22.04-E95420?logo=ubuntu&logoColor=white"/>
  <img alt="Docker" src="https://img.shields.io/badge/Docker-enabled-2496ED?logo=docker&logoColor=white"/>
  <img alt="Jenkins CI" src="https://img.shields.io/badge/Jenkins-CI-D24939?logo=jenkins&logoColor=white"/>
  <img alt="SonarQube Quality Gate Passed" src="https://img.shields.io/badge/SonarQube-Quality%20Gate%20Passed-4E9BCD?logo=sonarqube&logoColor=white"/>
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
│   ├── main.c            Entry point — storage init, ui_run()
│   ├── ui.c              Lean shell: 1180x740 window, session header, view switcher
│   ├── ui_theme.c        GTK+ 3 CSS (GtkCssProvider) + shared widget builders
│   ├── ui_auth.c         Sign-In / Sign-Up + password strength meter
│   ├── ui_admin.c        Admin dashboard (5 tabs, Cairo chart, CSV export)
│   ├── ui_agent.c        Agent dashboard (3 tabs, live spot counters)
│   ├── ui_citoyen.c      Citizen dashboard (booking, HTML receipt)
│   ├── admin.c           Admin CRUD logic
│   ├── agent.c           Agent reservation & service logic
│   ├── citoyen.c         Citizen registration, filtering, booking, reviews
│   └── storage.c         PKY2 binary .dat serialization and legacy .txt migration
├── include/
│   ├── models.h          Shared structs: User, Parking, Reservation, Service, Review, Complaint
│   ├── admin.h / agent.h / citoyen.h / storage.h / ui.h / ui_internal.h
├── tests/
│   ├── test_suite.c      22 headless C tests for storage and role workflows
│   └── benchmark.c       ASCII .txt vs binary .dat I/O benchmark
├── data/                 Runtime .dat files; legacy .txt files migrate automatically
├── assets/               logo.jpg
├── docs/                 UI, Jenkins pipeline, and SonarQube quality gate screenshots
├── Dockerfile            Ubuntu 22.04 + libgtk-3-dev + Adwaita icons + cppcheck + python3
├── docker-compose.yml    X11 volume mount for WSLg / Linux GUI forwarding
├── Jenkinsfile           Docker build, strict compile, tests, cppcheck, SonarQube gate
├── sonar-project.properties  SonarQube project and external issue report settings
└── Makefile              C99 build plus headless `make test` and `make bench`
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
sudo apt-get install gcc libgtk-3-dev pkg-config libcairo2-dev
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

```
ParkyData (heap-allocated collections with tracked counts and capacities)
│
├── User[]          id · name · password · email · role · assignedParkingId · avatarPath
├── Parking[]       id · name · address · totalSpots · availableSpots · status
├── Reservation[]   id · citizenId · parkingId · date · time · spotNumber · status
├── Service[]       id · name · description · price · status
├── Review[]        id · citizenId · parkingId · rating · comment
└── Complaint[]     id · citizenId · subject · description · status
```

Each collection grows on the heap and tracks its current count and capacity. `storage_cleanup()` releases all collection buffers at application exit. Persistence uses six versioned binary files (`data/users.dat`, `data/parkings.dat`, and others) written and read with `fwrite` and `fread`. Each file has a `PKY2` magic header, format version, and record count. When a v2 binary store is not present, `storage_init()` imports legacy v1 text records and saves them in binary format.

---

## Architecture Evolution: v1.0.0 → v2.0.0 → v3.0.0

| Area | v1.0.0 (Legacy Baseline) | v2.0.0 (Systems & CI/CD Upgrade) | v3.0.0 (Modern Modular UI & Business Analytics) |
|---|---|---|---|
| **OS / Toolchain** | Ubuntu 18.04, GCC, GTK+ 2.24 | Ubuntu 18.04, GCC, GTK+ 2.24 | **Ubuntu 22.04, GCC, GTK+ 3.24 + GtkCssProvider** |
| **UI Framework** | GTK+ 2 + Glade (.glade runtime) | GTK+ 2 + Glade (.glade runtime) | **Pure GTK+ 3.24 programmatic UI, no Glade dependency** |
| **UI Architecture** | Monolithic `src/ui.c` | Monolithic `src/ui.c` | **Modular: `ui_theme.c`, `ui_auth.c`, `ui_admin.c`, `ui_agent.c`, `ui_citoyen.c` sharing `ui_internal.h`** |
| **Persistence** | Whitespace-delimited ASCII `.txt` | Binary `.dat` (PKY2 magic, version, count); auto-import v1 text | Binary `.dat` (same v2 format); 2.5× faster I/O |
| **Memory Management** | Fixed-size static arrays (`MAX_*`) | Heap-allocated, resizable (`malloc`/`realloc`/`free`) | Heap-allocated, resizable; `storage_cleanup()` |
| **Testing & QA** | Manual GUI testing | 22 headless C checks (`make test`), benchmarks (`make bench`), cppcheck → SonarQube | Same + Cairo chart validation |
| **Analytics & Export** | — | — | **Cairo dual-bar chart (Occupancy % / Revenue TND), Admin CSV export, Citizen HTML receipt** |
| **Table Rendering** | Basic GTK+ 2 lists | Basic GTK+ 2 lists | **Zebra-striped flat rows, cell-background column, hover/selection, horizontal grid lines** |
| **Button Styling** | Text + icon buttons | Text + icon buttons | **Icon-only centered action buttons with tooltips, flat treeview headers** |
| **Agent Layout** | Fixed | Fixed | **Left tables ~76% width, right sidebars 240px, wrapped labels** |

---

## I/O Benchmark Results

Serialization measurements for **5,000 parking and 5,000 reservation records**:

| Format | Serialization time | Combined file size |
|---|---:|---:|
| ASCII `.txt` | 2.68 ms | 466 KB |
| Binary `.dat` | 1.07 ms (**2.5× faster I/O**) | 1.78 MB |

The binary format writes fixed-size C structs directly, avoiding text parsing and formatting. That delivers higher throughput, but each record includes fixed-width character arrays and struct padding even when most bytes are unused. The text format stores only the characters and delimiters needed for each value, so it is more compact while requiring conversion during reads and writes. These figures show the measured speed-versus-size trade-off for this dataset.

---

## CI/CD & Code Quality

The declarative Jenkins pipeline uses the local Linux agent's Docker daemon to build `parky-ci:latest`; it does not require Docker-in-Docker. The pipeline compiles with `-Wall -Wextra`, runs the headless unit suite and benchmark, then runs `cppcheck` with warning, style, performance, and portability checks. An inline Python converter maps cppcheck XML findings to SonarQube's built-in Generic Issue Data JSON format, so the import does not require a third-party plugin.

The SonarScanner container connects to the configured `SONAR_HOST_URL` over host networking, authenticates with the Jenkins `SONAR_TOKEN` credential, and waits for the quality gate. The displayed gate snapshot reports **0 Bugs, 0 Vulnerabilities, and 0.0% Duplications**.

![SonarQube Quality Gate](docs/sonarqube-quality-gate.png)

![Jenkins Pipeline](docs/jenkins-pipeline.png)

---

## License

MIT © 2026 Amine Maalej — see [LICENSE](LICENSE).