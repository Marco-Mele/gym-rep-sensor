// Prova da banco di schermo ST7789 240x240 (7 pin, senza CS) e due pulsanti.
// Solo via USB, senza batteria. Collegamenti in firmware/README.md.
//
// 1. Rosso, verde, blu: controlla colori e collegamenti.
// 2. Cornice bianca su nero: deve vedersi intera su tutti e quattro i lati.
// 3. Due riquadri: si accendono premendo i pulsanti 1 e 2.
// Dopo 15 s senza premere nulla lo schermo si spegne; un pulsante lo riaccende.

#include <Arduino.h>
#include <Adafruit_TinyUSB.h>  // necessaria per usare Serial con questo pacchetto
#include <SPI.h>
#include <initializer_list>

const int PIN_RES = D0, PIN_DC = D1, PIN_BLK = D2;
const int PULSANTI[2] = {D3, D4};  // verso GND, con pull-up interno
const int LATO = 240;
const uint32_t SPEGNI_DOPO_MS = 15000;

const uint16_t NERO = 0x0000, BIANCO = 0xFFFF, ROSSO = 0xF800, VERDE = 0x07E0, BLU = 0x001F,
               GRIGIO = 0x4208;

// Senza il pin CS questi moduli richiedono di solito il modo SPI 3
const SPISettings VELOCITA(8000000, MSBFIRST, SPI_MODE3);

void comando(uint8_t c, const uint8_t *dati = nullptr, size_t n = 0) {
  SPI.beginTransaction(VELOCITA);
  digitalWrite(PIN_DC, LOW);
  SPI.transfer(c);
  digitalWrite(PIN_DC, HIGH);
  for (size_t i = 0; i < n; i++) SPI.transfer(dati[i]);
  SPI.endTransaction();
}

void rettangolo(int x, int y, int w, int h, uint16_t colore) {
  const int x1 = x + w - 1, y1 = y + h - 1;
  const uint8_t colonne[] = {0, (uint8_t)x, 0, (uint8_t)x1};
  const uint8_t righe[] = {0, (uint8_t)y, 0, (uint8_t)y1};
  comando(0x2A, colonne, 4);
  comando(0x2B, righe, 4);
  comando(0x2C);
  static uint8_t riga[LATO * 2];
  SPI.beginTransaction(VELOCITA);
  for (int r = 0; r < h; r++) {
    for (int i = 0; i < w; i++) {  // la trasmissione puo' riscrivere il buffer: si riempie ogni volta
      riga[2 * i] = colore >> 8;
      riga[2 * i + 1] = colore & 0xFF;
    }
    SPI.transfer(riga, w * 2);
  }
  SPI.endTransaction();
}

void accendiSchermo() {
  comando(0x11);  // uscita dallo sleep
  delay(120);
  comando(0x29);
  digitalWrite(PIN_BLK, HIGH);
}

void spegniSchermo() {
  digitalWrite(PIN_BLK, LOW);
  comando(0x28);
  comando(0x10);  // sleep del controller
  delay(5);
}

void iniziaSchermo() {
  digitalWrite(PIN_RES, LOW);
  delay(20);
  digitalWrite(PIN_RES, HIGH);
  delay(150);
  const uint8_t formato = 0x55, orientamento = 0x00;  // 16 bit per pixel
  comando(0x3A, &formato, 1);
  comando(0x36, &orientamento, 1);
  comando(0x21);  // i pannelli IPS usano i colori invertiti
}

void riquadro(int i, bool premuto) {
  rettangolo(30 + i * 100, 80, 80, 80, premuto ? VERDE : GRIGIO);
}

bool acceso = true;
bool premuto[2] = {false, false};
uint32_t cambio[2] = {0, 0}, ultimoTocco = 0;

void setup() {
  // Il pacchetto Seeed porta P0.14 alto: va tenuto basso
  pinMode(VBAT_ENABLE, OUTPUT);
  digitalWrite(VBAT_ENABLE, LOW);
  Serial.begin(115200);

  for (int p : {PIN_RES, PIN_DC, PIN_BLK}) pinMode(p, OUTPUT);
  digitalWrite(PIN_BLK, LOW);
  for (int p : PULSANTI) pinMode(p, INPUT_PULLUP);
  SPI.begin();

  iniziaSchermo();
  rettangolo(0, 0, LATO, LATO, NERO);
  accendiSchermo();
  for (uint16_t c : {ROSSO, VERDE, BLU}) {
    rettangolo(0, 0, LATO, LATO, c);
    delay(1000);
  }
  rettangolo(0, 0, LATO, LATO, BIANCO);
  rettangolo(2, 2, LATO - 4, LATO - 4, NERO);
  for (int i : {0, 1}) riquadro(i, false);
  ultimoTocco = millis();
}

void loop() {
  for (int i : {0, 1}) {
    const bool ora = digitalRead(PULSANTI[i]) == LOW;
    if (ora == premuto[i] || millis() - cambio[i] < 20) continue;  // antirimbalzo
    if (!ora) {
      Serial.print("pulsante ");
      Serial.print(i + 1);
      Serial.print(" tenuto ms ");
      Serial.println(millis() - cambio[i]);
    }
    premuto[i] = ora;
    cambio[i] = ultimoTocco = millis();
    if (!acceso) {
      accendiSchermo();
      acceso = true;
    }
    riquadro(i, ora);
  }
  if (acceso && millis() - ultimoTocco > SPEGNI_DOPO_MS) {
    spegniSchermo();
    acceso = false;
    Serial.println("schermo spento");
  }
  delay(2);
}
