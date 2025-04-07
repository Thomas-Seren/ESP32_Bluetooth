//This example code is in the Public Domain (or CC0 licensed, at your option.)
//By Evandro Copercini - 2018
//
//This example creates a bridge between Serial and Classical Bluetooth (SPP)
//and also demonstrate that SerialBT have the same functionalities of a normal Serial

#include "BluetoothSerial.h"

#if !defined(CONFIG_BT_ENABLED) || !defined(CONFIG_BLUEDROID_ENABLED)
#error Bluetooth is not enabled! Please run `make menuconfig` to and enable it
#endif

BluetoothSerial SerialBT;

float airspeed=30;
int millivolt=3300;

int sign = 1;

int last_send=0;


String calculateNMEAChecksum(String nmeaSentence) {
  // Remove the leading '$' if present
  if (nmeaSentence.startsWith("$")) {
      nmeaSentence.remove(0, 1);
  }

  // Find the position of the checksum delimiter '*'
  int checksumIndex = nmeaSentence.indexOf('*');
  if (checksumIndex != -1) {
      nmeaSentence.remove(checksumIndex); // Remove the checksum part
  }

  // Calculate the checksum using XOR
  byte checksum = 0;
  for (int i = 0; i < nmeaSentence.length(); i++) {
      checksum ^= nmeaSentence.charAt(i);
  }

  // Convert checksum to hexadecimal string
  String checksumHex = String(checksum, HEX);
  // Ensure it's two digits
  if (checksumHex.length() < 2) {
      checksumHex = "0" + checksumHex;
  }
  checksumHex.toUpperCase();
  return checksumHex; // Return in uppercase
}

String NMEAmessage(String nmeaSentence) {
  if (!nmeaSentence.startsWith("$")) {
    nmeaSentence = "$" + nmeaSentence;
}
  return nmeaSentence + "*" + calculateNMEAChecksum(nmeaSentence) +"\r\n";
}

void SendNMEAMessage(String nmea_message){
  Serial.print(NMEAmessage(nmea_message));
  SerialBT.print(NMEAmessage(nmea_message));
}

void setup() {
  Serial.begin(115200);
  SerialBT.begin("ESP32test"); //Bluetooth device name
  Serial.println("The device started, now you can pair it with bluetooth!");
}
void loop() {
  if (Serial.available()) {
    SerialBT.write(Serial.read());
  }
  if (SerialBT.available()) {
    Serial.write(SerialBT.read());
  }
  // SerialBT.println("$PTAS1,+0.1,+0.0,+3000,0*34");
  // SerialBT.println("$PBB50,000,+0.1,3.7,0,0,1.00,0,25*65");
  // SerialBT.println("$XCTOD,"+String(random())+",field2,...,field50");
  airspeed += sign * .01;
  millivolt = (millivolt + 1 - 3300) % 900 + 3300;
  if (airspeed > 60) { sign = -1; } else if (airspeed < 30) {sign = +1; }
  if (millis() - last_send > 100){
    last_send = millis();
    SendNMEAMessage("$PDGFTL1,,,,,"+String(int(round(airspeed)))+",,28,65,"+String(float(millivolt)/1000)+",");
    // SendNMEAMessage("$PDGFTL1,2025,2000,250,-14,45,134,28,65,382,153");
    SendNMEAMessage("$XCTOD,"+String(airspeed)+","+String(float(millivolt)/1000)+",");
    // SendNMEAMessage("$GPGGA,112426.000,4429.6564,N,01120.8056,E,1,6,1.37,58.9,M,47.6,M,,");
    // SendNMEAMessage("$GPRMC,112426.000,A,4429.6564,N,01120.8056,E,0.62,15.74,271218,,,A");
}
  // SerialBT.println(*6F");
  // SerialBT.println("$GPRMC,112426.000,A,4429.6564,N,01120.8056,E,0.62,15.74,271218,,,A*53");
  delay(10);
}
