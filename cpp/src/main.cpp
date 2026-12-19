#include <Arduino.h>
#include <OneWire.h>

constexpr uint8_t BUTTON_PIN = 3;  // Reserved: not read yet
constexpr uint8_t GREEN_LED_PIN = 5;
constexpr uint8_t RED_LED_PIN = 6;
constexpr uint8_t ONE_WIRE_PIN = 13;

constexpr uint8_t DS1990A_FAMILY = 0x01;
constexpr uint8_t ADDR_LEN = 8;
constexpr uint16_t READ_DELAY_MS = 500;
constexpr uint16_t LED_ON_MS = 1000;

constexpr uint8_t CMD_GREEN = 0;
constexpr uint8_t CMD_RED = 1;

enum class KeyStatus : uint8_t { None, Ok, InvalidCrc, WrongFamily };

OneWire ds(ONE_WIRE_PIN);

KeyStatus readKey(uint8_t (&addr)[ADDR_LEN]) {
  if (!ds.search(addr)) {
    ds.reset_search();
    return KeyStatus::None;
  }
  if (OneWire::crc8(addr, ADDR_LEN - 1) != addr[ADDR_LEN - 1]) {
    return KeyStatus::InvalidCrc;
  }
  if (addr[0] != DS1990A_FAMILY) {
    return KeyStatus::WrongFamily;
  }
  return KeyStatus::Ok;
}

// Lowercase hex, last byte first, terminated by '*'.
// Serial.print(value, HEX) is avoided because it prints uppercase.
void printKey(const uint8_t (&addr)[ADDR_LEN]) {
  static const char HEX_DIGITS[] = "0123456789abcdef";
  for (int8_t i = ADDR_LEN - 1; i >= 0; i--) {
    Serial.write(HEX_DIGITS[addr[i] >> 4]);
    Serial.write(HEX_DIGITS[addr[i] & 0x0F]);
  }
  Serial.write('*');
}

// LEDs are active low
void flashLed(uint8_t pin) {
  digitalWrite(pin, LOW);
  delay(LED_ON_MS);
  digitalWrite(pin, HIGH);
}

void handleCommands() {
  while (Serial.available() > 0) {
    switch (Serial.read()) {
      case CMD_GREEN:
        flashLed(GREEN_LED_PIN);
        break;
      case CMD_RED:
        flashLed(RED_LED_PIN);
        break;
    }
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(GREEN_LED_PIN, OUTPUT);
  pinMode(RED_LED_PIN, OUTPUT);
  digitalWrite(GREEN_LED_PIN, HIGH);
  digitalWrite(RED_LED_PIN, HIGH);
}

void loop() {
  uint8_t addr[ADDR_LEN];

  switch (readKey(addr)) {
    case KeyStatus::Ok:
      printKey(addr);
      delay(READ_DELAY_MS);
      break;
    case KeyStatus::InvalidCrc:
      Serial.println(F("CRC invalid"));
      break;
    case KeyStatus::WrongFamily:
      Serial.println(F("not DS1990A"));
      break;
    case KeyStatus::None:
      break;
  }

  handleCommands();
}
