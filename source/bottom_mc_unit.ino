#include <SPI.h>
#include <LoRa.h>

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
#define WAIT_FOR_WAKEUP 100

// RTC & Time
#define MILLIS 1000000

//LED
#define LED 2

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
  Serial.begin(115200);
  loraSetup();
  state.active = false;
  LoRa.onReceive(reciveStateAccOnRecive);
  pinMode(LED, OUTPUT);
}

// LoRa Util
void loraSetup() {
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
  Serial.println("Packet Sent .....");
  printPacket(payload);
  LoRa.beginPacket();
  LoRa.write(payload->networkId);
  LoRa.write(payload->active);
  LoRa.write(payload->datalength);
  LoRa.write(payload->data, payload->datalength);
  LoRa.endPacket();
  LoRa.receive();
}

int readPacket(Payload* payload, int packet_size) {
  if (packet_size < 3) return -1;
  if (payload->datalength > MAX_BYTE) return -1;

  int i = 0;

  uint8_t networkId = LoRa.read();

  if(networkId != NETWORK_ID) return -1 * flushLoRa();

  payload->networkId = networkId;
  payload->active = LoRa.read();
  payload->datalength = LoRa.read();

  while (LoRa.available() && i < MAX_BYTE) payload->data[i++] = LoRa.read();
  flushLoRa();

  printPacket(payload);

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

  return i;
}

// WakeUp utils
bool isWakeUpSignal(Payload* payload) { return payload->active == WAKE_UP; }

bool isSleepSignal(Payload* payload) { return payload->active == SLEEP; }

// NetworkUtil
void wakeUpTopMc() {
  rx_payload.networkId = NETWORK_ID;
  rx_payload.active = WAKE_UP;
  rx_payload.datalength = 0;
  sendPacket(&rx_payload);
}

void reciveStateAccOnRecive(int packet_size) {
  Serial.println("Recived Packet...");
  readPacket(&rx_payload, packet_size);
  state.active = isWakeUpSignal(&rx_payload);

  if(state.active) Serial.println("Wake up..");
  else Serial.println("Sleep ..");
}

void loop() {
  while(!state.active) { wakeUpTopMc(); delay(100); }
  Serial.println("Active .. ");
  digitalWrite(LED, HIGH);
  delay(1000);
}
