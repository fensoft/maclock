# Maclock-Benutzerhandbuch

[English](manual.md) · [Français](manual.fr.md) · [Español](manual.es.md) ·
**Deutsch** · [Italiano](manual.it.md)

Dieses Handbuch erklärt die Bedienung von Maclock. Aufbau und Installation
stehen in der [Bauanleitung](BUILD.md).

## 1. Maclock kennenlernen

Maclock besitzt Touchscreen, Drehregler, zwei Fronttasten, oberen
Berührungssensor und Diskettenhebel.

| Bedienelement | Uhr | Macintosh-Emulator |
| --- | --- | --- |
| Drehregler | Helligkeit oder Navigation ohne Touchscreen | Helligkeit |
| Uhrtaste | Konfiguration, Alarm beenden, Display wecken | Eingabe |
| Alarmtaste | Alarme und Timer, Schlummern, Display wecken | Escape |
| Uhr + Alarm | Konfiguration | Emulator sicher verlassen |
| Touchscreen | Menüs und Zeiger | Zeiger bewegen |
| Oberer Sensor | Vorübergehend volle Helligkeit oder Schlummern | Mausklick |

Ohne Touchscreen bewegt der Drehregler die blinkende Auswahl; der obere Sensor
bestätigt. Auf Uhr und Bildschirmschonern regelt er die Helligkeit. Kalibrierung
und Emulator bleiben bis zum Anschließen und Neustart deaktiviert.

![Auswahl mit dem Drehregler](img/manual/touchless-focus.png)

## 2. Erste Schritte

Maclock anschließen, beim wechselnden Diskettensymbol die Diskette einlegen und
den Start abwarten. Danach erscheint das gewählte Zifferblatt.

| Konfiguration | Macintosh-Uhr |
| --- | --- |
| ![](img/manual/de/configuration-hub.png) | ![](img/manual/clock-macintosh.png) |

Kommt eine Startwarnung nach einem Neustart wieder, siehe
[Fehlerbehebung](TROUBLESHOOTING.md).

## 3. Konfiguration

Auf der Uhr **Uhr** drücken oder die Taste beim Einschalten halten.

- **Allgemein** — Sprache, Region, Datum und Uhrzeit.
- **Anzeige** — Zifferblätter, Darstellung, Bildschirmschoner und Nachtmodus.
- **Ton** — Glockenschlag, Klänge, Lautstärke und Ruhezeiten.
- **System** — Start, WLAN, Aktualisierungen, Werkzeuge und Über.

**Bereiche** öffnet die Bereichsauswahl, **Beenden** kehrt zur Uhr zurück.
Unter **System > Start** lässt sich Uhr oder Emulator sofort öffnen und als
Startmodus speichern. Auch letzte, niedrigste oder volle Helligkeit ist wählbar.

| Starthelligkeit | Startmodus |
| --- | --- |
| ![](img/manual/de/preferences.png) | ![](img/manual/de/start-mode.png) |

## 4. Sprache, Region, Datum und Uhrzeit

Unter **Allgemein > Sprache** English, Français, Español, Deutsch oder Italiano
wählen. **Allgemein > Regional** bestimmt Datumsreihenfolge, 12/24 Stunden und
Celsius/Fahrenheit.

Die fünf Sprachen gelten für das Gerät, das Web-Bedienfeld, eingebaute
Zifferblätter, Ladebildschirme, Wetterbezeichnungen und die `{tr.*}`-Einträge
eigener Projekte. Produktnamen bleiben unverändert.

| Sprache | Region |
| --- | --- |
| ![](img/manual/de/language.png) | ![](img/manual/de/regional.png) |

Unter **Allgemein > Datum / Uhrzeit** einen Wert auswählen und mit **-** oder
**+** ändern. Gedrückthalten wiederholt die Änderung.

![Datum und Uhrzeit](img/manual/de/date-time.png)

## 5. Zifferblätter und Anzeige

Unter **Anzeige > Zifferblatt** wählst du ein integriertes oder eigenes
Zifferblatt aus. Mit **Weiter** öffnest du die **Zifferblatt-Einstellungen**.
Hier kannst du die Animationsgeschwindigkeit, das Blinken des Doppelpunkts,
die kontinuierliche Bewegung des Sekundenzeigers und die Sekundenanzeige
einstellen. Die Wirkung hängt vom Zifferblatt ab. Bei eigenen Projekten
steuert **Sekunden anzeigen** auch die davon abhängigen Ebenen.

| Zifferblatt | Zifferblatt-Einstellungen |
| --- | --- |
| ![Zifferblatt](img/manual/de/clock-face.png) | ![Zifferblatt-Einstellungen](img/manual/de/face-style.png) |

| Macintosh | Kompakt | Analog |
| --- | --- | --- |
| ![](img/manual/clock-macintosh.png) | ![](img/manual/clock-compact.png) | ![](img/manual/clock-analog.png) |

| Flip | Kilometerzähler | Mac OS 8 |
| --- | --- | --- |
| ![](img/manual/clock-flip.png) | ![](img/manual/clock-odometer.png) | ![](img/manual/clock-macos8.png) |

Eigene Zifferblätter können übersetzte Texte enthalten und Ebenen nur bei
aktivem Wecker anzeigen. Die Editorvorschau ändert die Auswahl am Gerät nicht.

## 6. Bildschirmschoner

Unter **Anzeige > Bildschirmschoner** zeigt **Wiedergabe** eine Vorschau, ohne
die gespeicherte Wahl zu ändern. **Zufällig** wechselt Modi, **Aus** deaktiviert
den automatischen Start.

![Bildschirmschoner-Einstellungen](img/manual/de/screensaver.png)

| After Dark | Sternenfeld | Springender Mac |
| --- | --- | --- |
| ![](img/manual/screensaver-after-dark.png) | ![](img/manual/screensaver-starfield.png) | ![](img/manual/screensaver-bouncing-mac.png) |

| Matrix-Regen | Röhren | Fliegende Uhren |
| --- | --- | --- |
| ![](img/manual/screensaver-matrix-rain.png) | ![](img/manual/screensaver-pipes.png) | ![](img/manual/screensaver-flying-clocks.png) |

| Fliegende Toaster | Laufschrift | Digitale Regenuhr |
| --- | --- | --- |
| ![](img/manual/screensaver-flying-toasters.png) | ![](img/manual/screensaver-marquee.png) | ![](img/manual/screensaver-digital-rain-clock.png) |

| Mystify | Aquarium | Spiel des Lebens |
| --- | --- | --- |
| ![](img/manual/screensaver-mystify.png) | ![](img/manual/screensaver-aquarium.png) | ![](img/manual/screensaver-life.png) |

| Labyrinth | Fehlerparade | Regenfenster |
| --- | --- | --- |
| ![](img/manual/screensaver-maze.png) | ![](img/manual/screensaver-error-parade.png) | ![](img/manual/screensaver-rainy-window.png) |

| Feuerwerk | Foto-Diashow |
| --- | --- |
| ![](img/manual/screensaver-fireworks.png) | ![](img/manual/screensaver-photo-slideshow.png) |

Fotos für die Diashow werden in der Bildschirmschoner-App des Web-Bedienfelds
hinzugefügt, angesehen und gelöscht.

## 7. Nachtmodus

Unter **Anzeige > Nacht** Zeitplan und Beginn/Ende einstellen sowie Dimmen oder
Ausschalten wählen. Uhr und Alarme bleiben aktiv. Touchscreen, oberer Sensor
oder eine Fronttaste wecken die Anzeige vorübergehend.

| Zeitplan | Verhalten |
| --- | --- |
| ![](img/manual/de/night-schedule.png) | ![](img/manual/de/night-behavior.png) |

## 8. Alarme

**Alarm** drücken, **Alarm** und einen der acht Einträge wählen. Uhrzeit,
Wiederholung oder einmaligen Alarm, Bezeichnung, Klang und Lautstärke einstellen.
Ansteigende Lautstärke und Sonnenaufgangsanzeige sind optional. Mit
**Speichern** abschließen.

| Auswahl | Alarm | Uhrzeit |
| --- | --- | --- |
| ![](img/manual/alarm-timer-home.png) | ![](img/manual/alarm-selection.png) | ![](img/manual/alarm-time.png) |

| Tage | Klang | Lautstärke |
| --- | --- | --- |
| ![](img/manual/alarm-days.png) | ![](img/manual/alarm-sound.png) | ![](img/manual/alarm-volume.png) |

Ein einmaliger Alarm deaktiviert sich nach dem Klingeln. Für neun Minuten
Schlummern Alarm drücken, den oberen Sensor berühren oder **Schlummern** wählen.
Uhr oder **Beenden** stoppt ihn.

## 9. Timer

Unter **Alarm > Timer** einen der drei unabhängigen Timer auswählen. Die Dauer
mit **-10**, **-1**, **+1**, **+10** einstellen. Unter **Bezeichnung** einen
Namen auswählen oder im Webpanel eingeben. **Start** drücken. **Stopp** gilt
nur für den ausgewählten Timer. Das Zifferblatt zeigt die kürzeste Restzeit.
Abgelaufene Timer klingeln nacheinander, nach den Weckern. Beim Neustart
bleiben nur die Einstellungen erhalten.

![Timer](img/manual/timer-editor.png)

## 10. Stundenschlag

Unter **Ton** keinen, stündlichen oder viertelstündlichen Schlag sowie Klang,
Lautstärke und Ruhezeiten wählen.

| Häufigkeit | Klang | Lautstärke | Ruhezeit |
| --- | --- | --- | --- |
| ![](img/manual/de/chime-mode.png) | ![](img/manual/de/chime-sound.png) | ![](img/manual/de/chime-volume.png) | ![](img/manual/de/quiet-hours.png) |

## 11. WLAN und Wetter

WLAN ist optional. **System > WLAN > WLAN einrichten** öffnen, QR-Code scannen,
Netzwerk und Kennwort sowie Stadt und Land eingeben. Danach kann Maclock Zeit
synchronisieren, Wetter anzeigen, Updates suchen und das Web-Bedienfeld öffnen.

| WLAN | Einrichtungs-QR-Code |
| --- | --- |
| ![](img/manual/de/wifi.png) | ![](img/manual/wifi-setup-qr.png) |

## 12. Web-Bedienfeld

Für Sicherungen, Mini-vMac-Dateien, MQTT-Zugangsdaten und Updates am Gerät **System → Wi-Fi → Web: 5 Min.** wählen. Alle Geräte im lokalen Netzwerk erhalten Zugriff. Mit **Sperren** den Zugriff beenden. Eigene Emulatordateien bereitstellen; es erfolgt kein automatischer Download.

Im selben Netzwerk die Adresse aus **System > Werkzeuge > Diagnose** öffnen.
Am Computer einmal zum Markieren und doppelt zum Öffnen klicken; auf Touchgeräten
einmal tippen. Fenster schließen oder außerhalb klicken, um zurückzukehren.

![Web-Bedienfeld](img/manual/control-panel-launcher.png)

Das Bedienfeld verwaltet Darstellung, Standort, Bildschirmschoner, Timer,
Alarme, Nachtmodus, Glockenschlag, Klänge, Updates, Sicherungen und
Emulatordateien. Beim Schließen ungespeicherter Änderungen kann man weiter
bearbeiten oder verwerfen.

Mit **Zifferblatt-Editor** und **Ladebildschirm-Editor** lassen sich Projekte
erstellen, speichern, umbenennen, duplizieren, schützen oder löschen. Projekte
können als JSON oder ZIP importiert und exportiert werden; benötigte PNG-Dateien
werden zum jeweiligen Projekt hochgeladen. Die Vorschau des Ladebildschirm-
Editors kann angeschlossene I2C-Module darstellen. Unter **Darstellung** wird
der gewünschte Ladebildschirm gewählt und als Vorschau angezeigt; dort gehören
auch projektspezifischer Klang und Lautstärke dazu.

Im **Sound-Manager** MP3 ablegen/auswählen, von einer URL importieren, MyInstants
durchsuchen, vorhören und eigene Klänge löschen. Eingebaute Klänge bleiben.

![Sound-Manager](img/manual/sound-manager-web.png)

**Konfigurationssicherung**

| ZIP-Inhalt | Bei Auswahl |
|---|---|
| Einstellungen und Wecker + MQTT | Übernimmt Einstellungen und Touch-Kalibrierung |
| Töne | Ersetzt gleichnamige heruntergeladene Töne |
| Zifferblätter | Stellt Zifferblätter mit Bildern wieder her |
| Ladebildschirme | Stellt Ladebildschirme mit Bildern wieder her |
| Fotos | Ersetzt gleichnamige Fotos |
| Disketten | Ersetzt enthaltene Disketten 1–9 |
| ROM | Ersetzt vMac.ROM, falls enthalten |

Passwörter sind ausgeschlossen. ZIP vertraulich behandeln: Disketten und ROM können private oder lizenzierte Inhalte enthalten. Nur Dateien mit gleichem Pfad werden ersetzt.

ZIP auswählen und die Kategorien abwählen, die unverändert bleiben sollen. Anfangs
sind alle sieben ausgewählt. Vor dem Bestätigen neue und zu ersetzende Dateien
sowie den freien Speicher in der Vorschau prüfen. Die Einstellungen umfassen
Wecker, Touch-Kalibrierung und MQTT-Einstellungen ohne Passwörter. Bei einem
Broker-Konflikt die Einstellungen abwählen oder das MQTT-Passwort nur dann
löschen, wenn es erneut eingegeben werden kann.

**MQTT** ermöglicht optional die
Verbindung mit kompatibler Hausautomation.

Fehlen Projekte oder deren Bilder nach einem Zurücksetzen des Desktop-Simulators,
die Sicherung wieder importieren oder das LittleFS mit den eingebauten Projekten
erneut hochladen. Ein LittleFS-Upload aktualisiert eingebaute Zifferblatt- und
Ladebildschirmprojekte, kann aber Emulator-Disketten und eigene heruntergeladene
Medien überschreiben. Diese vorher separat sichern.

## 13. Softwareaktualisierungen

**System > Softwareaktualisierung** oder die entsprechende Web-App öffnen.

| Aktualisierungsseite | Neue Version |
| --- | --- |
| ![](img/manual/de/software-update-page.png) | ![](img/manual/software-update.png) |

**Aktualisieren**, **Später** oder **Ignorieren** wählen. Strom und WLAN bis zum
Ende angeschlossen lassen. Nach einer Unterbrechung neu starten und die Wiederherstellung abwarten. Unvollständige Downloads erneut starten. Eigene Klänge und Emulatordateien bleiben erhalten; bei Platzmangel
nicht benötigte Klänge löschen.

## 14. Werkzeuge und Über

**System > Werkzeuge** enthält Diagnose und Wartung. Diagnose zeigt den Zustand
der Hauptfunktionen. **Über** zeigt Autor und Projekt-QR-Code.

| Werkzeuge | Diagnose | Über |
| --- | --- | --- |
| ![](img/manual/de/tools.png) | ![](img/manual/diagnostics.png) | ![](img/manual/de/about.png) |

## 15. Macintosh-Emulator

Nur mit Touchscreen verfügbar. Ziehen bewegt den Zeiger, oberer Sensor klickt,
Uhr ist Eingabe und Alarm Escape. Der Drehregler ändert die Helligkeit.
**Uhr + Alarm** zwei Sekunden halten, um vor dem Ausschalten sicher zu beenden.

| Über diesen Macintosh | MacPaint |
| --- | --- |
| ![](img/emulator_about.jpg) | ![](img/emulator_paint.jpg) |

**Mini-vMac-Dateien** im Web-Bedienfeld sichert, ersetzt oder ergänzt Dateien.
Wichtige Daten vorher sichern und nur rechtmäßig nutzbare Software verwenden.

## 16. Touchscreen-Kalibrierung

Wenn Berührungen nicht zu den Elementen passen, Konfiguration öffnen und Uhr
erneut drücken. Die vier Kreuze der Reihe nach berühren und loslassen. Uhr
bricht ohne Speichern ab.

![Kalibrierungskreuz](img/manual/touch-calibration.png)
