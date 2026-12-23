# Firmware

## prova_imu

Primo test della scheda, **solo via USB e senza batteria**: controlla che sia la versione Sense
e trasmette accelerometro e giroscopio a 104 Hz in CSV.

1. In Arduino IDE, *File > Preferenze > URL aggiuntivi*:
   `https://files.seeedstudio.com/arduino/package_seeeduino_boards_index.json`
2. *Gestore schede*: installare **Seeed nRF52 Boards** (non la versione "mbed-enabled").
3. Scegliere la scheda **Seeed XIAO nRF52840 Sense**, caricare e aprire il monitor seriale a 115200.
4. Tenere la scheda ferma per un secondo.

| Risultato | Significato |
|---|---|
| LED verde, `# OK`, righe di numeri | La scheda funziona |
| LED rosso, "l'IMU non risponde" o "bus I2C bloccato" | Probabilmente non è la Sense |
| LED rosso, "atteso circa 1 g" | Scheda mossa durante il controllo: premere reset e riprovare |

Se la porta non compare, premere due volte in fretta il reset per entrare nel bootloader.

### Esito sulla scheda (23/12/2026, Seeed nRF52 Boards 1.1.13)

| Misura | Valore |
|---|---|
| WHO_AM_I | 0x6A (LSM6DS3TR-C): la scheda è la Sense |
| Accelerazione da ferma | 1,002 g |
| Frequenza reale | 107,5 Hz (nominale 104 Hz) |
| Errore a riposo del giroscopio | circa +1,9 / -4,2 / -0,9 gradi/s su x / y / z |

Il conteggio deve quindi usare i tempi misurati, non i 104 Hz nominali, e togliere l'errore a riposo
del giroscopio prima di integrare.

## debug_ble

Trasmette i dati grezzi dell'IMU via Bluetooth, per registrare le serie. Il sensore si chiama `RepSensor`.

| Stato | Comportamento |
|---|---|
| Attesa | IMU spenta. Annuncio ogni 100 ms per 30 s, poi ogni 1022 ms |
| Attivo | IMU accesa a 104 Hz nominali; un lampo blu ogni 10 s |
| Spento | System OFF, dopo tre lampi rossi. Si riaccende collegando la USB o con il reset |

Se resta collegato 5 minuti senza trasmettere, si scollega. Con la batteria sotto 3,3 V si spegne.
Un watchdog da 10 s riavvia la scheda se il programma si blocca.

### Protocollo

UUID: `7a1eXXXX-5b0c-4f7e-9d3a-2c6b8e4f1a90`. Valori little-endian.

| XXXX | Caratteristica | Contenuto |
|---|---|---|
| 0001 | Servizio | |
| 0002 | Dati (notify) | Pacchetti di campioni |
| 0003 | Comandi (write, 1 byte) | `0x00` ferma, `0x01` avvia, `0x02` spegni (ignorato con la USB collegata) |
| 0004 | Stato (read, notify ogni 10 s) | `u8` versione, `u8` attivo, `u8` errore, `u8` USB, `u16` batteria in mV |

Pacchetto dati: `u16` sequenza, `u8` n campioni, `u8` riservato, `u32` tempo in ms del primo campione,
poi n volte `i16` gx, gy, gz, ax, ay, az.

- Accelerazione: 0,000244 g per unità (±8 g). Giroscopio: 0,035 gradi/s per unità (±1000 gradi/s).
- La sequenza riparte da 0 a ogni avvio: un salto indica pacchetti persi.
- Con MTU 247 ogni pacchetto ha 10 campioni. Con l'MTU minimo (23) ne ha 1: l'app deve chiedere 247.
- Errori: 1 = IMU assente, 2 = lettura IMU fallita, 3 = spegnimento rifiutato perché la USB è collegata.
- Il collegamento non è protetto: chiunque sia nei paraggi può leggere i dati o spegnere il sensore.
  Accettabile per il debug, da rivedere nella versione finale.

### Prove del 23/12/2026 (scheda su USB, senza batteria, PC a breve distanza)

| Prova | Esito |
|---|---|
| Due registrazioni consecutive da 22 s | 0 pacchetti persi, 107,5 Hz, un pacchetto ogni 91-94 ms |
| Avvio, arresto e nuovo collegamento | Funzionano |
| Spegnimento con USB collegata | Rifiutato con errore 3, come previsto |
| Consumo in attesa, spegnimento reale, soglia di batteria scarica | **Da provare con la batteria** |

`strumenti/ricevi_ble.py` riceve i dati sul PC e li salva in CSV. La decodifica è verificata sui dati
di queste prove; la parte di collegamento (libreria `bleak`) è ancora da provare.

## prova_schermo

Prova da banco dello schermo ST7789 240 x 240 a 7 pin e dei due pulsanti. **Solo via USB, senza batteria.**
Fare i collegamenti con la USB scollegata.

| Schermo | XIAO |
|---|---|
| GND | GND |
| VCC | 3V3 (non 5V) |
| SCL | D8 |
| SDA | D10 |
| RES | D0 |
| DC | D1 |
| BLK | D2 |

| Pulsante | Un piedino | Piedino opposto in diagonale |
|---|---|---|
| 1 | D3 | GND |
| 2 | D4 | GND |

I piedini di questi pulsanti sono uniti a coppie: prendendone due in diagonale non si sbaglia.

Si devono vedere rosso, verde e blu, poi una cornice bianca intera con due riquadri grigi che diventano
verdi premendo i pulsanti. Dopo 15 s lo schermo si spegne e un pulsante lo riaccende.

| Problema | Causa probabile |
|---|---|
| Schermo nero e spento | BLK, VCC o GND |
| Schermo illuminato ma vuoto | SCL, SDA, DC o RES |
| Colori sbagliati | Ordine o inversione dei colori: si corregge nel programma |
| Cornice tagliata | Area del pannello spostata: si corregge nel programma |

Stato: compila, da provare con i pezzi.

## Attenzione a P1.08 (alimentazione dell'IMU)

P1.08 alimenta l'IMU e i pull-up del suo bus I2C. Con il pilotaggio standard di `pinMode(OUTPUT)`
il pin resta a 0: SDA e SCL rimangono basse e la libreria Wire, che aspetta senza limite di tempo,
blocca il programma senza messaggi. Serve il pilotaggio ad alta corrente (H0H1), come fa anche la
[libreria Seeed](https://github.com/Seeed-Studio/Seeed_Arduino_LSM6DS3): vedi `accendiImu()`.

## Attenzione a P0.14

All'avvio il pacchetto Seeed (`initVariant()`, versione 1.1.13) porta P0.14 / `VBAT_ENABLE` a livello
**alto**. Con la batteria collegata, P0.31 può superare il suo limite di tensione
([wiki Seeed, Q3](https://wiki.seeedstudio.com/XIAO_BLE/)). Ogni programma deve cominciare con:

```cpp
pinMode(VBAT_ENABLE, OUTPUT);
digitalWrite(VBAT_ENABLE, LOW);
```
