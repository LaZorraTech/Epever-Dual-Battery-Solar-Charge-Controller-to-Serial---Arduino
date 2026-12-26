// Reads an EPEVER EPIPDB-COM dual battery solar charge controller and prints
// its readings on the USB serial port (115200 baud) once a second.
//
// The controller's RJ45 port is 5V serial, 9600 baud (not Modbus), so both
// data lines go through a 3.3V <-> 5V level shifter (LV = 3.3V, HV = 5V).
// RJ45 pins, standard numbering (looking into the socket with the clip notch
// at the bottom, pin 1 is on the left):
//   pin 5 (controller TX) -> HV1 / LV1 -> GPIO4
//   pin 6 (controller RX) <- HV2 / LV2 <- GPIO5
//   pin 7 or 8 (GND)      -> GND, shared with the level shifter
//   pins 1 and 3 carry about battery voltage: leave pins 1 to 4 unconnected

#include <Arduino.h>
#include <EPIPDB.h>

const int RX_PIN = 4;
const int TX_PIN = 5;
const uint32_t POLL_MS = 1000;      // ask for a reading once a second
const uint32_t TIMEOUT_MS = 3000;   // no valid reading this long = no data

EPIPDB solar;
uint32_t bytesReceived = 0;         // since the last line, for fault finding

const char *batteryType() {
  switch (solar.getBatteryType()) {
    case 1:  return "Sealed";
    case 2:  return "Gel";
    case 3:  return "Flooded";
    default: return "?";
  }
}

void printReadings() {
  // datalen stays 0 until a frame has passed the library's CRC check
  if (solar.solardata.datalen == 0 || solar.getValidAge() > TIMEOUT_MS) {
    // 0 bytes points to the wiring; bytes without a reading to a garbled signal
    Serial.printf("No data from controller (%lu bytes received)\n", (unsigned long)bytesReceived);
    return;
  }
  float volts = solar.getPanelVoltage(), amps = solar.getPanelCurrent();
  int share = solar.getChargingPriority();   // percent of the charge going to battery 1
  Serial.printf("Batt1 %.2f V  Batt2 %.2f V  Panel %.2f V  %.2f A  %.1f W  Temp %d C  Type %s  Split %d/%d\n",
                solar.getBattery1Voltage(), solar.getBattery2Voltage(), volts, amps, volts * amps,
                solar.getTemperature(), batteryType(), share, 100 - share);
}

void setup() {
  Serial.begin(115200);
  Serial1.begin(9600, SERIAL_8N1, RX_PIN, TX_PIN);
}

void loop() {
  static uint32_t lastPoll = 0;

  while (Serial1.available()) {
    solar.handle((uint8_t)Serial1.read());
    bytesReceived++;
  }

  if (millis() - lastPoll >= POLL_MS) {
    lastPoll = millis();
    printReadings();          // the answer to the previous request
    bytesReceived = 0;
    solar.request(Serial1);
  }
}
