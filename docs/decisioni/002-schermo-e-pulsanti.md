# 002 - Schermo e due pulsanti

**Stato:** accettata, da confermare con la prova da banco. Aggiorna la [001](001-niente-interruttore.md).

## Scelta

- **Schermo** IPS da 1,3", 240 x 240, SPI, 7 pin: informazioni tra una serie e l'altra.
- **Due pulsanti** a 4 pin al posto dell'interruttore.

| | Pressione breve | Pressione lunga |
|---|---|---|
| Pulsante 1 | Avvia e chiude la serie; accende da spento | Spegne |
| Pulsante 2 | Corregge le ripetizioni della serie appena chiusa | Scarta la serie |

Un pulsante è un GPIO, quindi può svegliare il chip da System OFF: il sensore può restare davvero
spento tra un allenamento e l'altro. L'attesa via Bluetooth resta per quando è acceso.

## Conseguenze

- **Il case v2 non basta:** serve una v3. Scheda dello schermo 39 x 28 mm, pannello 26 x 30 mm che
  sporge di poco più di 2 mm. Con batteria e XIAO affiancate sotto lo schermo la stima è
  45 x 32 mm, spesso 13-14 mm.
- **Si porta sull'avambraccio:** su una maglia lo schermo si leggerebbe male. Al posto della clip,
  un cinturino.
- **Lo schermo si accende solo quando serve:** un modulo simile assorbe 40-50 mA [1]. Sempre acceso
  scaricherebbe una cella da 100 mAh in meno di 2 ore; 15 s per 20 serie sono circa 4 mAh.
- **Da misurare:** il consumo del modulo con lo schermo spento. Se è alto serve un transistor che
  gli tolga l'alimentazione.

## Fonti

1. DM-TFT13-377, modulo simile ma non identico: https://cdn.shopify.com/s/files/1/0264/7629/files/DM-TFT13-377_Datasheet.pdf
