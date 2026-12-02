# Rotary PBX Telephone Exchange

Een Arduino-gebaseerde telefooncentrale (PBX) ontworpen voor klassieke **rotary phones (draaischijftelefoons)**. Dit project simuleert een eenvoudige telefooncentrale met nummerkeuze, belsignalering, verbindingen en SIT-tonen via relais en een LCD-display.

> ⚠️ Dit systeem is uitsluitend ontworpen voor rotary phones met pulskiezen. DTMF-toestellen (druktoetstelefoons) worden niet ondersteund.

---

## Functies

- Ondersteuning voor rotary dial pulskiezen
- LCD-weergave (16x2 I2C)
- Weergave van hoornstatus via custom LCD-iconen
- Ringgenerator met realistisch belpatroon
- Ondersteuning voor meerdere extensies
- Verbinding detectie via hook switch
- SIT (Special Information Tone) voor ongeldige nummers
- Kiestoon wanneer de hoorn wordt opgenomen
- Seriële bediening via USB
- Statusindicatie via LED
- Relaisaansturing voor externe telefoontoestellen

---

## Hardware

### Vereist

- Arduino Mega 2560
- 16x2 LCD met I2C-interface (adres 0x27)
- Rotary telefoon
- 2 relaismodules
- Speaker of piezo buzzer
- Status LED
- Diverse bekabeling

### Aansluitingen

| Functie | Arduino Pin |
|----------|-----------|
| Speaker | D2 |
| Hook Switch | D7 |
| Rotary Pulse Contact | D8 |
| Rotary Lock Contact | D9 |
| Status LED | D12 |
| Relais lijn 951 | D53 |
| Relais lijn 101 | D52 |
| LCD SDA | SDA |
| LCD SCL | SCL |

---

## Ondersteunde nummers

| Nummer | Functie |
|----------|----------|
| 951 | Activeert lijn 1 (relais 53) |
| 101 | Activeert lijn 2 (relais 52) |
| Overige nummers | SIT-tone |

---

## Werking

### 1. Nummer kiezen

Wanneer de gebruiker de hoorn opneemt, klinkt een kiestoon.

De draaischijf genereert pulsen die worden omgezet naar cijfers. Na het kiezen van drie cijfers wordt het nummer verwerkt.

### 2. Oproep

Bij een geldig nummer:

- Het systeem wacht tot de beller oplegt.
- Na het opleggen start de ringing-sequentie.
- Het corresponderende relais wordt aangestuurd.

### 3. Ringing patroon

Het belpatroon bestaat uit:

- 2 seconden relais AAN
- 6 seconden relais UIT

Tijdens de pauze wordt gecontroleerd of de opgebelde partij heeft opgenomen.

### 4. Verbinding

Bij opnemen van de opgebelde telefoon:

- Ringing stopt
- LED gaat branden
- LCD toont "VERBONDEN"

### 5. Ongeldig nummer

Wanneer een niet-ondersteund nummer wordt gekozen:

- De SIT-tone wordt geactiveerd
- Het systeem blijft de SIT-sequentie herhalen totdat de hoorn wordt neergelegd

---

## Seriële commando's

Via de Arduino Serial Monitor (9600 baud):

| Commando | Functie |
|-----------|----------|
| 951 | Start lijn 1 ringing |
| 101 | Start lijn 2 ringing |
| s | Stop alle ringing/SIT processen |
| ander nummer | Activeert SIT-tone |

---

## LCD Indicaties

### Startscherm

```
TELEFOONCENTRALE
 COPYRIGHT CV08
```

### Gereed

```
TEL.
KLAAR
```

### Nummer kiezen

```
> 951
```

### Verbonden

```
VERBONDEN
```

### Ongeldig nummer

```
SIT ACTIEF
```

---

## Toekomstige uitbreidingen

Mogelijke uitbreidingen:

- Ondersteuning voor meer extensies
- Meerdere gelijktijdige gesprekken
- Volledige PBX-routing
- Intern bellen tussen toestellen
- Telefoonboek
- Wachtrijen
- Gesprekslogging
- DTMF-ondersteuning
- Voicemail
- Ethernet/Web-interface

---

## Software

### Gebruikte bibliotheken

```cpp
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
```

### Arduino IDE

Ontwikkeld voor:

- Arduino IDE 2.x
- Arduino Mega 2560

---

## Auteur

CV08

Arduino Rotary PBX Project

Gebouwd als een experimentele telefooncentrale voor klassieke draaischijftelefoons.