# Sensore indossabile per contare le ripetizioni

Un sensore piccolo, da agganciare con una clip, che in palestra conta le ripetizioni,
ne misura la durata e invia i dati al telefono via Bluetooth Low Energy.
In seguito stimerà velocità e perdita di velocità nella serie (velocity-based training).

- **Scheda:** Seeed XIAO nRF52840 Sense (BLE + IMU a 6 assi LSM6DS3TR-C)
- **Alimentazione:** LiPo 1S ricaricata dalla USB-C della scheda
- **Case:** PETG, modellato in Fusion

## Stato

- [x] Brief e scelta dei componenti: [docs/progetto.md](docs/progetto.md)
- [x] Case v1, poi v2 per la batteria definitiva: [cad/README.md](cad/README.md)
- [x] Primo test della scheda: lettura dell'IMU via USB: [firmware/README.md](firmware/README.md)

**1. Dispositivo**

- [ ] Prova da banco di schermo e pulsanti: [collegamenti](firmware/README.md#prova_schermo)
- [ ] Case v3 con schermo e due pulsanti
- [ ] Stampa del telaio e prova d'incastro con tutti i pezzi (batteria non saldata)
- [x] Firmware di debug: dati grezzi via BLE e attesa, provato via USB: [firmware/README.md](firmware/README.md)
- [ ] Saldatura della batteria: solo con quel firmware già caricato, perché senza interruttore
      la scheda resta sempre alimentata
- [ ] Con la batteria: misura del consumo in attesa, prova di spegnimento e ricarica
- [ ] Stampa finale e montaggio

**2. Raccolta dati**

- [ ] App di debug per Android: registra le serie con esercizio e ripetizioni reali
- [ ] Registrazione di serie vere in palestra
- [ ] Algoritmo di conteggio in Python, verificato su quelle serie

**3. Versione finale**

- [ ] Firmware: conteggio a bordo
- [ ] App finale

## Licenza

[MIT](LICENSE)
