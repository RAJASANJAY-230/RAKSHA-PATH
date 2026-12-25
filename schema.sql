CREATE TABLE IF NOT EXISTS nodes (
    node_id TEXT PRIMARY KEY,
    location_name TEXT NOT NULL,
    highway_name TEXT NOT NULL,
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
);

CREATE TABLE IF NOT EXISTS telemetry_logs (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    node_id TEXT NOT NULL,
    rain_percent INTEGER NOT NULL,
    radar_detected INTEGER NOT NULL,
    hazard_score INTEGER NOT NULL,
    signal_state TEXT NOT NULL,
    status_text TEXT NOT NULL,
    alert_level INTEGER NOT NULL,
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    FOREIGN KEY (node_id) REFERENCES nodes(node_id)
);