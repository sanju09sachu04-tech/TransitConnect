
PRAGMA foreign_keys = ON;

CREATE TABLE IF NOT EXISTS bus_stops (
    stop_id INTEGER PRIMARY KEY AUTOINCREMENT,
    stop_name TEXT NOT NULL,
    city TEXT NOT NULL,
    description TEXT DEFAULT '',
    UNIQUE(stop_name, city)
);

CREATE TABLE IF NOT EXISTS bus_routes (
    route_id INTEGER PRIMARY KEY AUTOINCREMENT,
    route_code TEXT NOT NULL UNIQUE,
    route_name TEXT NOT NULL,
    source_stop_id INTEGER NOT NULL,
    destination_stop_id INTEGER NOT NULL,
    is_active INTEGER NOT NULL DEFAULT 1
        CHECK(is_active IN (0, 1)),

    FOREIGN KEY(source_stop_id)
        REFERENCES bus_stops(stop_id),

    FOREIGN KEY(destination_stop_id)
        REFERENCES bus_stops(stop_id),

    CHECK(source_stop_id <> destination_stop_id)
);

CREATE TABLE IF NOT EXISTS bus_trips (
    trip_id INTEGER PRIMARY KEY AUTOINCREMENT,
    route_id INTEGER NOT NULL,
    service_number TEXT NOT NULL,
    departure_stop_id INTEGER NOT NULL,
    destination_stop_id INTEGER NOT NULL,
    departure_datetime TEXT NOT NULL,
    arrival_datetime TEXT NOT NULL,
    operating_days TEXT NOT NULL DEFAULT 'Daily',
    description TEXT DEFAULT '',

    FOREIGN KEY(route_id)
        REFERENCES bus_routes(route_id),

    FOREIGN KEY(departure_stop_id)
        REFERENCES bus_stops(stop_id),

    FOREIGN KEY(destination_stop_id)
        REFERENCES bus_stops(stop_id),

    CHECK(departure_stop_id <> destination_stop_id),
    CHECK(arrival_datetime > departure_datetime)
);

CREATE TABLE IF NOT EXISTS simulations (
    simulation_id INTEGER PRIMARY KEY AUTOINCREMENT,
    analysis_datetime TEXT NOT NULL,
    first_trip_id INTEGER,
    connecting_trip_id INTEGER,
    expected_delay INTEGER NOT NULL,
    transfer_buffer INTEGER NOT NULL,
    available_minutes INTEGER NOT NULL,
    remaining_minutes INTEGER NOT NULL,
    risk_category TEXT NOT NULL
        CHECK(risk_category IN ('Low', 'Medium', 'High')),
    recommendation TEXT NOT NULL,

    FOREIGN KEY(first_trip_id)
        REFERENCES bus_trips(trip_id)
        ON DELETE SET NULL,

    FOREIGN KEY(connecting_trip_id)
        REFERENCES bus_trips(trip_id)
        ON DELETE SET NULL,

    CHECK(expected_delay >= 0),
    CHECK(transfer_buffer >= 0)
);

CREATE TABLE IF NOT EXISTS app_settings (
    setting_key TEXT PRIMARY KEY,
    setting_value TEXT NOT NULL
);

CREATE INDEX IF NOT EXISTS idx_stops_name
ON bus_stops(stop_name);

CREATE INDEX IF NOT EXISTS idx_routes_code
ON bus_routes(route_code);

CREATE INDEX IF NOT EXISTS idx_trips_route
ON bus_trips(route_id);

CREATE INDEX IF NOT EXISTS idx_trips_departure
ON bus_trips(departure_datetime);

CREATE INDEX IF NOT EXISTS idx_simulations_date
ON simulations(analysis_datetime);

CREATE INDEX IF NOT EXISTS idx_simulations_risk
ON simulations(risk_category);
