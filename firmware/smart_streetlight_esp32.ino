#include <WiFi.h>
#include <HTTPClient.h>
#include <PubSubClient.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// ================= CONFIGURARE WI-FI & NTFY =================
const char* WIFI_SSID = "NUME_HOTSPOT_TELEFON";
const char* WIFI_PASS = "PAROLA_HOTSPOT_TELEFON";
const char* NTFY_URL  = "http://ntfy.sh/iluminat_stradal_catalin";

// ================= CONFIGURARE MQTT =================
const char* MQTT_SERVER = "broker.hivemq.com";
const int   MQTT_PORT   = 1883;
const char* MQTT_TOPIC_STATUS = "stradal/status";
const char* MQTT_TOPIC_ALERTA = "stradal/alerta";

// ================= PINI HARDWARE ESP32 =================
const int PIN_SDA = 4;   // OLED SDA la D4 (GPIO 4)
const int PIN_SCL = 5;   // OLED SCL la D5 (GPIO 5)
const int PIN_LDR = 19;  // LDR DO (digital) la D19 (GPIO 19)
const int PIN_PIR = 18;  // PIR OUT la D18 (GPIO 18)
const int PIN_LED = 23;  // LED PWM la D23 (GPIO 23)

// ================= CONFIGURARE OLED SSD1306 (128x64) =================
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET    -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// ================= PARAMETRI CALIBRARE ILUMINAT =================
const int PWM_ZI    = 0;    // 0% luminozitate ziua
const int PWM_VEGHE = 48;   // ~19% luminozitate noaptea fara miscare
const int PWM_MAXIM = 255;  // 100% luminozitate noaptea la detectia miscarii

// ================= TIMERE & ANTI-SPAM =================
unsigned long ultimaMiscareMs = 0;
const unsigned long DURATA_ILUMINAT_MAXIM_MS = 5000; // 5 secunde pe 100%

unsigned long ultimaNotificareNtfy = 0;
const unsigned long COOLDOWN_NTFY_MS = 15000;

unsigned long ultimulPublishMqtt = 0;
const unsigned long INTERVAL_MQTT_MS = 3000;

WiFiClient espClient;
PubSubClient mqttClient(espClient);

// ================= FUNCTIE TRIMITERE DIRECTA NTFY =================
void trimiteNotificareNtfy(String mesaj) {
  if (WiFi.status() != WL_CONNECTED) return;
  if (millis() - ultimaNotificareNtfy < COOLDOWN_NTFY_MS) return;

  HTTPClient http;
  http.setTimeout(2000);
  http.begin(NTFY_URL);
  http.addHeader("Title", "Iluminat Stradal Smart");
  http.addHeader("Priority", "high");
  http.addHeader("Tags", "bulb,warning");

  int httpCode = http.POST(mesaj);
  http.end();

  if (httpCode > 0) {
    ultimaNotificareNtfy = millis();
    Serial.print("[NTFY] Trimis cu succes. Cod HTTP: ");
    Serial.println(httpCode);
  }
}

// ================= CONECTARE WI-FI =================
void conectareWiFi() {
  if (WiFi.status() == WL_CONNECTED) return;

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);

  unsigned long startAttempt = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - startAttempt < 8000) {
    delay(250);
  }
}

// ================= RECONECTARE MQTT NON-BLOCANTA =================
void verificaMqtt() {
  if (WiFi.status() != WL_CONNECTED) return;
  if (mqttClient.connected()) {
    mqttClient.loop();
    return;
  }

  String clientId = "ESP32_Stradal_" + String(random(0xffff), HEX);
  mqttClient.connect(clientId.c_str());
}

// ================= ACTUALIZARE ECRAN OLED (TEXT COMPACT) =================
void actualizeazaOLED(bool esteNoapte, bool miscare, int procentLumina) {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);

  display.setCursor(0, 0);
  display.print("ILUMINAT SMART ");
  display.print(WiFi.status() == WL_CONNECTED ? "[OK]" : "[--]");
  display.drawLine(0, 10, 127, 10, SSD1306_WHITE);

  display.setCursor(0, 18);
  display.print("Regim: ");
  display.print(esteNoapte ? "NOAPTE" : "ZI");

  display.setCursor(0, 32);
  display.print("PIR:   ");
  display.print(miscare ? "DA (Miscare)" : "NU");

  display.setCursor(0, 46);
  display.print("LED:   ");
  display.print(procentLumina);
  display.print("%");

  display.display();
}

// ================= SETUP =================
void setup() {
  Serial.begin(115200);

  pinMode(PIN_LDR, INPUT);
  pinMode(PIN_PIR, INPUT);
  pinMode(PIN_LED, OUTPUT);

  Wire.begin(PIN_SDA, PIN_SCL);

  if (display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 24);
    display.println("Pornire sistem...");
    display.display();
  }

  conectareWiFi();
  mqttClient.setServer(MQTT_SERVER, MQTT_PORT);
}

// ================= LOOP PRINCIPAL =================
void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    conectareWiFi();
  }
  verificaMqtt();

  bool esteNoapte = (digitalRead(PIN_LDR) == HIGH);
  bool pirActivAcum = (digitalRead(PIN_PIR) == HIGH);

  if (pirActivAcum) {
    ultimaMiscareMs = millis();
  }

  bool mentineMaxim = pirActivAcum ||
                      (ultimaMiscareMs > 0 && (millis() - ultimaMiscareMs < DURATA_ILUMINAT_MAXIM_MS));

  int factorPWM = PWM_ZI;
  int procentLumina = 0;

  if (!esteNoapte) {
    factorPWM = PWM_ZI;
    procentLumina = 0;
  } else if (!mentineMaxim) {
    factorPWM = PWM_VEGHE;
    procentLumina = 19;
  } else {
    factorPWM = PWM_MAXIM;
    procentLumina = 100;
  }

  analogWrite(PIN_LED, factorPWM);

  if (esteNoapte && pirActivAcum) {
    trimiteNotificareNtfy("Miscare detectata pe timp de noapte! Iluminat stradal la 100%.");

    if (mqttClient.connected() && millis() - ultimulPublishMqtt > 2000) {
      mqttClient.publish(MQTT_TOPIC_ALERTA, "ALERTA: Miscare detectata noaptea (100%)");
    }
  }

  if (mqttClient.connected() && millis() - ultimulPublishMqtt >= INTERVAL_MQTT_MS) {
    ultimulPublishMqtt = millis();
    String payload = String("{\"mod\":\"") + (esteNoapte ? "NOAPTE" : "ZI") +
                     "\",\"pir\":" + (mentineMaxim ? "1" : "0") +
                     ",\"lumina\":" + String(procentLumina) + "}";
    mqttClient.publish(MQTT_TOPIC_STATUS, payload.c_str());
  }

  actualizeazaOLED(esteNoapte, mentineMaxim, procentLumina);

  delay(150);
}
