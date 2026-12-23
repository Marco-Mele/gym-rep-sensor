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
