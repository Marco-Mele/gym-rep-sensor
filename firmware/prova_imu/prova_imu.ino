// Primo test della XIAO nRF52840 Sense, solo via USB e senza batteria.
//
// 1. Accende l'IMU e controlla che risponda: la versione senza "Sense" non ce l'ha.
// 2. Verifica che a scheda ferma l'accelerazione totale sia circa 1 g.
// 3. Trasmette i dati a 104 Hz in CSV: t_ms, accelerazione (g), velocita' angolare (gradi/s).
//
// LED verde = tutto bene, LED rosso = errore (il motivo e' sulla seriale).
// Scheda in Arduino IDE: "Seeed XIAO nRF52840 Sense" (pacchetto "Seeed nRF52 Boards").

#include <Arduino.h>
#include <Adafruit_TinyUSB.h>  // necessaria per usare Serial con questo pacchetto
#include <Wire.h>

#ifndef PIN_LSM6DS3TR_C_POWER
#error "Scheda sbagliata: selezionare Seeed XIAO nRF52840 Sense"
#endif

// Registri dell'LSM6DS3TR-C (datasheet ST)
const uint8_t IMU = 0x6A;
const uint8_t WHO_AM_I = 0x0F;
const uint8_t CTRL1_XL = 0x10;
const uint8_t CTRL2_G = 0x11;
const uint8_t CTRL3_C = 0x12;
const uint8_t STATUS_REG = 0x1E;
const uint8_t OUTX_L_G = 0x22;  // 6 byte giroscopio, poi 6 byte accelerometro

const float G_PER_LSB = 0.244e-3f;   // fondo scala +-8 g
const float DPS_PER_LSB = 35.0e-3f;  // fondo scala +-1000 gradi/s

// L'IMU e i pull-up del suo bus sono alimentati dal pin P1.08. Il pilotaggio standard non
// basta (provato sulla scheda: il pin resta a 0): serve quello ad alta corrente, H0H1.
void accendiImu() {
  pinMode(PIN_LSM6DS3TR_C_POWER, OUTPUT);
  NRF_P1->PIN_CNF[8] = (GPIO_PIN_CNF_DIR_Output << GPIO_PIN_CNF_DIR_Pos)
                     | (GPIO_PIN_CNF_INPUT_Disconnect << GPIO_PIN_CNF_INPUT_Pos)
                     | (GPIO_PIN_CNF_DRIVE_H0H1 << GPIO_PIN_CNF_DRIVE_Pos);
  digitalWrite(PIN_LSM6DS3TR_C_POWER, HIGH);
  delay(50);
}

// A riposo SDA e SCL devono essere alte. Se non lo sono, Wire resterebbe bloccata per sempre.
bool busLibero() {
  pinMode(PIN_WIRE1_SDA, INPUT);
  pinMode(PIN_WIRE1_SCL, INPUT);
  delay(2);
  return digitalRead(PIN_WIRE1_SDA) == HIGH && digitalRead(PIN_WIRE1_SCL) == HIGH;
}

bool scrivi(uint8_t reg, uint8_t valore) {
  Wire1.beginTransmission(IMU);
  Wire1.write(reg);
  Wire1.write(valore);
  return Wire1.endTransmission() == 0;
}

bool leggi(uint8_t reg, uint8_t *dati, uint8_t n) {
  Wire1.beginTransmission(IMU);
  Wire1.write(reg);
  if (Wire1.endTransmission(false) != 0) return false;
  if (Wire1.requestFrom(IMU, n) != n) return false;
  for (uint8_t i = 0; i < n; i++) dati[i] = Wire1.read();
  return true;
}

// Aspetta un campione nuovo e lo legge: acc in g, gyr in gradi/s
bool campione(float acc[3], float gyr[3]) {
  uint8_t stato = 0;
  const uint32_t inizio = millis();
  while ((stato & 0x03) != 0x03) {
    if (!leggi(STATUS_REG, &stato, 1) || millis() - inizio > 100) return false;
  }
  uint8_t d[12];
  if (!leggi(OUTX_L_G, d, sizeof d)) return false;
  for (int i = 0; i < 3; i++) {
    gyr[i] = (int16_t)(d[2 * i] | d[2 * i + 1] << 8) * DPS_PER_LSB;
    acc[i] = (int16_t)(d[2 * i + 6] | d[2 * i + 7] << 8) * G_PER_LSB;
  }
  return true;
}

// I LED della XIAO si accendono a livello basso
void errore(const char *motivo) {
  digitalWrite(LED_GREEN, HIGH);
  digitalWrite(LED_RED, LOW);
  while (true) {
    Serial.print("# ERRORE: ");
    Serial.println(motivo);
    delay(1000);
  }
}

void setup() {
  // Il pacchetto Seeed porta P0.14 alto all'avvio. Con la batteria collegata P0.31
  // supererebbe il limite di tensione: va tenuto basso.
  pinMode(VBAT_ENABLE, OUTPUT);
  digitalWrite(VBAT_ENABLE, LOW);

  Serial.begin(115200);
  while (!Serial) delay(10);  // aspetta l'apertura del monitor seriale

  accendiImu();
  if (!busLibero()) errore("bus I2C dell'IMU bloccato: IMU assente (scheda non Sense) o non alimentata");
  Wire1.begin();
  Wire1.setClock(400000);

  uint8_t id = 0;
  if (!leggi(WHO_AM_I, &id, 1)) errore("l'IMU non risponde: la scheda potrebbe non essere la Sense");
  Serial.print("# WHO_AM_I = 0x");
  Serial.println(id, HEX);
  if (id != 0x6A) errore("IMU diversa dall'LSM6DS3TR-C (atteso 0x6A)");

  // CTRL3_C: dati coerenti tra byte alto e basso (BDU), indirizzo auto-incrementato
  if (!scrivi(CTRL3_C, 0x44) || !scrivi(CTRL1_XL, 0x4C) || !scrivi(CTRL2_G, 0x48))
    errore("configurazione dell'IMU non riuscita");
  delay(200);  // assestamento del giroscopio

  Serial.println("# Tenere la scheda ferma...");
  float acc[3], gyr[3], somma = 0;
  const int N = 104;  // circa 1 secondo
  for (int i = 0; i < N; i++) {
    if (!campione(acc, gyr)) errore("nessun dato dall'IMU");
    somma += sqrtf(acc[0] * acc[0] + acc[1] * acc[1] + acc[2] * acc[2]);
  }
  const float modulo = somma / N;
  Serial.print("# Accelerazione da ferma: ");
  Serial.print(modulo, 3);
  Serial.println(" g");
  if (modulo < 0.9f || modulo > 1.1f) errore("atteso circa 1 g: scheda in movimento o IMU difettosa");

  digitalWrite(LED_GREEN, LOW);
  Serial.println("# OK");
  Serial.println("t_ms,ax,ay,az,gx,gy,gz");
}

void loop() {
  float acc[3], gyr[3];
  if (!campione(acc, gyr)) errore("persa la comunicazione con l'IMU");
  Serial.print(millis());
  for (float a : acc) { Serial.print(','); Serial.print(a, 3); }
  for (float g : gyr) { Serial.print(','); Serial.print(g, 1); }
  Serial.println();
}
