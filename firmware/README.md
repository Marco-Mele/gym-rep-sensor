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
| LED rosso, "l'IMU non risponde" | Probabilmente non è la Sense |
| LED rosso, "atteso circa 1 g" | Scheda mossa durante il controllo: premere reset e riprovare |

Se la porta non compare, premere due volte in fretta il reset per entrare nel bootloader.

Stato: compila con Seeed nRF52 Boards 1.1.13 e supera una prova con IMU simulata.
Da provare sulla scheda.

## Attenzione a P0.14

All'avvio il pacchetto Seeed (`initVariant()`, versione 1.1.13) porta P0.14 / `VBAT_ENABLE` a livello
**alto**. Con la batteria collegata, P0.31 può superare il suo limite di tensione
([wiki Seeed, Q3](https://wiki.seeedstudio.com/XIAO_BLE/)). Ogni programma deve cominciare con:

```cpp
pinMode(VBAT_ENABLE, OUTPUT);
digitalWrite(VBAT_ENABLE, LOW);
```
