# Progetto: sensore indossabile per contare ripetizioni in palestra

> Brief iniziale: obiettivo, componenti e piano, con la batteria e l'interruttore previsti all'inizio.
> Le scelte successive sono in `docs/decisioni/`.

---

## 1. Obiettivo

Un sensore piccolo, da indossare sull'avambraccio o sul busto, che durante l'allenamento:

1. **conta le ripetizioni**;
2. **misura la durata di ogni ripetizione** (eventualmente separando la fase concentrica da quella eccentrica);
3. in seguito: stima la **velocità** e la **perdita di velocità** nella serie (velocity-based training), per capire quando aumentare il carico.

I dati vanno al telefono via **Bluetooth Low Energy** (telefono: Samsung Galaxy S24).

### Scelte già fatte e perché
- **Un solo sensore indossabile**, non due sui manubri.
- **Niente encoder a filo** (scartato): si usa solo un'**IMU** (accelerometro e giroscopio).
- **Indossabile con clip stile Garmin Running Dynamics Pod**: si aggancia alla maglia, ai pantaloncini o a un elastico per capelli usato come braccialetto.
- **Interruttore fisico** per accendere e spegnere. Basta anche per riavviare se il firmware si blocca, quindi un connettore per la batteria non è necessario.

---

## 2. Componenti

| Componente | Modello | Note |
|---|---|---|
| Microcontrollore | **Seeed XIAO nRF52840 Sense** (versione *Sense*, con IMU) | Comprata su Amazon. Verificare che sia davvero la Sense. |
| Batteria | LiPo 1S 3,7 V, circa 150 mAh, **con circuito di protezione (PCM)** | Il case è dimensionato su una **EEMB LP401730, 4 × 17 × 30 mm (circa 32 mm con il PCM)**. **Da verificare quale batteria è stata comprata davvero.** Se è larga 20 mm (formato 402025 o 402030) il case va allargato di circa 3 mm. |
| Interruttore | **C&K OS102011MS2QN1**, a slitta SPDT ON-ON, montaggio THT | Corpo 8,6 × 4,3 mm, altezza 4,7 mm, levetta 2 × 2 mm alta 4 mm, corsa 2 mm, 3 pin a passo 2 mm, linguette di fissaggio a ±4,1 mm. Portata 0,1 A a 12 V. |
| Filo | Goobay 0,14 mm² (circa 26 AWG), rosso e nero, diametro esterno 1,1 mm | Isolato in PVC. |
| Guaine termorestringenti | Set da 100 pezzi, da 1,5 a 13 mm | |
| Saldatura | Saldatore economico, stagno vecchio, treccia dissaldante da 1,0 mm, supporto con lente, colofonia o flussante | Flussante consigliato per le piazzole piccole. Alcol isopropilico al 99 % per pulire. |
| Case | Stampato in **PETG** con la H2D | Vedi sezione 4. |

### Dati della XIAO nRF52840 Sense
- SoC Nordic nRF52840: Cortex-M4F a 64 MHz, 1 MB di flash, 256 KB di RAM, Bluetooth LE 5.x, NFC. Sulla scheda c'è anche una flash QSPI esterna.
- IMU **LSM6DS3TR-C** a 6 assi. **Alimentazione dell'IMU sul pin P1.08**: va acceso via firmware. **INT1 sul pin P0.11**, utilizzabile per risvegliare la scheda con un movimento.
- Microfono PDM (non usato per ora).
- Caricabatterie **BQ25101** integrato: ricarica dalla USB-C, circa **50 mA di default**, circa **100 mA con P0.13 a livello basso**. LED di carica rosso su P0.17 (acceso a livello basso = in carica).
- **Lettura della tensione della batteria**: tramite P0.31, abilitata da **P0.14 (VBAT_ENABLE)**. ⚠️ **Tenere P0.14 a livello basso**: se è alto, P0.31 può superare il limite e danneggiarsi. Seeed sconsiglia di portarlo alto durante la ricarica.
- Standby sotto i 5 µA (misurato sul forum circa 4,6 µA con il LED spento).
- Consumo nel caso peggiore, con la radio a +8 dBm: sotto i 40 mA. Con 150 mAh sono oltre 3 ore anche nel caso peggiore, molto di più nell'uso reale.
- **Piazzole della batteria sul retro** (dal footprint KiCad Seeed): pad 19 = **VBAT (+)**, pad 20 = **GND (−)**. Si trovano a circa 4,4 mm da un lato lungo e a circa 10,7 e 12,6 mm dal lato opposto alla USB.

---

## 3. Collegamenti elettrici

```
LiPo (+) rosso ──[interruttore: pin centrale ↔ pin laterale]── pad VBAT (+) sul retro della XIAO
LiPo (−) nero ───────────────────────────────────────────────── pad GND (−) sul retro della XIAO
USB-C della XIAO ─── ricarica e programmazione
```

- L'interruttore è sul **positivo**. Con l'interruttore su OFF la batteria è scollegata e **non si ricarica**: per caricarla tenerlo su ON.
- Con la USB collegata la scheda è alimentata dal cavo anche con l'interruttore su OFF.
- La batteria si **salda direttamente**, tagliando il connettore originale (JST da 1,25 mm) **un filo alla volta** per non cortocircuitarla.
- ⚠️ **Verificare la polarità con il tester prima di saldare**: i connettori generici non hanno un ordine dei colori standard.
- Isolare ogni giunto con la guaina.

---

## 4. Case (assieme già modellato in Fusion)

Assieme creato in Fusion, con 6 componenti e **zero interferenze** dall'analisi di Fusion. **Il file non era ancora stato salvato quando è stato creato**: verificare che sia stato salvato.

**Sistema di riferimento:** X = lunghezza (−X lato interruttore, +X lato USB-C), Y = larghezza, Z = spessore (Z = 0 è la faccia a contatto con il corpo; la clip è a Z < 0).

**Ingombri esterni**
- Case: **35,7 × 22,4 × 13,4 mm**, raggio degli spigoli 2 mm.
- Clip: +3,0 mm sotto il fondo. Levetta: sporge 2,5 mm dal lato −X.
- Ingombro totale: 38,2 × 22,4 × 16,4 mm.

### Parti stampate
1. **Telaio**, da Z 1,4 a 12,0. È aperto sopra e sotto e contiene:
   - la cavità inferiore della batteria, larga 19,6 mm (±9,8), da Z 1,4 a 6,0;
   - la cavità superiore della XIAO, larga 18,2 mm (±9,1), da Z 6,0 a 12,0;
   - due **ripiani** per il PCB della XIAO, a |Y| da 8,3 a 9,1 mm e Z da 6,5 a 7,5 (il PCB appoggia a Z 7,5);
   - un **ponte con asole** che trattiene l'interruttore, a X da 6,2 a 7,4: asole per i pin larghe 0,9 mm, asole per le linguette larghe 1,6 mm, aperte verso l'alto;
   - la **feritoia per la levetta** sul lato −X (larga 4,6 mm, da Z 8,2 a 12,0) e l'**apertura per la USB-C** sul lato +X (larga 9,6 mm, da Z 8,3 a 12,0), entrambe aperte verso il coperchio;
   - le scanalature per gli scatti del fondo e del coperchio.
2. **Coperchio**, da Z 12,0 a 13,4. Ha un labbro a scatto, nervature che premono sul PCB alle due estremità, un pad che preme sull'interruttore e una linguetta che chiude la feritoia sopra la levetta. Spigolo superiore raccordato con raggio 0,8 mm.
3. **Fondo con clip**, da Z 0 a 1,4. Ha un labbro a scatto sui lati lunghi e la **clip a molla stile Garmin** integrata:
   - radice dal lato dell'interruttore, con raccordo da 1 mm;
   - lingua spessa 1,5 mm e larga 15 mm, con una luce di 1,5 mm dal fondo;
   - dente di presa vicino alla punta (luce residua 0,35 mm) con invito.
   - Profilo nel piano XZ, estruso simmetrico.

**Montaggio:** la XIAO e l'interruttore entrano dall'alto, poi si chiude il coperchio. La batteria entra dal basso; da sotto si raggiungono anche le piazzole della batteria per saldare. Poi si chiude il fondo.

**Giochi:** circa 0,15–0,4 mm in generale. Gli scatti hanno un'interferenza di circa 0,1 mm; se non tengono, una goccia di colla.

**Clip in PETG (stima con la teoria della trave):** aprirla di circa 2,7 mm dà circa 27 MPa e circa 7 N di presa. Il PETG HF di Bambu ha una resistenza a flessione di 64 MPa nel piano XY e di 48 MPa lungo Z. **Il fondo va stampato appoggiato sul fianco**, così la lingua si flette nel piano degli strati.

### Da verificare con il materiale in mano
- [ ] Misurare la XIAO con il calibro. Nel modello i componenti sono un blocco alto 1,8 mm più la USB-C alta 3,2 mm, con un PCB da 1,0 mm. Sotto il coperchio ci sono 1,7 mm di margine sopra i componenti e 0,3 mm sopra la USB.
- [ ] Misurare la batteria reale e adattare la cavità inferiore se è più larga di 17 mm.
- [ ] Verificare la levetta dell'interruttore: la sua sezione trasversale alla corsa è dedotta, non letta da una quota.
- [ ] Il LED di carica è coperto da un coperchio opaco: stampare il coperchio in PETG traslucido oppure aggiungere una finestra.
- [ ] Il pulsante di reset non è accessibile a case chiuso: per recuperare il bootloader (doppio reset) bisogna aprirlo.
- [ ] **Stampare prima solo il telaio** per verificare i giochi con la XIAO e l'interruttore.

---

## 5. Firmware e algoritmo (da fare)

### Piano di sviluppo
1. **Dati veri prima del firmware**: registrare accelerometro e giroscopio con l'app **phyphox** sul Galaxy S24, legato all'avambraccio, durante serie di trazioni o curl. Esportare in CSV.
2. **Sviluppare in Python** i filtri e il conteggio sui dati reali.
3. **Portare l'algoritmo in C sulla XIAO** (Arduino con il core Seeed nRF52, oppure nRF Connect SDK / Zephyr) e trasmettere via BLE.
4. Simulazione: Wokwi non sembra supportare l'nRF52840. Renode emula l'nRF52840 con Zephyr ed è utile per testare la logica del firmware, non per il rumore del segnale.

### Elaborazione del segnale (idee concordate)
- Il movimento utile di una ripetizione (2–4 s) sta sotto i 1–2 Hz. Oscillazioni del corpo, tremore e rimbalzi sono a frequenza più alta: si separano con un **filtro passa-basso** (per esempio Butterworth) o una media mobile.
- **Orientamento** con un filtro complementare o Madgwick, usando giroscopio e accelerometro. La FPU della XIAO aiuta.
- **Velocità**: ruotare l'accelerazione nel sistema di riferimento del mondo, sottrarre la gravità e integrare. Contro la deriva, **azzerare la velocità a ogni inversione del movimento** (zero-velocity update).
- **Conteggio delle ripetizioni**: rilevare i picchi o le inversioni del segnale filtrato. Sugli esercizi in cui il segmento ruota (curl), la velocità angolare del giroscopio è un segnale molto pulito.
- **Calcolare sulla scheda** e inviare un pacchetto per ripetizione, per ridurre i consumi.
- **Gestione dell'energia**: sleep profondo dopo qualche minuto di inattività; risveglio con il reset o con l'interrupt dell'IMU.

### Contesto scientifico (VBT)
- La velocità media della ripetizione è legata alla percentuale del massimale (González-Badillo & Sánchez-Medina, 2010, DOI 10.1055/s-0030-1248333). La relazione è specifica per ogni esercizio.
- La perdita di velocità nella serie è un indicatore di fatica neuromuscolare (Sánchez-Medina & González-Badillo, 2011, DOI 10.1249/MSS.0b013e318213f880).
- Servono profili individuali, non equazioni generiche (García-Ramos et al., 2018, DOI 10.1123/ijspp.2017-0302; Jukic et al., 2024, DOI 10.14814/phy2.15955).
- Le IMU commerciali valide (per esempio VmaxPro) misurano bene la velocità media ma male lo spostamento (Held et al., 2021, DOI 10.3390/ijerph18179170).
- **Limite**: con il sensore sul corpo invece che sul bilanciere, la velocità misurata è quella del segmento corporeo. Non risultano validazioni specifiche per esercizi di isolamento con manubri (confidenza bassa).

---

## 6. Prossimi passi

1. Verificare i componenti: XIAO versione **Sense**, misure e **polarità** della batteria.
2. Primo test della XIAO via USB: lettura dell'IMU (ricordarsi di alimentarla con P1.08) e stampa dei dati in seriale.
3. Misurare XIAO e batteria e aggiornare il modello Fusion se serve. Stampare il telaio di prova.
4. Saldare batteria → interruttore → piazzole VBAT e GND. Misurare la tensione e verificare la ricarica (LED rosso).
5. Registrare dati veri (phyphox o la XIAO stessa in seriale) e sviluppare il conteggio in Python.
6. Firmware: conteggio sulla scheda, BLE verso il telefono, sleep.
7. Stampa finale: telaio, coperchio (possibilmente traslucido) e fondo con clip (**sul fianco**), in PETG.

## Fonti principali
- Wiki Seeed XIAO nRF52840: https://wiki.seeedstudio.com/XIAO_BLE/
- Nordic nRF52840: https://www.nordicsemi.com/Products/nRF52840
- Footprint e simbolo KiCad Seeed (OPL): https://github.com/Seeed-Studio/OPL_Kicad_Library
- Footprint KiCad dell'interruttore: `Button_Switch_THT:SW_Slide_1P2T_CK_OS102011MS2Q` (kicad-footprints)
- Interruttore su BerryBase: https://www.berrybase.de/it/schiebeschalter-printmontage-on-on-2-stellig-8.6x4.3x4mm-gerade
- Scheda tecnica del PETG HF di Bambu Lab: https://eu.store.bambulab.com/products/petg-hf
- Forum Seeed, consumi in sleep: https://forum.seeedstudio.com/t/system-on-sleep-of-xiao-ble/270472
- Renode con nRF52840: https://opensource.antmicro.com/projects/renode-zephyr-nrf52840
