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
- [ ] Stampa di prova del telaio
- [ ] Primo test della scheda: lettura dell'IMU via USB (programma pronto: [firmware](firmware/README.md))
- [ ] Registrazione di serie reali e conteggio in Python
- [ ] Firmware: conteggio a bordo, BLE, risparmio energetico
- [ ] App per il telefono

## Licenza

[MIT](LICENSE)
