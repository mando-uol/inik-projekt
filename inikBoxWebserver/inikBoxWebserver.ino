/*
  IniK-Box - Messwerte auf dem Display und auf einer eigenen Webseite
  Informatik im Kontext, WiSe 26/27

  Hardware: Carenuity C3 Mini auf der Platine IniK-Box v1.3
  In der Arduino IDE als Board "LOLIN C3 MINI" auswaehlen.

  Pin         Funktion
  ----------  ------------------------------------------
  GPIO 8      SDA (I2C) - Sensor und Display
  GPIO 10     SCL (I2C) - Sensor und Display

  Bauteile am I2C-Bus und ihre Adressen
  BMP280   0x76   Luftdruck und Temperatur
  AHT20    0x38   Luftfeuchte und Temperatur
  Display  0x3C   OLED, 64 x 48 Pixel

  Benoetigte Bibliotheken (Bibliotheksverwalter der Arduino IDE):
  U8g2, Adafruit AHTX0, Adafruit BMP280 Library
  WiFi und WebServer gehoeren zum ESP32-Boardpaket und muessen nicht
  installiert werden.

  WLAN-Name und Passwort stehen in der Datei zugangsdaten.h, nicht hier.
  Trag dort dein WLAN ein. Damit die Datei nicht in dein Repository kommt,
  traegst du zugangsdaten.h in die Datei .gitignore deines Repositorys ein.

  Aufbau nach dem EVA-Prinzip:
  messen()          Eingabe      - Werte vom Sensor holen
  zeigeAufDisplay() Ausgabe 1    - Werte auf das Display
  sendeSeite()      Ausgabe 2    - Werte als Webseite an den Browser

  Vorgegeben ist nur die Temperatur. Luftfeuchte und Luftdruck ergaenzt
  du selbst - an den drei Stellen, die mit AUFGABE markiert sind.

  Fuer die Zusatzaufgabe (Warnung per Blinken): Die RGB-LED sitzt an
  GPIO 7 und wird mit der Bibliothek Adafruit NeoPixel angesteuert -
  wie im Sketch inikBoxBlinkTaster aus Uebungszettel 05.
*/

#include <Wire.h>
#include <U8g2lib.h>
#include <Adafruit_AHTX0.h>
#include <Adafruit_BMP280.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Adafruit_NeoPixel.h>
#include "zugangsdaten.h"

U8G2_SSD1306_64X48_ER_F_HW_I2C display(U8G2_R0, U8X8_PIN_NONE);
Adafruit_AHTX0  aht;
Adafruit_BMP280 bmp;
WebServer server(80);        // 80 ist der uebliche Port fuer Webseiten

Adafruit_NeoPixel led(1, 7, NEO_GRB + NEO_KHZ800);
bool ledState = false;
unsigned long letztesBlinken = 0;

float temperatur = 0;        // Grad Celsius
float feuchte    = 0;        // Prozent relative Luftfeuchte - noch nicht gemessen
float druck      = 0;        // Hektopascal                  - noch nicht gemessen

unsigned long letzteMessung = 0;
const unsigned long MESS_ABSTAND = 2000;   // alle 2 Sekunden messen

// ---------- Menü-Variablen ----------
const int TASTER_SCHWARZ = 4;
const int TASTER_ROT     = 5;
int menuIndex    = 0;
int letzterIndex = -1;

unsigned long letzteTastendruck = 0; // Zeitstempel für Entprellen
const unsigned long DEBOUNCE_TIME = 200; // Wartezeit in ms

unsigned long currentMillis;

String nachricht = ""; 

// ---------- Eingabe ----------
void messen() {
  temperatur = bmp.readTemperature();

  // AUFGABE (Stelle 1 von 3): Luftfeuchte und Luftdruck messen
  // Die Luftfeuchte kommt vom AHT20 und wird anders abgeholt als die
  // Temperatur vom BMP280:
  //   sensors_event_t f, t;
  //   aht.getEvent(&f, &t);
  //   danach steht der Wert in f.relative_humidity
  // Den Luftdruck liefert bmp.readPressure() in Pascal.
  // Rechne ihn in Hektopascal um.

  sensors_event_t f, t;
  aht.getEvent(&f, &t);
  feuchte = f.relative_humidity;

  // Luftdruck von Pascal in Hektopascal umrechnen
  druck = bmp.readPressure() / 100.0;
}

// ---------- Ausgabe 1: Display ----------
void zeigeAufDisplay() {
  display.clearBuffer();
  display.setFont(u8g2_font_6x10_tf);
  
  display.setCursor(0, 10);
 
 // Anzeige abhängig vom aktuellen Index
  if (menuIndex == 0) {
    display.print(temperatur, 1);
    display.print(" C");
  } else if (menuIndex == 1) {
    display.print(feuchte, 1);
    display.print(" %");
  } else if (menuIndex == 2) {
    display.print(druck, 1);
    display.print(" hPa");
  } else {                                 // 10 Zeichen pro Zeile, 3 Zeilen
      for (int z = 0; z < 3; z++) {          
        int von = z * 10;
        if (von < (int)nachricht.length()) {
          display.setCursor(0, 10 + z * 11);
          display.print(nachricht.substring(von, von + 10));
        }
      }
    }
 /*
  display.print(temperatur, 1);
  display.print(" C");

  // AUFGABE (Stelle 2 von 3): Luftfeuchte in Zeile 2 (y = 21) und Luftdruck in Zeile 3
  // (y = 32) anzeigen - nach demselben Muster wie die Temperatur.

  display.setCursor(0, 21);
  display.print(feuchte, 1);
  display.print(" %");

  display.setCursor(0, 32);
  display.print(druck, 1);
  display.print(" hPa");
*/

  display.setFont(u8g2_font_4x6_tf);   // kleine Schrift, damit die Adresse passt
  display.setCursor(0, 46);
  display.print(WiFi.softAPIP());   //Adresse des WLans

  if (WiFi.status() == WL_CONNECTED) {
    display.print(WiFi.localIP());
  } else {
    display.print("kein WLAN");
  }
  display.sendBuffer();
}

// ueber mit Steckbrief 
void sendeUeber() {
  String seite = "<!DOCTYPE html><html><head>";
  seite += "<meta charset='utf-8'>";
  seite += "<meta name='viewport' content='width=device-width'>";
  seite += "<title>Über die IniK-Box</title></head><body>";
  seite += R"(
<h1>Über diese Box</h1>

<h2>Steckbrief</h2>
<p>Name: Marlene </p>
<p>Kurs: Informatik im Kontext, WiSe 26/27</p>

<p><strong>Problem:</strong> Am Nachttisch, dort wo die eingeatmete Luft
tatsächlich ist, fehlt eine Steckdose &ndash; und trotzdem soll nachts
erkennbar sein, wenn es zu kalt oder zu warm zum Schlafen ist.</p>

<p><strong>Nutzen:</strong> Ich sehe morgens datiert, wie die Nacht
verlief, und werde nachts nur durch ein gedimmtes Pulsieren gewarnt,
nicht durch Ton oder grelles Display.</p>

<p><strong>Leistung:</strong> Die Box misst mit AHT20/BMP280 Temperatur,
Feuchte und Druck, schläft im 60-s-Takt, weckt sich per DS3231, zeigt
Werte nur auf Tastendruck und lädt beim wöchentlichen Anstecken die
gepufferten Messwerte nach ThingsBoard.</p>

<p><strong>Unterschied zur Kaufhaus-Wetterstation:</strong> Sie gibt
selbsttätig und schlafverträglich Alarm, statt nur Ziffern anzuzeigen,
und liefert eine auswertbare Nachtkurve statt eines Momentanwerts.</p>


<p><a href='/'>Zurück zur Startseite</a></p>
)";
  seite += "</body></html>";
  server.send(200, "text/html", seite);
}

// ---------- Ausgabe 2: Webseite ----------
// Wird jedes Mal aufgerufen, wenn ein Browser die Adresse der Box oeffnet.
void sendeSeite() {
  String seite = "<!DOCTYPE html><html><head>";
  seite += "<meta charset='utf-8'>";
  seite += "<meta name='viewport' content='width=device-width'>";
  seite += "<title>IniK-Box</title></head><body>";
  seite += "<h1>Meine IniK-Box</h1>";
  seite += "<p>Temperatur: " + String(temperatur, 1) + " &deg;C</p>";
  // AUFGABE (Stelle 3 von 3): je eine Zeile fuer Luftfeuchte und Luftdruck ergaenzen

  seite += "<p>Luftfeuchte: " + String(feuchte, 1) + " %</p>";
  seite += "<p>Luftdruck: " + String(druck, 1) + " hPa</p>";

    // Warnung bei zu niedriger oder zu hoher Luftfeuchte
  if (feuchte < 30) {
    seite += "<p style='color: red;'>Warnung: Luftfeuchte unter 30 %!</p>";
  } else if (feuchte > 60) {
    seite += "<p style='color: red;'>Warnung: Luftfeuchte über 60 %!</p>";
  }
   // Nachricht anzeigen
  seite += "<p>Nachricht: " + nachricht + "</p>";
  // Formular
  seite += "<form action='/nachricht' method='post'>";
  seite += "<input type='text' name='text' maxlength='40'>";
  seite += "<input type='submit' value='Senden'>";
  seite += "</form>";
seite += "<p><a href='/weiter'>Weiter</a> | <a href='/start'>Start</a> | <a href='/ueber'>Über diese Box</a></p>";
  seite += "</body></html>";
  server.send(200, "text/html", seite);
}

// /weiter - wie schwarzer Taster
void sendeWeiter() {
  menuIndex = (menuIndex + 1) % 4;
  sendeSeite();
}

// /start - wie roter Taster
void sendeStart() {
  menuIndex = 0;
  sendeSeite();
}

void nimmNachricht() {
  nachricht = server.arg("text");
  menuIndex = 3;
  letzterIndex = -1;              // erzwingt Neuzeichnen, auch wenn Seite 3 schon aktiv war
  server.sendHeader("Location", "/");
  server.send(303);
}

void setup() {
  Serial.begin(115200);
  Wire.begin(8, 10);

  led.begin();
  led.setBrightness(40);
  led.clear();
  led.show();

  pinMode(TASTER_SCHWARZ, INPUT_PULLUP);
  pinMode(TASTER_ROT, INPUT_PULLUP);

  display.begin();
  display.enableUTF8Print();  
  display.clearBuffer();
  display.setFont(u8g2_font_6x10_tf);
  display.setCursor(0, 20);
  display.print("Starte");
  display.sendBuffer();

  if (!aht.begin())     Serial.println("AHT20 meldet sich nicht (0x38)");
  if (!bmp.begin(0x77)) Serial.println("BMP280 meldet sich nicht (0x77)");  // Adresse von 0x76 zu 0x77 verändert

  /* // ---------- ins WLAN ----------
  WiFi.mode(WIFI_STA);
  WiFi.begin(WLAN_NAME, WLAN_PASSWORT);
  // Verbindet sich deine Box nicht, entferne die beiden // vor der
  // naechsten Zeile. Sie senkt die Sendeleistung; bei manchen C3-Mini-
  // Platinen klappt die Verbindung erst dann.
  // WiFi.setTxPower(WIFI_POWER_8_5dBm);

  Serial.print("Verbinde mit ");
  Serial.println(WLAN_NAME);
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 20000) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("Adresse: http://");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("Keine Verbindung - WLAN-Name und Passwort in zugangsdaten.h pruefen");
  }
 */
   // ---------- eigenes WLAN aufmachen ----------
  WiFi.mode(WIFI_AP);
  WiFi.softAP("IniK-Box-Marlene", "stapeluelzen");
  Serial.print("Eigenes WLAN: IniK-Box-Marlene  Adresse: http://");
  Serial.println(WiFi.softAPIP()); 

  // ---------- Webserver starten ----------
  server.on("/", sendeSeite);   // Adresse "/" -> Funktion sendeSeite
  server.on("/weiter", sendeWeiter);   
  server.on("/start", sendeStart);   
  server.on("/nachricht", HTTP_POST, nimmNachricht); 
  server.on("/ueber", sendeUeber);    
  server.begin();

  messen();
  zeigeAufDisplay();
}

void loop() {
  server.handleClient();        // Hat ein Browser angefragt? Dann antworten.

    // --- Menü-Logik ---
  currentMillis = millis();
  if (currentMillis - letzteTastendruck >= DEBOUNCE_TIME) {
    if (digitalRead(TASTER_SCHWARZ) == LOW) {
      menuIndex = (menuIndex + 1) % 4;
      letzteTastendruck = currentMillis;
    } else if (digitalRead(TASTER_ROT) == LOW) {
      menuIndex = 0;
      letzteTastendruck = currentMillis;
    }
  }

  if (menuIndex != letzterIndex) {
    zeigeAufDisplay();
    letzterIndex = menuIndex;
  }

  if (currentMillis - letzteMessung >= MESS_ABSTAND) {
    letzteMessung = currentMillis;
    messen();
    zeigeAufDisplay();
  }

    // Bei zu niedriger oder zu hoher Luftfeuchte rot blinken
  if (feuchte < 30 || feuchte > 60) {
    if (currentMillis - letztesBlinken >= 500) {
      letztesBlinken = currentMillis;
      ledState = !ledState;

      if (ledState) {
        led.setPixelColor(0, led.Color(255, 0, 0));
      } else {
        led.clear();
      }

      led.show();
    }
  } else if (ledState) {
    // LED ausschalten, wenn die Luftfeuchte wieder im Bereich liegt
    ledState = false;
    led.clear();
    led.show();
  }

}
