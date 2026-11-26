#include <VescUart.h>

#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>

#include <Adafruit_NeoPixel.h>

#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1351.h>

// Bluetooth UUIDs
#define SERVICE_UUID "12345678-1234-1234-1234-123456789abc"
#define COMMAND_UUID "87654321-4321-4321-4321-cba987654321"

#define TELEMETRY_UUID "abcd1234-5678-1234-5678-abcdef123456"

BLECharacteristic* telemetryCharacteristic = nullptr;

VescUart vesc;

// Live board status
volatile bool bluetoothConnected = false;

float batteryVoltage = 0.0;
bool telemetryAvailable = false;

unsigned long lastDisplayUpdate = 0;
const unsigned long DISPLAY_INTERVAL = 250;

String lastDisplayState = "";

// OLED display configuration
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 128

#define OLED_CLK 18
#define OLED_RST 19
#define OLED_CS 21
#define OLED_DC 22
#define OLED_DIN 23

Adafruit_SSD1351 display(
  SCREEN_WIDTH,
  SCREEN_HEIGHT,
  &SPI,
  OLED_CS,
  OLED_DC,
  OLED_RST
);

// Display colors
#define OLED_BLACK 0x0000
#define OLED_WHITE 0xFFFF
#define OLED_GREEN 0x07E0
#define OLED_BLUE  0x001F
#define OLED_RED   0xF800

// Physical buttons
const int BUTTON_1 = 25;
const int BUTTON_2 = 26;

// RGB LED configuration
#define LED_PIN 27
#define LED_COUNT 28

Adafruit_NeoPixel strip(
  LED_COUNT, LED_PIN, NEO_GRB + NEO_KHZ800
);

int lastLightingMode = -1;

unsigned long lastRainbowUpdate = 0;
uint16_t rainbowHue = 0;
const unsigned long RAINBOW_INTERVAL = 30;

int lastButton1 = HIGH;
int lastButton2 = HIGH;

int speedMode = 0;
int lightingMode = 0;

const char* speedModes[] = {
  "Eco", "Normal", "Sport"
};

const char* lightingModes[] = {
  "Off", "White", "Blue", "Rainbow"
};

int rawButton1 = HIGH;
int rawButton2 = HIGH;

unsigned long button1ChangeTime = 0;
unsigned long button2ChangeTime = 0;

const unsigned long DEBOUNCE_TIME = 50;

class ServerCallbacks : public BLEServerCallbacks {
  void onConnect(BLEServer* server) override {
    bluetoothConnected = true;
    Serial.println("Bluetooth client connected!");
  }

  void onDisconnect(BLEServer* server) override {
    bluetoothConnected = false;
    Serial.println("Bluetooth client disconnected!");

    delay(500);

    server->getAdvertising()->start();

    Serial.println("Bluetooth advertising restarted!");
  }
};

volatile bool forwardActive = false;
volatile unsigned long lastCommandTime = 0;
const unsigned long COMMAND_TIMEOUT = 500;
// Called whenever a Bluetooth command is received
class CommandCallbacks : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic* characteristic) override {
    String command = characteristic->getValue();

    Serial.print("Received command: ");
    Serial.println(command);

    if (command == "FORWARD") {
      forwardActive = true;
      lastCommandTime = millis();
      Serial.println("SIMULATION: Forward active");

    } else if (command == "BRAKE") {
      forwardActive = false;
      lastCommandTime = millis();
      Serial.println("SIMULATION: Brake requested");

    } else if (command == "IDLE") {
      forwardActive = false;
      lastCommandTime = millis();
      Serial.println("SIMULATION: No action");

    } else {
      forwardActive = false;
      Serial.println("Unknown command");
    }
  }
};

unsigned long lastTelemetryTime = 0;
const unsigned long TELEMETRY_INTERVAL = 2000;

void setup() {
  Serial.begin(115200);
  delay(1000);

  // Initialize physical buttons
  pinMode(BUTTON_1, INPUT_PULLUP);
  pinMode(BUTTON_2, INPUT_PULLUP);

  lastButton1 = digitalRead(BUTTON_1);
  lastButton2 = digitalRead(BUTTON_2);

  Serial.println("Physical buttons initialized");

  strip.begin();
  strip.setBrightness(25);
  strip.clear();
  strip.show();

  Serial.println("RGB LEDs initialized");

  // Initialize OLED display
  SPI.begin(OLED_CLK, -1, OLED_DIN, OLED_CS);

  display.begin();
  display.fillScreen(OLED_BLACK);
  display.setTextColor(OLED_GREEN);
  display.setTextSize(2);
  display.setTextWrap(false);
  display.setCursor(4, 20);
  display.println("SKATEBOARD");

  display.setTextSize(1);
  display.setTextColor(OLED_WHITE);
  display.setCursor(10, 55);
  display.println("System Ready");

  display.setCursor(10, 75);
  display.println("OLED Working");

  Serial.println("OLED display initialized");

  // VESC UART connection
  // GPIO16 = RX2, GPIO17 = TX2
  Serial2.begin(115200, SERIAL_8N1, 16, 17);

  Serial.println("VESC UART initialized");

  vesc.setSerialPort(&Serial2);
  Serial.println("VESC communication library initialized");

  Serial.println("Starting Skateboard BLE Controller...");

  BLEDevice::init("Skateboard_ESP32");

  BLEServer* server = BLEDevice::createServer();

  server->setCallbacks(new ServerCallbacks());

  BLEService* service = server->createService(SERVICE_UUID);

  BLECharacteristic* commandCharacteristic =
    service->createCharacteristic(
      COMMAND_UUID,
      BLECharacteristic::PROPERTY_WRITE |
      BLECharacteristic::PROPERTY_WRITE_NR
    );

  commandCharacteristic->setCallbacks(new CommandCallbacks());

  telemetryCharacteristic = service->createCharacteristic(
    TELEMETRY_UUID,
    BLECharacteristic::PROPERTY_READ |
    BLECharacteristic::PROPERTY_NOTIFY
  );

  telemetryCharacteristic->addDescriptor(new BLE2902());
  telemetryCharacteristic->setValue("Waiting for VESC telemetry");

  service->start();

  BLEAdvertising* advertising = BLEDevice::getAdvertising();
  advertising->addServiceUUID(SERVICE_UUID);
  advertising->start();

  Serial.println("BLE ready to receive commands!");
}


void handleButtons() {
  unsigned long now = millis();

  int button1 = digitalRead(BUTTON_1);
  int button2 = digitalRead(BUTTON_2);

  // Button 1: Speed mode
  if (button1 != rawButton1) {
    rawButton1 = button1;
    button1ChangeTime = now;
  }

  if (now - button1ChangeTime >= DEBOUNCE_TIME &&
      rawButton1 != lastButton1) {

    lastButton1 = rawButton1;

    if (lastButton1 == LOW) {
      speedMode = (speedMode + 1) % 3;

      Serial.print("Speed mode: ");
      Serial.println(speedModes[speedMode]);
    }
  }

  // Button 2: Lighting mode
  if (button2 != rawButton2) {
    rawButton2 = button2;
    button2ChangeTime = now;
  }

  if (now - button2ChangeTime >= DEBOUNCE_TIME &&
      rawButton2 != lastButton2) {

    lastButton2 = rawButton2;

    if (lastButton2 == LOW) {
      lightingMode = (lightingMode + 1) % 4;

      Serial.print("Lighting mode: ");
      Serial.println(lightingModes[lightingMode]);
    }
  }
}



void handleLighting() {
  // Handle animated rainbow mode
  if (lightingMode == 3) {
    if (millis() - lastRainbowUpdate >= RAINBOW_INTERVAL) {
      lastRainbowUpdate = millis();

      for (int i = 0; i < LED_COUNT; i++) {
        uint16_t pixelHue =
          rainbowHue + (i * 65536UL / LED_COUNT);

        strip.setPixelColor(
          i, strip.gamma32(strip.ColorHSV(pixelHue))
        );
      }

      strip.show();
      rainbowHue += 256;
    }

    lastLightingMode = lightingMode;
    return;
  }

  // Only update static colors when the mode changes
  if (lightingMode == lastLightingMode) {
    return;
  }

  lastLightingMode = lightingMode;
  strip.clear();

  switch (lightingMode) {
    case 0: // Off
      break;

    case 1: // White
      strip.fill(strip.Color(255, 255, 255));
      break;

    case 2: // Blue
      strip.fill(strip.Color(0, 0, 255));
      break;
  }

  strip.show();
}


void handleDisplay() {
  if (millis() - lastDisplayUpdate < DISPLAY_INTERVAL) {
    return;
  }

  lastDisplayUpdate = millis();

  String voltageText = telemetryAvailable
    ? String(batteryVoltage, 1) + "V"
    : "N/A";

  bool connected = bluetoothConnected;

  // Only redraw when information changes
  String currentState =
    voltageText + ";" +
    String(speedMode) + ";" +
    String(lightingMode) + ";" +
    String(connected);

  if (currentState == lastDisplayState) {
    return;
  }

  lastDisplayState = currentState;

  display.fillScreen(OLED_BLACK);
  display.setTextWrap(false);

  // Title
  display.setTextSize(2);
  display.setTextColor(OLED_WHITE);
  display.setCursor(4, 4);
  display.print("SKATEBOARD");

  display.drawFastHLine(4, 23, 120, OLED_WHITE);

  // Battery voltage
  display.setTextSize(1);
  display.setCursor(6, 30);
  display.print("BATTERY VOLTAGE");

  display.setTextSize(3);
  display.setTextColor(OLED_GREEN);
  display.setCursor(6, 43);
  display.print(voltageText);

  display.drawFastHLine(4, 72, 120, OLED_WHITE);

  // Speed mode
  display.setTextSize(1);
  display.setTextColor(OLED_WHITE);
  display.setCursor(6, 81);
  display.print("Speed: ");

  display.setTextColor(OLED_GREEN);
  display.print(speedModes[speedMode]);

  // Lighting mode
  display.setTextColor(OLED_WHITE);
  display.setCursor(6, 97);
  display.print("Light: ");

  display.setTextColor(OLED_GREEN);
  display.print(lightingModes[lightingMode]);

  // Bluetooth status
  display.setTextColor(OLED_WHITE);
  display.setCursor(6, 113);
  display.print("BLE: ");

  display.setTextColor(
    connected ? OLED_GREEN : OLED_RED
  );

  display.print(
    connected ? "Connected" : "Offline"
  );
}


void loop() {
  handleButtons();
  handleLighting();
  handleDisplay();
  
  // Disable simulated acceleration if commands stop arriving
  if (forwardActive &&
      millis() - lastCommandTime > COMMAND_TIMEOUT) {

    forwardActive = false;
    Serial.println("SAFETY: Command timeout - forward disabled");
  }

  // Request telemetry from the VESC every 2 seconds
  if (millis() - lastTelemetryTime >= TELEMETRY_INTERVAL) {
    lastTelemetryTime = millis();

    if (vesc.getVescValues()) {
      batteryVoltage = vesc.data.inpVoltage;
      telemetryAvailable = true;

      Serial.print("VESC Voltage: ");
      Serial.print(vesc.data.inpVoltage);
      Serial.println(" V");

      Serial.print("VESC RPM: ");
      Serial.println(vesc.data.rpm);

      String telemetry =
        "V=" + String(vesc.data.inpVoltage, 2) +
        ";RPM=" + String(vesc.data.rpm, 0);

      telemetryCharacteristic->setValue(telemetry.c_str());
      telemetryCharacteristic->notify();
    } else {
        telemetryAvailable = false;
        Serial.println("VESC telemetry unavailable");
      }
  }

  delay(10);
}
