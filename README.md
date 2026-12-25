\# RAKSHA PATH — Adaptive Highway Safety \& Hazard Warning System



\*\*Team:\*\* RAKSHA PATH  

\*\*Challenge:\*\* Road Safety Hackathon 2027 (IIT Madras)  

\*\*Selected Theme:\*\* Safer Speeds on Rural Roads and Highways  



\## 1. Problem Overview

Rural areas accounted for \*\*70.8%\*\* of Indian road deaths in 2024, with \~70% of crashes linked to excessive speeds. Static roadside signs cannot adapt when sudden rainfall, poor night visibility, or roadside hazards reduce safe braking distances.



\## 2. Solution Summary

\*\*RAKSHA PATH\*\* is an autonomous, offline-first ESP32 roadside safety node that fuses rainfall intensity and 24GHz mmWave radar presence into a dynamic \*\*Hazard Score (0–100%)\*\*, automatically shifting roadside traffic warnings across four modes:

\- \*\*SAFE NOW (Green):\*\* Dry road, clear zone.

\- \*\*GO SLOW (Yellow):\*\* Light rain or roadside presence detected.

\- \*\*FLOOD! (Solid Red):\*\* Severe rainfall / water hazard.

\- \*\*SOS! (Blinking Red):\*\* Critical hazard + endangered human presence detected via radar.



\## 3. Hardware Pin Connections (Working PoC)

| Component | Pin on Module | ESP32 GPIO |

| :--- | :--- | :--- |

| \*\*0.96" I2C OLED\*\* | `SDA` / `SCL` | `GPIO 18` / `GPIO 19` |

| \*\*Rain Sensor\*\* | `AO` | `GPIO 34` |

| \*\*mmWave Radar\*\* | `OUT` | `GPIO 27` |

| \*\*Traffic Light Module\*\* | `R` / `Y` / `G` | `GPIO 25` / `GPIO 33` / `GPIO 32` |



\- \*\*Power:\*\* Single 5V USB / Power Bank (`3V3` for Rain Sensor; `VIN` for mmWave \& OLED).



\## 4. How to Build \& Run

1\. Install \*\*Arduino IDE\*\* with \*\*ESP32 Board Support\*\* (`ESP32 Dev Module`).

2\. Install required libraries via Library Manager:

&#x20;  - `Adafruit SSD1306`

&#x20;  - `Adafruit GFX Library`

3\. Open `firmware/raksha\_path/raksha\_path.ino` and upload at `115200` baud.

4\. Connect a phone/laptop to the ESP32 Wi-Fi hotspot \*\*`MetroShield\_2040`\*\* (Password: `12345678`) and open `http://192.168.4.1` for the live dashboard.



\## 5. Honest Limitations \& Future Roadmap (Phase 2)

\- \*\*Current PoC Limitations:\*\* Uses a digital `OUT` mmWave sensor (presence only, no vehicle speed measurement or target classification) and local Wi-Fi hotspot telemetry (\~30–50m range).

\- \*\*Planned Enhancements:\*\*

&#x20; - \*\*LoRa Module:\*\* Multi-node upstream driver alerts (500m–1km ahead of curves).

&#x20; - \*\*Edge AI (OpenCV + Camera):\*\* Vehicle classification and speed-risk estimation.

&#x20; - \*\*Field Deployment:\*\* Solar + battery power and formal validation before public road trials.

