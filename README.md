# OpenBUS Smart Home Bridge

Die OpenBUS Smart Home Bridge erlaubt KNX Geräte über Apple Home und Amazon Alexa zu steuern.

## Features

- Homekit Unterstützung 
- Hue Emulation für Amazon Alex für: Schaltbare und dimmbare Lampen
- Hue Emulation für Rolllanden und Jalousien, dargestellt als dimmbare Lampen
- SW-Updates können über WLAN (OTA) eigespielt werden

### Unterstützte Geräte

| Gerät                                              | Homekit | Alexa über Hue     |
|----------------------------------------------------|---------|--------------------|
| Ein- Auschaltbares Gerät                           | Ja      | Ja                 |
| Steckdose                                          | Ja      | Ja                 |
| Lampe (Schaltbar, Dimmbar, RGB)                    | Ja      | Ja                 |
| Jalousie                                           | Ja      | als dimmbare Lampe |
| Rollladen                                          | Ja      | als dimmbare Lampe |
| Markise                                            | Ja      | als dimmbare Lampe |
| Thermostat                                         | Ja      | -                  |
| Anzeige (Temperatur, Luftfeuchtigkeit, Helligkeit) | Ja      | -                  |
| Alarm (Kontakt, Bewegungsmelder, Leckmelder, Rauchmelder, Kohlendioxidmelder, Kohlenmonoxidmelder) | Ja      | -                  |
| Lüfter                                             | Ja      | als schaltbare Lampe |
| Fenster (Mit und ohne Motorantrieb)                | Ja      | -                    |
| Tür (Mit und ohne Motorantrieb)                    | Ja      | -                    |
| Garagentor (Mit und ohne Motorantrieb)             | Ja      | -                    |
| Szene                                              | Ja      | als schaltbare Lampe |

## Anwenderdokumentation

Die Anwenderdokumentation ist [hier](./doc/Applikationsbeschreibung.md) zu finden.


## HomeKit Implementierung

HomeKit wird mit dem [Espressif HomeKit SDK](https://github.com/espressif/esp-homekit-sdk) umgesetzt (bis Version 2.5 mit HomeSpan).
Beim ersten Start einer Firmware mit dem Espressif SDK werden Geräte-ID, Schlüssel und Kopplungen von HomeSpan übernommen.
Die Geräte bleiben in der Home App mit Räumen, Szenen und Automationen erhalten, eine neue Kopplung ist nicht nötig.
Die HomeSpan Daten bleiben im Gerät gespeichert, werden aber nicht mehr verwendet.

Konsolenbefehle (OpenBUS-Console, `hk` zeigt alle Befehle):

| Befehl       | Funktion                                                          |
|--------------|-------------------------------------------------------------------|
| `hk info`    | Geräte-ID und gekoppelte Controller anzeigen                      |
| `hk export`  | Kopplungsdaten zum Übertragen auf ein anderes Gerät ausgeben      |
| `hka <Daten>`| Übertragen: Accessory Daten einfügen (in zwei Teilen)             |
| `hkc <Daten>`| Übertragen: Controller Daten einfügen (je Controller einmal)      |
| `hk save`    | Übertragen: Daten speichern und neu starten                       |
| `hk cancel`  | Übertragen: eingefügte Daten verwerfen                            |
| `hk unpair`  | Alle HomeKit Kopplungen löschen (Geräte-ID bleibt)                |
| `hk reset`   | Geräte-ID und alle Kopplungen löschen, Neustart                   |

## Übertragung des HomeKit Pairings von einem Gerät zu einem anderen

Wichtig bei den Prozess ist, dass immer nur eines der beiden Geräte eingeschalten sein darf.
Die beiden Geräte benötigen die gleiche Gerätekonfiguration in der ETS.
Die Firmware darf sich unterscheiden. Das Datenformat ist das von HomeSpan, Daten eines Gerätes mit HomeSpan Firmware (bis Version 2.5) können ebenfalls verwendet werden.

**Altes Gerät**
- Das Gerät vom KNX Bus nehmen und mit USB mit dem Computer verbinden.
- Mit einem Terminal auf die OpenBUS-Console verbinden
- Befehl `hk export` + ENTER eingeben
  Auf der Console erscheint nun eine Block ähnlich diesem Beispiel:
```
*** Pairing Data used for Cloning another Device

Accessory data:  M0M6RTM6Mjk6MzU6QTA6NzY8ZEvYrUkwU5eCoS2MnfhyqT834xZhBjn0vIgoLOlSrP697eRZou0l0Ks60Rdmsa6uSjnwrBkwFkM1+ZaRMQry1r3t5Fmi7SXQqzrRF2axrq5KOfCsGTAWQzX5lpExCvLU=
Controller data: AQE2MTQ1N0E0RC1FNjUzLTA0M8gtQTYxQy1FRTg1RjhDOUVCQjl3I0SvCSPzuiEvBh2SzYzs8xGrs+URmK2TkalbNQAYTw==

*** End Pairing Data

Import on the other device (OpenBUS console, one line after the other):
hka M0M6RTM6Mjk6MzU6QTA6NzY8ZEvYrUkwU5eCoS2MnfhyqT834xZhBjn0vIgoLOlSrP697eRZou0l
hka 0Ks60Rdmsa6uSjnwrBkwFkM1+ZaRMQry1r3t5Fmi7SXQqzrRF2axrq5KOfCsGTAWQzX5lpExCvLU=
hkc AQE2MTQ1N0E0RC1FNjUzLTA0M8gtQTYxQy1FRTg1RjhDOUVCQjl3I0SvCSPzuiEvBh2SzYzs8xGrs+URmK2TkalbNQAYTw==
hk save
```
- Zeilen mit "Controller data" bzw. "hkc" kann es auch mehrere geben.
- Altes Gerät von der Stromversorgung (bzw. dem KNX Bus) trennen.

Bei einem alten Gerät mit HomeSpan Firmware (bis Version 2.5): Befehl `hk` eingeben (startet die HomeSpan Console) und dann `P`.
Die Accessory Daten müssen dann für `hka` selbst in zwei Teile zu je 76 Zeichen geteilt werden.

**Neues Gerät**

- Gerät in Betrieb nehmen und die gleiche Geräte Konfiguration über die ETS einspielen.
- Gerät vom KNX Bus nehmen und USB Kabel mit Computer verbinden
- Mit einem Terminal mit der OpenBUS Console verbinden
- Die Zeilen nach "Import on the other device" der Reihe nach einfügen und jeweils mit ENTER bestätigen
  (die Zeilen der OpenBUS Console sind auf 100 Zeichen begrenzt, deshalb werden die Accessory Daten in zwei Teilen eingefügt).
  Nach dem zweiten `hka` erscheint die Geräte-ID, nach jedem `hkc` die ID des Controllers.
- Mit `hk save` werden die Daten gespeichert und das Gerät startet neu
- Prüfen ob HomeKit funktioniert

**Altes Gerät wiederverwenden**

Hat die Übertragung geklappt und HomeKit funktioniert, kann das alte Gerät nun für andere Zwecke genutzt werden.
Dazu muss sicher gestellt werden, dass es nicht gleichzeitig mit dem neuen Gerät in Betrieb ist.

- Beim alten Gerät die Stromversorgung (bzw. den KNX Bus) trennen.
- Altes Gerät mit USB verbinden und die Console verbinden
- Befehl `hk reset` eingeben (Geräte-ID und Kopplungen werden gelöscht)
- Nun kann das alte Gerät beliebig wieder verwendet werden
- Das neue Gerät kann nun ebenfalls wieder in Betrieb genommen werden.

## Hue Pairing von einem Gerät auf ein neues übertragen

Leider ist eine Übertragung nicht möglich. In der Alexa App die Smart Home Geräte entfernen und anschließen das neue Gerät über die Hue Suche einbinden.

## Firmware

Eine vorkomplierte Firmware ist [hier](https://github.com/RealOpenBUS/OAM-SmartHomeBridge/releases) zu finden. ZIP Datei herunterladen, entpacken und der Anleitung im Readme folgen.

## Hardware

Als Hardware kann jede OpenBUS oder OpenKNX-Ready Hardware mit LAN oder WLAN verwendet werden.
Die vorkompilierte Firmware unterstützt:

- [REG1-LAN-TP-Base](http://device.openknx.de/REG1-LAN-TP-Base)
- [Adafruit ESP32 Feather V2](https://github.com/OpenKNX/OpenKNX/wiki/Adafruit-ESP32-Feather-V2)

### Optional bei Adafruit ESP32 Feather V2: Zusätzlicher Prog Taster und LED

An Pin GPIO 7 (RX) und/oder GPIO 20 (am Stecker) kann jeweils ein zusätzlicher Taster angeschlossen werden. Dieser muss gegen GND schalten.

An PIN GPIO 8 (TX) und/oder GPIO 22 (am Stecker) kann mit einem 100 Ohm Wiederstand eine LED (Anode) angeschlossen werden. Die Kathode mit GND verbinden.


## Lizenz

Diese Software steht unter der [GNU GPL v3](LICENSE).

---

This repository is derived from the OpenKNX project. Credits to all OpenKNX contributors.
