// Firmware di debug: trasmette i dati grezzi dell'IMU via Bluetooth Low Energy.
//
// Attesa  - IMU spenta, annuncio BLE lento. Ci si collega dal telefono.
// Attivo  - IMU accesa, dati a circa 104 Hz. Parte con il comando 0x01.
// Spento  - System OFF. Si entra con il comando 0x02 o a batteria scarica;
//           si esce collegando la USB o premendo reset.
//
// Il protocollo e' descritto in firmware/README.md.

#include <Arduino.h>
#include <Adafruit_TinyUSB.h>  // necessaria per usare Serial con questo pacchetto
#include <Wire.h>
#include <bluefruit.h>

#ifndef PIN_LSM6DS3TR_C_POWER
#error "Scheda sbagliata: selezionare Seeed XIAO nRF52840 Sense"
#endif

// ------------------------------------------------------------ impostazioni
const uint8_t VERSIONE = 1;
const char NOME[] = "RepSensor";
const uint16_t ANNUNCIO_VELOCE_MS = 100;   // primi 30 s dopo accensione o scollegamento
const uint16_t ANNUNCIO_LENTO_MS = 1022;
const uint32_t INATTIVITA_MS = 5 * 60000;  // collegato senza trasmettere: poi si scollega
const uint32_t PERIODO_STATO_MS = 10000;
const uint16_t BATTERIA_SCARICA_MV = 3300;
const uint32_t WATCHDOG_S = 10;

// ------------------------------------------------------------ BLE
// 7a1eXXXX-5b0c-4f7e-9d3a-2c6b8e4f1a90, byte in ordine inverso
#define UUID(x) { 0x90, 0x1a, 0x4f, 0x8e, 0x6b, 0x2c, 0x3a, 0x9d, 0x7e, 0x4f, \
                  0x0c, 0x5b, (x) & 0xff, (x) >> 8, 0x1e, 0x7a }
const uint8_t UUID_SERVIZIO[16] = UUID(0x0001);
const uint8_t UUID_DATI[16] = UUID(0x0002);
const uint8_t UUID_COMANDI[16] = UUID(0x0003);
const uint8_t UUID_STATO[16] = UUID(0x0004);

BLEService servizio(UUID_SERVIZIO);
BLECharacteristic chrDati(UUID_DATI);
BLECharacteristic chrComandi(UUID_COMANDI);
BLECharacteristic chrStato(UUID_STATO);
BLEDis informazioni;

enum Comando : uint8_t { FERMA = 0x00, AVVIA = 0x01, SPEGNI = 0x02 };
enum Errore : uint8_t { NESSUNO = 0, IMU_ASSENTE = 1, IMU_LETTURA = 2, USB_COLLEGATA = 3 };

const uint8_t CAMPIONI_MAX = 10;
struct __attribute__((packed)) Pacchetto {
  uint16_t sequenza;   // riparte da 0 a ogni avvio; un salto = pacchetti persi
  uint8_t n;           // campioni contenuti
  uint8_t riservato;
  uint32_t t_ms;       // istante del primo campione
  int16_t v[CAMPIONI_MAX][6];  // gx gy gz ax ay az grezzi
};
struct __attribute__((packed)) Stato {
  uint8_t versione, attivo, errore, usb;
  uint16_t batteria_mv;
};
const uint8_t TESTATA = 8, CAMPIONE = 12;
static_assert(sizeof(Pacchetto) == TESTATA + CAMPIONI_MAX * CAMPIONE, "formato pacchetto");
static_assert(sizeof(Stato) == 6, "formato stato");

// Scritte dai callback BLE, lette da loop()
volatile bool vuoleAttivo = false;
volatile bool vuoleSpegnere = false;
volatile uint16_t connessione = BLE_CONN_HANDLE_INVALID;

bool attivo = false;
uint8_t errore = NESSUNO;
Pacchetto pacchetto;
uint16_t sequenza = 0;
uint32_t ultimoStato = 0, ultimaAttivita = 0;
SemaphoreHandle_t datoPronto;

// ------------------------------------------------------------ IMU LSM6DS3TR-C
const uint8_t IMU = 0x6A;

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

void interruzioneImu() {
  BaseType_t sveglia = pdFALSE;
  xSemaphoreGiveFromISR(datoPronto, &sveglia);
  portYIELD_FROM_ISR(sveglia);
}

void spegniImu() {
  detachInterrupt(digitalPinToInterrupt(PIN_LSM6DS3TR_C_INT1));
  Wire1.end();
  // Bus a riposo e alimentazione a 0: altrimenti l'IMU verrebbe alimentata dalle linee dati
  pinMode(PIN_WIRE1_SDA, INPUT);
  pinMode(PIN_WIRE1_SCL, INPUT);
  pinMode(PIN_LSM6DS3TR_C_INT1, INPUT);
  pinMode(PIN_LSM6DS3TR_C_POWER, OUTPUT);
  digitalWrite(PIN_LSM6DS3TR_C_POWER, LOW);
}

bool accendiImu() {
  // P1.08 alimenta IMU e pull-up: il pilotaggio standard non basta, serve H0H1
  pinMode(PIN_LSM6DS3TR_C_POWER, OUTPUT);
  NRF_P1->PIN_CNF[8] = (GPIO_PIN_CNF_DIR_Output << GPIO_PIN_CNF_DIR_Pos)
                     | (GPIO_PIN_CNF_INPUT_Disconnect << GPIO_PIN_CNF_INPUT_Pos)
                     | (GPIO_PIN_CNF_DRIVE_H0H1 << GPIO_PIN_CNF_DRIVE_Pos);
  digitalWrite(PIN_LSM6DS3TR_C_POWER, HIGH);
  pinMode(PIN_WIRE1_SDA, INPUT);
  pinMode(PIN_WIRE1_SCL, INPUT);
  delay(50);
  // Con le linee basse la libreria Wire si bloccherebbe per sempre
  if (!digitalRead(PIN_WIRE1_SDA) || !digitalRead(PIN_WIRE1_SCL)) return false;

  Wire1.begin();
  Wire1.setClock(400000);
  uint8_t id = 0;
  if (!leggi(0x0F, &id, 1) || id != 0x6A) return false;
  pinMode(PIN_LSM6DS3TR_C_INT1, INPUT);
  xSemaphoreTake(datoPronto, 0);
  attachInterrupt(digitalPinToInterrupt(PIN_LSM6DS3TR_C_INT1), interruzioneImu, RISING);
  return scrivi(0x12, 0x44)     // CTRL3_C: BDU, auto-incremento
      && scrivi(0x0D, 0x02)     // INT1_CTRL: giroscopio pronto su INT1
      && scrivi(0x10, 0x4C)     // CTRL1_XL: 104 Hz, +-8 g
      && scrivi(0x11, 0x48);    // CTRL2_G: 104 Hz, +-1000 gradi/s
}

// ------------------------------------------------------------ alimentazione
bool usbCollegata() {
  return NRF_POWER->USBREGSTATUS & POWER_USBREGSTATUS_VBUSDETECT_Msk;
}

uint16_t batteriaMv() {
  uint32_t somma = 0;
  for (int i = 0; i < 8; i++) somma += analogRead(PIN_VBAT);
  // fondo scala 3,6 V su 12 bit; partitore 1 Mohm / 510 kohm
  return somma * 3600 / 8 / 4096 * 1510 / 510;
}

// La flash esterna non serve: comando 0xB9 (deep power-down), a mano su SPI
void addormentaFlash() {
  pinMode(PIN_QSPI_SCK, OUTPUT);
  pinMode(PIN_QSPI_IO0, OUTPUT);
  digitalWrite(PIN_QSPI_SCK, LOW);
  digitalWrite(PIN_QSPI_CS, LOW);
  for (int i = 7; i >= 0; i--) {
    digitalWrite(PIN_QSPI_IO0, (0xB9 >> i) & 1);
    digitalWrite(PIN_QSPI_SCK, HIGH);
    digitalWrite(PIN_QSPI_SCK, LOW);
  }
  digitalWrite(PIN_QSPI_CS, HIGH);
}

void avviaWatchdog() {
  NRF_WDT->CONFIG = (WDT_CONFIG_SLEEP_Run << WDT_CONFIG_SLEEP_Pos)
                  | (WDT_CONFIG_HALT_Pause << WDT_CONFIG_HALT_Pos);
  NRF_WDT->CRV = WATCHDOG_S * 32768 - 1;
  NRF_WDT->RREN = WDT_RREN_RR0_Msk;
  NRF_WDT->TASKS_START = 1;
}

void nutriWatchdog() { NRF_WDT->RR[0] = WDT_RR_RR_Reload; }

void lampeggia(uint8_t led, uint8_t volte) {  // LED accesi a livello basso
  while (volte--) {
    digitalWrite(led, LOW);
    delay(30);
    digitalWrite(led, HIGH);
    delay(120);
  }
}

// ------------------------------------------------------------ stati
void inviaStato() {
  Stato s = {VERSIONE, attivo, errore, usbCollegata(), batteriaMv()};
  chrStato.write(&s, sizeof s);
  if (connessione != BLE_CONN_HANDLE_INVALID) chrStato.notify(&s, sizeof s);
  ultimoStato = millis();
  if (Serial) {
    Serial.print("stato attivo="); Serial.print(s.attivo);
    Serial.print(" errore="); Serial.print(s.errore);
    Serial.print(" usb="); Serial.print(s.usb);
    Serial.print(" batteria_mv="); Serial.println(s.batteria_mv);
  }
}

void avvia() {
  errore = NESSUNO;
  sequenza = 0;
  pacchetto.n = 0;
  attivo = accendiImu();
  if (!attivo) {
    errore = IMU_ASSENTE;
    spegniImu();
    vuoleAttivo = false;
  }
  inviaStato();
}

void ferma(uint8_t motivo) {
  spegniImu();
  attivo = false;
  vuoleAttivo = false;
  errore = motivo;
  ultimaAttivita = millis();
  inviaStato();
}

void spegni() {
  vuoleSpegnere = false;
  if (usbCollegata()) {  // il risveglio avviene quando la USB viene collegata: qui non servirebbe
    errore = USB_COLLEGATA;
    inviaStato();
    return;
  }
  if (attivo) ferma(NESSUNO);
  lampeggia(LED_RED, 3);
  Bluefruit.Advertising.restartOnDisconnect(false);
  Bluefruit.Advertising.stop();
  if (connessione != BLE_CONN_HANDLE_INVALID) Bluefruit.disconnect(connessione);
  delay(500);
  sd_power_system_off();
}

void trasmettiCampione() {
  // Se un'interruzione va persa la linea resta alta: allo scadere si legge comunque
  xSemaphoreTake(datoPronto, pdMS_TO_TICKS(30));
  uint8_t nuovo = 0;
  if (!leggi(0x1E, &nuovo, 1)) return ferma(IMU_LETTURA);
  if (!(nuovo & 0x02)) return;

  if (pacchetto.n == 0) pacchetto.t_ms = millis();
  if (!leggi(0x22, (uint8_t *)pacchetto.v[pacchetto.n], CAMPIONE)) return ferma(IMU_LETTURA);
  pacchetto.n++;

  BLEConnection *c = Bluefruit.Connection(connessione);
  if (!c) return;
  const int spazio = ((int)c->getMtu() - 3 - TESTATA) / CAMPIONE;
  if (pacchetto.n < constrain(spazio, 1, CAMPIONI_MAX)) return;
  pacchetto.sequenza = sequenza++;
  chrDati.notify(connessione, &pacchetto, TESTATA + pacchetto.n * CAMPIONE);
  pacchetto.n = 0;
}

// ------------------------------------------------------------ callback BLE
void collegato(uint16_t h) {
  connessione = h;
  ultimaAttivita = millis();
  BLEConnection *c = Bluefruit.Connection(h);
  c->requestPHY();
  c->requestDataLengthUpdate();
  c->requestMtuExchange(247);
  c->requestConnectionParameter(24);  // 30 ms
}

void scollegato(uint16_t, uint8_t) {
  connessione = BLE_CONN_HANDLE_INVALID;
  vuoleAttivo = false;
}

void comandoRicevuto(uint16_t, BLECharacteristic *, uint8_t *dati, uint16_t n) {
  if (n < 1) return;
  if (dati[0] == AVVIA) vuoleAttivo = true;
  else if (dati[0] == FERMA) vuoleAttivo = false;
  else if (dati[0] == SPEGNI) vuoleSpegnere = true;
}

// ------------------------------------------------------------
void setup() {
  // Il pacchetto Seeed porta P0.14 alto: con la batteria collegata danneggerebbe P0.31
  pinMode(VBAT_ENABLE, OUTPUT);
  digitalWrite(VBAT_ENABLE, LOW);
  analogReference(AR_INTERNAL);
  analogReadResolution(12);

  Serial.begin(115200);
  datoPronto = xSemaphoreCreateBinary();
  spegniImu();
  addormentaFlash();

  Bluefruit.autoConnLed(false);
  Bluefruit.configPrphBandwidth(BANDWIDTH_MAX);
  Bluefruit.begin();
  sd_power_dcdc_mode_set(NRF_POWER_DCDC_ENABLE);
  Bluefruit.setTxPower(0);
  Bluefruit.setName(NOME);
  Bluefruit.Periph.setConnectCallback(collegato);
  Bluefruit.Periph.setDisconnectCallback(scollegato);

  informazioni.setModel("RepSensor debug");
  informazioni.begin();
  servizio.begin();
  chrDati.setProperties(CHR_PROPS_NOTIFY);
  chrDati.setPermission(SECMODE_OPEN, SECMODE_NO_ACCESS);
  chrDati.setMaxLen(sizeof(Pacchetto));
  chrDati.begin();
  chrComandi.setProperties(CHR_PROPS_WRITE);
  chrComandi.setPermission(SECMODE_NO_ACCESS, SECMODE_OPEN);
  chrComandi.setMaxLen(1);
  chrComandi.setWriteCallback(comandoRicevuto);
  chrComandi.begin();
  chrStato.setProperties(CHR_PROPS_READ | CHR_PROPS_NOTIFY);
  chrStato.setPermission(SECMODE_OPEN, SECMODE_NO_ACCESS);
  chrStato.setFixedLen(sizeof(Stato));
  chrStato.begin();
  inviaStato();

  Bluefruit.Advertising.addFlags(BLE_GAP_ADV_FLAGS_LE_ONLY_GENERAL_DISC_MODE);
  Bluefruit.Advertising.addService(servizio);
  Bluefruit.ScanResponse.addName();
  Bluefruit.Advertising.restartOnDisconnect(true);
  Bluefruit.Advertising.setIntervalMS(ANNUNCIO_VELOCE_MS, ANNUNCIO_LENTO_MS);
  Bluefruit.Advertising.setFastTimeout(30);
  Bluefruit.Advertising.start(0);

  avviaWatchdog();
  lampeggia(LED_GREEN, 2);
}

void loop() {
  static uint8_t letture_basse = 0;
  nutriWatchdog();

  if (vuoleSpegnere) spegni();
  if (vuoleAttivo && !attivo) avvia();
  if (!vuoleAttivo && attivo) ferma(NESSUNO);

  if (millis() - ultimoStato >= PERIODO_STATO_MS) {
    inviaStato();
    const bool bassa = !usbCollegata() && batteriaMv() < BATTERIA_SCARICA_MV;
    letture_basse = bassa ? letture_basse + 1 : 0;
    if (letture_basse >= 3) spegni();
    if (attivo) digitalWrite(LED_BLUE, LOW);  // lo spegne il blocco sotto, senza fermare la lettura
  }

  if (millis() - ultimoStato >= 30) digitalWrite(LED_BLUE, HIGH);

  if (attivo) {
    trasmettiCampione();
    return;
  }
  if (connessione != BLE_CONN_HANDLE_INVALID && millis() - ultimaAttivita > INATTIVITA_MS)
    Bluefruit.disconnect(connessione);
  delay(200);
}
