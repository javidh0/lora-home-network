#include <SPI.h>
#include <LoRa.h>
#include <esp_sleep.h>

// LoRa pins
#define LORA_SCK   18
#define LORA_MISO  19
#define LORA_MOSI  23
#define LORA_CS     5
#define LORA_RST   14
#define LORA_DIO0  26

// Network
#define NETWORK_ID 0x12
#define MAX_BYTE 4
#define WAKE_UP 0x11
#define SLEEP 0x10
#define WAIT_FOR_WAKEUP 200

// RTC & Time
#define MILLIS 1000000

struct Payload {
  uint8_t networkId;
  uint8_t active;
  uint8_t datalength;
  uint8_t data[MAX_BYTE];
} rx_payload, tx_payload;

struct State {
  bool active;
} state;

void setup() {
  initSetup();
  loraSetup();
  LoRa.onReceive(wakeUpOnRecive);

  if(!state.active) waitForActivation();
  else loopTxMode();

  esp_sleep_enable_timer_wakeup(MILLIS * getSleepTime());
  Serial.print("Sleepining..");
  esp_deep_sleep_start();
}

// WakeUp utils
bool isWakeUpSignal(Payload* payload) { return payload->active == WAKE_UP; }

bool isSleepSignal(Payload* payload) { return payload->active == SLEEP; }

// Utils
void initSetup() {
  state.active = false;
  Serial.begin(115200);
}

void wakeUpOnRecive(int packet_size) {
  Serial.println("Recived Packet...");
  if(readPacket(&rx_payload, packet_size) == -1) return ;
  Serial.println("Read Packet");
  state.active = isWakeUpSignal(&rx_payload);

  if(state.active) {
    tx_payload.networkId = NETWORK_ID;
    tx_payload.active = WAKE_UP;
    tx_payload.datalength = 0;
    sendPacket(&tx_payload);
  } else {
    tx_payload.networkId = NETWORK_ID;
    tx_payload.active = SLEEP;
    tx_payload.datalength = 0;
    sendPacket(&tx_payload);
  }
}

void waitForActivation() {
  unsigned long start = millis();
  Serial.println("Waiting for activation ");
  while(millis()-start <= WAIT_FOR_WAKEUP) {}
  Serial.println("Ending wait ");
}

void sleepOnRecieve(int packet_size) {
  Serial.println("Recived Packet...");
  if(readPacket(&rx_payload, packet_size) == -1) return ;
  Serial.println("Read Packet");
  state.active = isSleepSignal(&rx_payload);

  if(state.active) {
    tx_payload.networkId = NETWORK_ID;
    tx_payload.active = WAKE_UP;
    tx_payload.datalength = 0;
    sendPacket(&tx_payload);
  } else {
    tx_payload.networkId = NETWORK_ID;
    tx_payload.active = SLEEP;
    tx_payload.datalength = 0;
    sendPacket(&tx_payload);
  }
}

void loopTxMode() {
  LoRa.onReceive(sleepOnRecieve);
  LoRa.receive();

  while(1) {
    // TODO : Read state, prepare packet, send
  }
}

// Core LoRa
void loraSetup()
{
  SPI.begin(LORA_SCK, LORA_MISO, LORA_MOSI, LORA_CS);
  LoRa.setPins(LORA_CS, LORA_RST, LORA_DIO0);

  if (!LoRa.begin(433E6)) {
    while (1);
  }
  LoRa.receive();
  Serial.println("LoRa Begin...");
  state.active && Serial.println("State Active");
}

void sendPacket(Payload *payload) {
  LoRa.beginPacket();
  LoRa.write(payload->networkId);
  LoRa.write(payload->active);
  LoRa.write(payload->datalength);
  LoRa.write(payload->data, payload->datalength);
  LoRa.endPacket();
  LoRa.receive();
}

int readPacket(Payload* data, int packetSize) {
  if(packetSize < 3) return -1;
  int i = 0;

  uint8_t networkId = LoRa.read();

  if(networkId != NETWORK_ID) return -1 * flushLoRa();

  data->networkId = networkId;
  data->active = LoRa.read();
  data->datalength = LoRa.read();

  while (LoRa.available() && i < MAX_BYTE) data->data[i++] = LoRa.read();
  flushLoRa();

  printPacket(data);

  return i;
}

void printPacket(Payload* payload) {
  Serial.println(payload->networkId);
  Serial.println(payload->active);
  Serial.println(payload->datalength);
  int i = 0;
  while(i < 4) Serial.print(payload->data[i++]);
}

int flushLoRa() {
  int i=0;
  while(LoRa.available()) {
    LoRa.read();
    i++;
  }

  return i++;
}

int getSleepTime() { return 10; }

void loop() {}