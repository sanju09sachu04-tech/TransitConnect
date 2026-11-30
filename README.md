# TransitConnect — Public Transport Missed-Connection Risk Simulator

TransitConnect is a C++17 and Qt6 desktop application backed by SQLite (`database/transitconnect.db`) for managing public transport stops, routes, and timetables, planning direct and transfer journeys, and simulating connection delay risks.

## Features & Modules

- **Dashboard:** Live summary cards for bus stops, routes, scheduled trips, and simulations broken down by risk tier (Low, Medium, High), an overall risk distribution pie chart, and recent simulation activity.
- **Bus Stops:** Create, view, edit, and delete transit stops.
- **Bus Routes:** Manage route codes, names, origin/destination stops, and active status with validation.
- **Timetable:** Schedule bus trips (`bus_trips`), search schedules, edit entries, and export timetable records to CSV.
- **Journey Planner:** Search direct and single-transfer journeys between stops (including time-of-day matching for `Daily` trips) and view alternative connections at transfer stops.
- **Risk Simulator:** Select a first bus and valid connecting bus from its arrival stop, simulate expected delays and transfer buffers against configurable thresholds, and persist results to SQLite.
- **Simulation History:** Review stored simulation runs, filter/refresh records, and export simulation history to CSV.
- **Analytics:** Visualize overall risk distribution alongside route-level risk breakdown bar charts and a transfer-stop bottleneck summary table.
- **Settings:** Configure default transfer buffer times and Low/Medium/High risk threshold boundaries.

## Tech Stack

- **Language:** C++17
- **GUI & Charts:** Qt 6 (`Widgets`, `Sql`, `Charts`)
- **Database:** SQLite (`QSQLITE`)
- **Build System:** CMake & Ninja

## Build & Run (WSL / Linux)

1. Install Qt 6 development packages (if not already installed):
   ```bash
   sudo apt update
   sudo apt install -y build-essential cmake ninja-build qt6-base-dev qt6-charts-dev libsqlite3-dev