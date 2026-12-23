# Case

## v1

`v1/case_v1.f3d` e `v1/case_v1.step`: 35,7 x 22,4 x 13,4 mm più la clip.
Pensato per una LiPo da 4 x 17 x 30 mm e un interruttore a slitta C&K OS102011MS2QN1.

## v2

> Non stampata: la v3 dovrà contenere anche schermo e pulsanti
> ([decisione 002](../docs/decisioni/002-schermo-e-pulsanti.md)).

Per una LiPo da **3 x 22 x 21 mm** e senza interruttore
([decisione 001](../docs/decisioni/001-niente-interruttore.md)).

| | v1 | v2 |
|---|---|---|
| Lunghezza | 35,7 mm | 29,2 mm |
| Larghezza | 22,4 mm | 25,6 mm |
| Spessore del case | 13,4 mm | 12,4 mm |
| Clip | +3,0 mm | +2,7 mm |

![Case v2 senza coperchio](../docs/img/v2_senza_coperchio.png)

- **Giochi della batteria:** 0,4 mm per lato in larghezza, 0,55 mm verso la USB,
  2,55 mm per i fili dal lato opposto, 0,6 mm in spessore (rigonfiamento e biadesivo).
- **Batteria:** le misure comprendono il circuito di protezione; i fili escono da un lato da 22 mm,
  rivolto dalla parte opposta alla USB.
- **Spessore:** 3 mm. Per una cella diversa si cambia `BAT_T` in `case_v2.py`: lo spessore del case
  segue (BAT_T + 9,4 mm).
- **Battuta del PCB:** due spalle dietro la scheda reggono la spinta quando si inserisce il cavo.
- **Coperchio:** foro per il reset e finestra da 0,4 mm sopra i LED. Le due posizioni sono ricavate
  da una foto di Seeed (± 0,3 mm): da verificare sulla scheda.
- **Clip:** aperta di 2,7 mm, la teoria della trave dà circa 33 MPa e 7 N (E = 1,87 GPa,
  ricavato dalle stime della v1).

### Rigenerare il modello

In Fusion: *Utilità > Script e componenti aggiuntivi*, eseguire `case_v2.py` e poi `esporta.py`.
Le misure si cambiano nella sezione PARAMETRI di `case_v2.py`.

### Stampa (PETG)

| File | Orientamento |
|---|---|
| `v2/telaio.stl` | Capovolto, faccia del coperchio sul piatto |
| `v2/coperchio.stl` | Capovolto, faccia esterna sul piatto; meglio in PETG traslucido per i LED |
| `v2/fondo_clip.stl` | Sul fianco, così la clip flette nel piano degli strati |

Stampare **prima solo il telaio** e provarci dentro scheda e batteria.
