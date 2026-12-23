# 001 - Niente interruttore: il telefono sveglia il sensore

**Stato:** aggiornata dalla [002](002-schermo-e-pulsanti.md), che aggiunge due pulsanti.

## Problema

L'interruttore previsto non è disponibile. Si può farne a meno e attivare il sensore
collegandosi dal telefono?

## Vincolo

In *System OFF*, il sonno più profondo dell'nRF52840, la radio è spenta: il chip si sveglia solo
con un GPIO, il comparatore LPCOMP, un campo NFC, la tensione sulla USB o un reset [1].
Una connessione BLE quindi **non può** svegliarlo.

## Scelta

Tre stati:

| Stato | Cosa è acceso | Si esce con |
|---|---|---|
| **Attesa** (System ON idle) | Annuncio BLE ogni 1-2 s, IMU spenta | Connessione dal telefono -> Attivo |
| **Attivo** | IMU, conteggio, connessione BLE | Disconnessione o inattività -> Attesa |
| **Spento** (System OFF) | Niente | Cavo USB o reset -> Attesa |

Si va in *Spento* con un comando dall'app (viaggi, lunghi periodi fermi) e in automatico con la
batteria quasi scarica.

## Autonomia (stime, non misure)

La cella è dichiarata da 150 mAh e misura 3 x 22 x 21 mm, protezione compresa: sarebbero circa
400 Wh/L, contro i 272 Wh/L della cella da 150 mAh prevista nel brief (4 x 17 x 30 mm).
La capacità reale potrebbe quindi essere più bassa: in proporzione al volume, circa 100 mAh.
Fino a una misura di scarica, i conti prudenti sono quelli della colonna da 100 mAh.

| Caso | Corrente ipotizzata | Con 150 mAh | Con 100 mAh |
|---|---|---|---|
| Attesa | 30 µA | circa 210 giorni | circa 140 giorni |
| Risveglio con il movimento (scartato) | 180 µA, misura di un utente sul forum Seeed [2] | circa 35 giorni | circa 23 giorni |
| Attivo, caso peggiore | 40 mA | circa 3,7 ore | circa 2,5 ore |

I 30 µA valgono solo se il firmware spegne IMU, microfono, LED e flash QSPI.

## Conseguenze

- Il firmware deve usare il **watchdog**: senza interruttore è lui a riavviare la scheda se si blocca.
- Il coperchio ha un **foro da 1,4 mm** sul pulsante di reset.
- Il case si accorcia di circa 6 mm e la batteria resta sempre collegata, quindi si ricarica
  appena si inserisce il cavo.
- Durante il montaggio la batteria si salda **per ultima**: da quel momento la scheda è alimentata.
- La ricarica a circa 50 mA [3] va bene in entrambi i casi (0,3C con 150 mAh, 0,5C con 100 mAh).
  Non attivare i 100 mA finché la capacità non è verificata.

## Fonti

1. Nordic, nRF52840 Product Specification, capitolo POWER: https://docs.nordicsemi.com/r/bundle/ps_nrf52840/page/power.html
2. Forum Seeed, consumi in sleep: https://forum.seeedstudio.com/t/sleep-current-of-xiao-nrf52840-deep-sleep-vs-light-sleep/271841?page=2
3. Wiki Seeed XIAO nRF52840: https://wiki.seeedstudio.com/XIAO_BLE/
