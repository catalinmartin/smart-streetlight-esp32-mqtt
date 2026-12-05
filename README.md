# Sistem autonom de iluminat stradal inteligent (Smart Streetlight) cu deteactarea miscarii

Proiect sincretic — **Sisteme cu microcontrolere și IoT industriale**

## Descriere
Sistem autonom bazat pe **DOIT ESP32 DEVKIT V1**, care modulează intensitatea unui corp de iluminat LED prin **PWM** (`0%` ziua, `19%` noaptea în veghe, `100%` timp de 5 secunde la detecția mișcării), publică telemetrie JSON prin **MQTT** (`broker.hivemq.com`) și trimite notificări push instantanee pe telefon prin **ntfy.sh**.

## Mapare Pini Hardware (ESP32)
| Componentă | Pin ESP32 | Interfață |
| :--- | :--- | :--- |
| **OLED SSD1306 (SDA)** | `D4` (`GPIO 4`) | I2C Data |
| **OLED SSD1306 (SCL)** | `D5` (`GPIO 5`) | I2C Clock |
| **Senzor Lumină LDR (`DO`)** | `D19` (`GPIO 19`) | Intrare Digitală |
| **Senzor Mișcare PIR (`OUT`)** | `D18` (`GPIO 18`) | Intrare Digitală |
| **LED Stradal** | `D23` (`GPIO 23`) | Ieșire PWM |

## Structura Repository-ului
* `firmware/smart_streetlight_esp32.ino` — Codul sursă C++/Arduino pentru ESP32
* `database/schema_iluminat.sql` — Scriptul SQL pentru crearea tabelelor bazei de date
