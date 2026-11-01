#include <VescUart.h>

#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>

// Bluetooth UUIDs
#define SERVICE_UUID "12345678-1234-1234-1234-123456789abc"
#define COMMAND_UUID "87654321-4321-4321-4321-cba987654321"

#define TELEMETRY_UUID "abcd1234-5678-1234-5678-abcdef123456"

BLECharacteristic* telemetryCharacteristic = nullptr;

VescUart vesc;

class ServerCallbacks : public BLEServerCallbacks {
  void onConnect(BLEServer* server) override {
    Serial.println("Bluetooth client connected!");
  }

  void onDisconnect(BLEServer* server) override {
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

void loop() {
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
      Serial.println("VESC telemetry unavailable");
    }
  }

  delay(10);
}
