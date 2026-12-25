import os
import sqlite3

BASE_DIR = os.path.dirname(os.path.abspath(__file__))
DB_PATH = os.path.join(BASE_DIR, "raksha_path.db")
SCHEMA_PATH = os.path.join(BASE_DIR, "schema.sql")

def init_database():
    conn = sqlite3.connect(DB_PATH)
    with open(SCHEMA_PATH, "r", encoding="utf-8") as f:
        conn.executescript(f.read())

    # Insert default highway blackspot node if empty
    conn.execute(
        """
        INSERT OR IGNORE INTO nodes (node_id, location_name, highway_name)
        VALUES (?, ?, ?)
        """,
        ("NODE-RH-01", "Blind Curve Km 42 (Rural Crossing)", "NH-16 Corridor"),
    )

    # Seed sample logs only if telemetry_logs is empty
    count = conn.execute("SELECT COUNT(*) FROM telemetry_logs").fetchone()[0]
    if count == 0:
        sample_logs = [
            ("NODE-RH-01", 0, 0, 0, "GREEN", "SAFE NOW", 0),
            ("NODE-RH-01", 35, 0, 29, "YELLOW", "GO SLOW", 1),
            ("NODE-RH-01", 82, 0, 69, "RED", "FLOOD! ROAD CLOSED", 2),
            ("NODE-RH-01", 91, 1, 92, "SOS RED", "SOS: HUMAN TRAPPED!", 3),
            ("NODE-RH-01", 5, 0, 4, "GREEN", "SAFE NOW", 0),
        ]
        conn.executemany(
            """
            INSERT INTO telemetry_logs
            (node_id, rain_percent, radar_detected, hazard_score, signal_state, status_text, alert_level)
            VALUES (?, ?, ?, ?, ?, ?, ?)
            """,
            sample_logs,
        )

    conn.commit()
    conn.close()
    print(f"Database initialized at: {DB_PATH}")

if __name__ == "__main__":
    init_database()