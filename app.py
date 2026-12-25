import os
import sys
import sqlite3
from flask import Flask, jsonify, request, send_from_directory

BASE_DIR = os.path.dirname(os.path.abspath(__file__))
ROOT_DIR = os.path.dirname(BASE_DIR)
FRONTEND_DIR = os.path.join(ROOT_DIR, "frontend")
DB_DIR = os.path.join(ROOT_DIR, "database")
DB_PATH = os.path.join(DB_DIR, "raksha_path.db")

sys.path.append(DB_DIR)
from init_db import init_database

app = Flask(__name__, static_folder=FRONTEND_DIR)

# Ensure database exists on startup
if not os.path.exists(DB_PATH):
    init_database()


def get_db():
    conn = sqlite3.connect(DB_PATH)
    conn.row_factory = sqlite3.Row
    return conn


def compute_fusion(rain_percent: int, radar_detected: bool):
    rain_percent = max(0, min(100, int(rain_percent)))
    hazard_score = min(100, int(rain_percent * 0.85) + (15 if radar_detected else 0))

    heavy_rain = rain_percent >= 74  # Matches ESP32 threshold (~1800 raw)
    light_rain = rain_percent >= 29  # Matches ESP32 threshold (~3200 raw)

    if heavy_rain and radar_detected:
        return hazard_score, "SOS RED", "SOS: HUMAN TRAPPED!", 3
    elif heavy_rain:
        return hazard_score, "RED", "FLOOD! ROAD CLOSED", 2
    elif light_rain or radar_detected:
        return hazard_score, "YELLOW", "GO SLOW", 1
    else:
        return hazard_score, "GREEN", "SAFE NOW", 0


@app.route("/")
def serve_index():
    return send_from_directory(FRONTEND_DIR, "index.html")


@app.route("/<path:filename>")
def serve_static(filename):
    return send_from_directory(FRONTEND_DIR, filename)


@app.route("/api/latest", methods=["GET"])
def get_latest():
    with get_db() as conn:
        node = conn.execute("SELECT * FROM nodes LIMIT 1").fetchone()
        latest = conn.execute(
            "SELECT * FROM telemetry_logs ORDER BY id DESC LIMIT 1"
        ).fetchone()
        stats = conn.execute(
            """
            SELECT
                COUNT(*) AS total_logs,
                SUM(CASE WHEN alert_level >= 2 THEN 1 ELSE 0 END) AS critical_count,
                SUM(CASE WHEN alert_level = 3 THEN 1 ELSE 0 END) AS sos_count
            FROM telemetry_logs
            """
        ).fetchone()

    return jsonify({
        "node": dict(node) if node else {},
        "latest": dict(latest) if latest else {},
        "stats": dict(stats) if stats else {}
    })


@app.route("/api/logs", methods=["GET"])
def get_logs():
    with get_db() as conn:
        rows = conn.execute(
            "SELECT * FROM telemetry_logs ORDER BY id DESC LIMIT 15"
        ).fetchall()
    return jsonify([dict(r) for r in rows])


@app.route("/api/telemetry", methods=["POST"])
def post_telemetry():
    data = request.get_json(force=True)
    node_id = data.get("node_id", "NODE-RH-01")
    rain_percent = int(data.get("rain_percent", 0))
    radar_detected = bool(data.get("radar_detected", False))

    hazard_score, signal_state, status_text, alert_level = compute_fusion(
        rain_percent, radar_detected
    )

    with get_db() as conn:
        conn.execute(
            """
            INSERT INTO telemetry_logs
            (node_id, rain_percent, radar_detected, hazard_score, signal_state, status_text, alert_level)
            VALUES (?, ?, ?, ?, ?, ?, ?)
            """,
            (
                node_id,
                rain_percent,
                1 if radar_detected else 0,
                hazard_score,
                signal_state,
                status_text,
                alert_level,
            ),
        )
        conn.commit()

    return jsonify({
        "ok": True,
        "hazard_score": hazard_score,
        "signal_state": signal_state,
        "status_text": status_text,
        "alert_level": alert_level,
    }), 201


if __name__ == "__main__":
    print("RAKSHA PATH Command Center running at: http://127.0.0.1:5000")
    app.run(host="0.0.0.0", port=5000, debug=True)