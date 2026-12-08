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

Kapazitiver Bodenfeuchtigkeitssensor v 2.0

Ultraschall Distanzmesser HC-SR04

Stromanschluss: 5V Batterie

**Variante 1 **(Adrian)****

**Variante 2 **(Jan)****

**Variante 3 **(Michele)****

LED RGB

Drei 220-Ohm Widerstände

Drei Jumper Wire

LCD Display 16x2

220-Ohm Widerstand

10k-Ohm Potentiometer

12 F-to-M Dupont Wire

Passive Buzzer

**Variante **4 (Patrizia)****

## Software

Libraries

LiquidCrystal (für das LCD-Display)

# <span id="anchor-4"></span>Umsetzung

1)  Bodenfeuchtigkeitsmessung

Der Bodenfeuchtigkeitssensor messt die Bodenfeuchtigkeit und gibt den
Wert als Rohwert zurück.

Dieser Rohwert wird in einen Prozentwert umgerechnet.

Je nach Prozentwert werden akustische oder visuelle Signale ausgelöst
(siehe Tabelle).

2)  Personenerkennung

> 

Der Ultraschall Distanzmesser dient dazu, die Präsenz von Personen in
der Nähe der Pflanze wahrzunehmen.

Der Sensor gibt eine Distanz in Zentimeter zurück.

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
<p>LCD Display 16x2</p>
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
<td><strong>50%-100%</strong></td>
<td></td>
<td></td>
<td><p>Grün</p>
<p>Happy face + «Slurp, slurp, slurp!»</p></td>
<td></td>
</tr>
<tr>
<td><p><strong>20%-49%</strong></p>
<p><strong></strong></p></td>
<td></td>
<td></td>
<td><p>Orange</p>
<p>Normal face + «Slurp...»</p></td>
<td></td>
</tr>
<tr>
<td><strong>10%-19%</strong></td>
<td></td>
<td></td>
<td><p>Rot blinkt langsam (Tempo: XX)</p>
<p>Sad face + «Where are you, Human?»</p></td>
<td></td>
</tr>
<tr>
<td><strong>1%-9%</strong></td>
<td></td>
<td></td>
<td><p>Rot blinkt schnell (Tempo: XX)</p>
<p>Angry face + «Hey Human! Water, now!»</p>
<p>Ton einmal der Stunde</p></td>
<td></td>
</tr>
<tr>
<td><strong>0%</strong></td>
<td></td>
<td></td>
<td><p>Rot</p>
<p>Dead face + «Why are you so evil?»</p></td>
<td></td>
</tr>
</tbody>
</table>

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
<td>Zustandsänderungen</td>
<td></td>
<td></td>
<td></td>
<td></td>
</tr>
<tr>
<td><p><strong>50% auf 49%</strong></p>
<p><strong></strong></p></td>
<td></td>
<td></td>
<td><p>Farbe ändert auf Orange</p>
<p>Face und Text ändern</p></td>
<td></td>
</tr>
<tr>
<td><strong>20% auf 19%</strong></td>
<td></td>
<td></td>
<td><p>Farbe ändert auf Rot und fängt an zu blinken</p>
<p>Face und Text ändern</p></td>
<td></td>
</tr>
<tr>
<td><strong>10% auf 9%</strong></td>
<td></td>
<td></td>
<td><p>Blinkt schneller</p>
<p>Face und Text ändern</p>
<p>Ton einmal der Stunde</p></td>
<td></td>
</tr>
<tr>
<td><strong>1% auf 0%</strong></td>
<td></td>
<td></td>
<td><p>Farbe ändert auf konstante Rot</p>
<p>Face und Text ändern</p>
<p>Sad song</p></td>
<td></td>
</tr>
<tr>
<td><strong>auf bis 100%</strong></td>
<td></td>
<td></td>
<td><p>Farbe je nach Wert blinkend</p>
<p>«WAAAATER! Thank you, human. \n Love you &lt;3»</p>
<p>Passive Buzzer: Mario star music</p></td>
<td></td>
</tr>
</tbody>
</table>

# <span id="anchor-5"></span>Testablauf

# <span id="anchor-6"></span>Quellenangaben

# <span id="anchor-7"></span>Anhang

Source-Code
