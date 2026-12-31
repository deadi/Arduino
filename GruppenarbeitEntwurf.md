# 

<span id="anchor"></span>CAS Computer Science 1

Modularbeit :

Back to the roots

Verfasst von : Michele D’Auria, Adrian Eberhard, Patrizia Ellis Huber,
Jan Liechti

Studiengang : Computer Science 1/2026

Fach : Hardwarenahe Programmierung

Dozent : Matthias Bachmann

# 

# <span id="anchor-1"></span>Projektidee

Einen grünen Daumen hat nicht jeder, und da die Pflanzen keine sehr
extrovertierten Wesen sind, schlagen sie nicht zurück, wenn man
vergisst, sie zu giessen. Das soll sich jetzt ändern. Das Ziel unseres
Projektes ist es, den Pflanzen zu ermöglichen, sich zu wehren - es ist
höchste Zeit, dass die Pflanzen die Weltherrschaft an sich reissen!
Unser System soll einerseits den Feuchtigkeitsgehalt des Bodens unserer
Pflanzen messen und andererseits ein Signal auslösen, wenn die Pflanzen
bewässert werden müssen. Als Interface zwischen den Pflanzen und dem
Menschen stehen akustische und visuelle Komponente (Buzzer, LCD-Display,
XXX). Darüber hinaus sollten die Pflanzen mit einem Ultraschallsensor
ausgestattet werden, um unsere Präsenz wahrnehmen zu können. Ob sie dann
darauf postiv oder negativ reagieren, können wir noch nicht sagen...

# <span id="anchor-2"></span>Anforderungen

Adrian

Jan

Michele


Patrizia

# <span id="anchor-3"></span>Entwurf: Schaltplan, Hardware und Software

## Schaltplan

## Hardware

Kapazitiver Bodenfeuchtigkeitssensor v 1.2

Stromanschluss: 5V Batterie

**Variante 1 **(Adrian)****

**Variante 2 **(Jan)****

**Variante 3 **(Michele)****

Arduino Nano 3.0 ATMega328P
LED RGB mit drei 220-Ohm Widerstände
DS3231 RTC Modul
DHT11 Temperatur- und Luftfeuchtigkeitssensor
Capacitive Soil Moisture Sensor v1.2
LCD 1602 Module
Passiver Buzzer
Zwei Buttons
Dupont Wires
Jumper Wires

**Variante **4 (Patrizia)****

## Software

Libraries

**Variante 1 **(Adrian)****
**Variante 2 **(Jan)****
**Variante 3 **(Michele)****
Das LCD-Display kann entweder mit 16 oder mit 4 Pins an das Arduino angeschlossen werden. Je nach Verbindungsart wird eine andere Bibliothek benötigt. Für die Kommunikation mit dem Arduino Nano haben wir die **LiquidCrystal_I2C**-Bibliothek von Martin Kubovčík verwendet (https://github.com/markub3327/LiquidCrystal_I2C).
Für die Kommunikation mit dem DS3231 RTC-Modul wurde die **RTClib**-Bibliothek von Adafruit Industries verwendet. Diese Bibliothek bietet Funktionen zum Einstellen und zum Anzeigen des Datums und der Zeit (https://github.com/adafruit/RTClib/tree/master).
Für die Kommunikation mit dem Temperatur- und Luftfeuchtigkeitssensor wurde die **DHT**-Bibliothek von Adafruit Industries eingesetzt (https://github.com/adafruit/DHT-sensor-library/tree/master).

**Variante 4 **(Patrizia)****

# <span id="anchor-4"></span>Umsetzung

1)  Bodenfeuchtigkeitsmessung

Der Bodenfeuchtigkeitssensor messt die Bodenfeuchtigkeit und gibt den
Wert als Rohwert zurück.

Dieser Rohwert wird in einen Prozentwert umgerechnet.

Je nach Prozentwert werden akustische oder visuelle Signale ausgelöst
(siehe Tabelle).

2)  Temperatur und Luftfeuchtigkeitsmessung

> 

# 

<table>
<tbody>
<tr>
<td></td>
<td>Variante 1: Adrian</td>
<td>Variante 2: Jan</td>
<td>Variante 3: Michele</td>
<td>Variante 4: Paty</td>
</tr>
<tr>
<td>Material</td>
<td></td>
<td></td>
<td><p>LED RGB</p>
<p>LCD Display</p>
<p>Passive Buzzer</p></td>
<td></td>
</tr>
<tr>
<td>Zustände</td>
<td></td>
<td></td>
<td></td>
<td></td>
</tr>
<tr>
<td><strong>Bodenfeuchtigkeit steigt</strong></td>
<td></td>
<td></td>
<td><p>Variert</p>
<p>Tropfen Emoji</p>
<p>Tetris Musik</p></td>
<td></td>
</tr>
<tr>
<td><strong>50%-100%</strong></td>
<td></td>
<td></td>
<td><p>Grün</p>
<p>Happy Emoji + «Slurp, slurp, slurp!»</p></td>
<td></td>
</tr>
<tr>
<td><p><strong>20%-49%</strong></p>
<p><strong></strong></p></td>
<td></td>
<td></td>
<td><p>Orange</p>
<p>Normal Emoji + «Slurp...»</p></td>
<td></td>
</tr>
<tr>
<td><strong>10%-19%</strong></td>
<td></td>
<td></td>
<td><p>Gelb</p>
<p>Sad Emoji + «Where are you, Human?»</p>
<p>Alarm läuft einmal der Stunde</p></td>
<td></td>
</tr>
<tr>
<td><strong>1%-9%</strong></td>
<td></td>
<td></td>
<td><p>Rot</p>
<p>Angry Emoji + «Hey Human! Water, now!»</p></td>
<td></td>
</tr>
<tr>
<td><strong>0%</strong></td>
<td></td>
<td></td>
<td><p>Violett</p>
<p>Dead Emoji + «Why are you so evil?»</p></td>
<td></td>
</tr>
</tbody>
</table>


# <span id="anchor-5"></span>Testablauf
****Gemeinsame Tests****
**Variante 1 **(Adrian)****
**Variante 2 **(Jan)****
**Variante 3 **(Michele)****

**Variante 4 **(Patrizia)****


# <span id="anchor-6"></span>Quellenangaben

# <span id="anchor-7"></span>Anhang

Source-Code
