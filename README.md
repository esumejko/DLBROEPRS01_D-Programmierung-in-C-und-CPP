# Arduino Taschenrechner

Ein Taschenrechner, der aus zwei Programmen besteht: Eine Desktopanwendung (C++ mit Qt) nimmt die Rechnung entgegen, ein Arduino (Firmware in C) rechnet sie aus und schickt das Ergebnis über USB zurück.

Entstanden als Projektarbeit im Kurs *DLBROEPRS01_D – Programmierung in C und C++* an der IU Internationalen Hochschule.

![Die Anwendung mit verbundenem Arduino UNO R4 WiFi und der Rechnung 1+2](docs/images/anwendung.png)

## Inhalt

- [Funktionen](#funktionen)
- [Voraussetzungen](#voraussetzungen)
- [Installation](#installation)
  - [1. Projekt herunterladen](#1-projekt-herunterladen)
  - [2. Firmware auf den Arduino laden](#2-firmware-auf-den-arduino-laden)
  - [3. Desktopanwendung bauen und starten](#3-desktopanwendung-bauen-und-starten)
  - [4. Anwendung weitergeben (optional)](#4-anwendung-weitergeben-optional)
- [Bedienung](#bedienung)
- [Aufbau](#aufbau)
- [Serielles Protokoll](#serielles-protokoll)
- [Fehlerbehebung](#fehlerbehebung)
- [Bekannte Einschränkungen](#bekannte-einschränkungen)

## Funktionen

- Addition, Subtraktion, Multiplikation und Division von zwei Zahlen
- Negative Zahlen sowie Dezimalkomma und Dezimalpunkt
- Automatische Vorauswahl des Arduino-Ports, manuelle Eingabe ist ebenfalls möglich
- Verständliche Fehlermeldungen, zum Beispiel bei einer Division durch null
- Abbrechen einer laufenden Rechnung, Timeout und automatische Neusynchronisierung
- Logdatei mit Zeitstempel
- Rückmeldung auf der LED-Matrix (nur Arduino UNO R4 WiFi)

## Voraussetzungen

**Hardware**

- Arduino UNO R4 WiFi (empfohlen, damit wurde das Projekt getestet)
- USB-Datenkabel (ein reines Ladekabel genügt nicht)

Die Firmware enthält auch eine Ausgabe für AVR-Boards wie UNO R3 oder Nano. Dort gelten [Einschränkungen](#bekannte-einschränkungen).

**Software**

| Programm | Version | Wofür |
|---|---|---|
| Windows | getestet mit Windows 11 | Betriebssystem |
| [Arduino IDE](https://www.arduino.cc/en/software) | 2.x, entwickelt mit 2.3.11 | Firmware hochladen |
| [Qt](https://www.qt.io/download-qt-installer-oss) mit Qt Creator | mindestens 6.7, entwickelt mit 6.12.0 | Desktopanwendung bauen |
| CMake | mindestens 3.19 | wird mit Qt installiert |

Im Qt-Installer werden diese Komponenten benötigt:

- die Qt-Version für **MinGW 64-bit** mit dem passenden MinGW-Compiler
- **Qt Serial Port** (unter „Additional Libraries“)
- **Qt Creator** und **CMake**

Fehlt etwas, lässt es sich später mit dem Qt Maintenance Tool nachinstallieren.

## Installation

### 1. Projekt herunterladen

```
git clone https://github.com/esumejko/DLBROEPRS01_D-Programmierung-in-C-und-CPP.git
```

Alternativ auf GitHub **Code → Download ZIP** wählen und das Archiv entpacken.

### 2. Firmware auf den Arduino laden

1. Die Datei `arduino-firmware/arduino-firmware.ino` in der Arduino IDE öffnen. Die übrigen Dateien des Ordners werden automatisch mitgeladen. Der Ordner muss seinen Namen behalten.
2. Für den UNO R4 im **Boardverwalter** nach „UNO R4“ suchen und das Paket **Arduino UNO R4 Boards** installieren. Die Bibliothek für die LED-Matrix ist darin enthalten.
3. Den Arduino per USB anschließen und unter **Werkzeuge → Board** das Board sowie unter **Werkzeuge → Port** den Port auswählen.
4. Auf **Hochladen** (Pfeil nach rechts) klicken.
5. Den seriellen Monitor der Arduino IDE schließen, denn nur ein Programm kann den Port benutzen.

Beim UNO R4 WiFi läuft danach eine Startanimation, anschließend zeigt die LED-Matrix das IU-Logo. Die Firmware ist dann bereit.

### 3. Desktopanwendung bauen und starten

1. In Qt Creator **Datei → Datei oder Projekt öffnen** wählen und die `CMakeLists.txt` im Hauptordner öffnen.
2. Das Kit **Desktop Qt 6.x MinGW 64-bit** auswählen und auf **Projekt konfigurieren** klicken.
3. Unten links die Build-Konfiguration **Release** wählen.
4. Mit dem grünen Pfeil (`Strg` + `R`) bauen und starten.

### 4. Anwendung weitergeben (optional)

Damit die Anwendung auch ohne installiertes Qt läuft, müssen die Qt-Bibliotheken mitkopiert werden. Das übernimmt der Installationsschritt von CMake:

1. In Qt Creator unter **Projekte → Erstellen** die Variable `CMAKE_INSTALL_PREFIX` auf einen Zielordner setzen, zum Beispiel `C:/Taschenrechner`, und **CMake ausführen** klicken.
2. Bei den Schritten zum Erstellen das Ziel `install` statt `all` auswählen.
3. Das Projekt erstellen.

Die `.exe` liegt danach im Unterordner `bin`. Zum Weitergeben immer den **gesamten** Zielordner kopieren.

## Bedienung

1. Arduino anschließen und die Anwendung starten. Ein erkannter Arduino ist bereits ausgewählt. Wurde er erst später angeschlossen, auf **Aktualisieren** klicken.
2. Auf **Verbinden** klicken und warten, bis „Arduino verbunden“ erscheint. Das kann bis zu 10 Sekunden dauern, weil das Board eventuell neu startet.
3. Eine Rechnung eingeben und mit `Enter` oder **Senden** abschicken.

**Abbrechen** stoppt eine laufende Rechnung. Läuft keine, leert der Knopf das Eingabefeld.

| Eingabe | Ausgabe |
|---|---|
| `0,1+0,2` | `= 0.3` |
| `12,5*4` | `= 50` |
| `5 - -3` | `= 8` |
| `1/3` | `= 0.333333333333333` |
| `2/0` | `Fehler: Division durch Null ist nicht erlaubt` |
| `1+2+3` | `Fehler: Nur eine Rechenoperation erlaubt` |

Die Werte gelten für den UNO R4.

**Logdatei:** `ArduinoTaschenrechner.log` liegt neben der `.exe`. Ist dieser Ordner schreibgeschützt, liegt sie unter `%APPDATA%\ArduinoTaschenrechner`.

## Aufbau

```mermaid
flowchart LR
    subgraph PC["Desktopanwendung (C++ / Qt)"]
        MW[MainWindow] <--> SM[SerialManager]
        MW --> DL[DataLogger]
        SM --> DL
        SM --> P[Protocol]
    end
    subgraph FW["Firmware (C / Arduino)"]
        INO[arduino-firmware.ino] --> FSM[SerialManager]
        FSM --> SB[SerialBridge]
        INO --> CH[CommandHandler]
        CH --> PA[Parser]
        CH --> CA[Calculator]
    end
    SM <-->|"USB, 9600 Baud"| SB
```

**Desktopanwendung** (Hauptordner)

| Datei | Aufgabe |
|---|---|
| `mainwindow.*` | Oberfläche, Übersetzung der Fehlercodes in Texte |
| `serialmanager.*` | Port-Suche, Verbindung, Senden, Empfangen, Timeouts, Verbindungszustand |
| `protocol.*` | Schlüsselwörter und Zerlegen der Antworten |
| `datalogger.*` | Schreiben der Logdatei |

**Firmware** (`arduino-firmware/`)

| Datei | Aufgabe |
|---|---|
| `arduino-firmware.ino` | Ablaufsteuerung und LED-Matrix |
| `CommandHandler.*` | Macht aus jeder empfangenen Zeile genau eine Antwort |
| `Protocol.h` | Schlüsselwörter und Fehlercodes |
| `Parser.*` | Zerlegt die Rechnung in Zahl, Operator, Zahl |
| `Calculator.*` | Rechnet und erkennt mathematische Fehler |
| `SerialManager.*` | Setzt empfangene Zeichen zu Zeilen zusammen |
| `SerialBridge.*` | Verbindet den C-Code mit dem Arduino-Objekt `Serial` |

## Serielles Protokoll

Jede Nachricht ist eine Textzeile mit `\n` am Ende (9600 Baud, 8N1).

| Richtung | Nachricht | Bedeutung |
|---|---|---|
| PC → Arduino | `PING` | Verbindung prüfen |
| Arduino → PC | `PONG` | Antwort auf `PING` |
| PC → Arduino | `1+2` | Rechnung |
| Arduino → PC | `OK:3` | Ergebnis |
| Arduino → PC | `ERROR:DIVISION_BY_ZERO` | Fehlercode |

Die Firmware lässt sich dadurch auch ohne die Desktopanwendung testen: Im seriellen Monitor der Arduino IDE 9600 Baud und „Neue Zeile“ einstellen und `1+2` senden.

## Fehlerbehebung

| Problem | Lösung |
|---|---|
| CMake findet `Qt6SerialPort` nicht | **Qt Serial Port** im Qt Maintenance Tool nachinstallieren |
| „Port … konnte nicht geöffnet werden“ | Seriellen Monitor und andere Programme schließen, die den Port benutzen |
| Hochladen der Firmware schlägt fehl | In der Desktopanwendung zuerst auf **Trennen** klicken |
| „Kein Arduino gefunden (keine Antwort auf PING)“ | Port prüfen und kontrollieren, ob die Firmware hochgeladen ist |
| Arduino wird nicht automatisch ausgewählt | Auf **Aktualisieren** klicken oder den Port selbst auswählen. Nachbauten mit anderer USB-Kennung werden nicht erkannt |
| `.exe` startet nicht, weil eine DLL fehlt | Den Schritt [Anwendung weitergeben](#4-anwendung-weitergeben-optional) ausführen |

## Bekannte Einschränkungen

- Pro Eingabe ist nur eine Rechenoperation möglich, Klammern werden nicht unterstützt.
- Eine Eingabe darf höchstens 127 Zeichen lang sein.
- Auf dem UNO R4 werden Ergebnisse mit bis zu 15 gültigen Stellen ausgegeben. Auf AVR-Boards (UNO R3, Nano) ist `double` nur 32 Bit breit, dort sind es höchstens 7.
- Die LED-Rückmeldung gibt es nur auf dem UNO R4 WiFi.
