#include <SPI.h>              // include libraries
#include <LoRa.h>
#include <WiFi.h>
#include "time.h"

#ifdef ARDUINO_SAMD_MKRWAN1300
#error "This example is not compatible with the Arduino MKR WAN 1300 board!"
#endif

const int csPin = 5;          // LoRa radio chip select
const int resetPin = 14;       // LoRa radio reset
const int irqPin = 2;         // change for your board; must be a hardware interrupt pin // change for your board; must be a hardware interrupt pin
String outgoing;              // outgoing message
byte chBool[2] = {0, 1};  // Contoh isi array
byte thisNode = 0xCC;     // address of this device
byte NODE2 = 0xBB;      // destination to send to
byte NODE1 = 0xAA;      // destination to send to
    // destination to send to

const char* ssid     = "Islamic boarding house v3";
const char* password = "Yarabbalalamin";
const char* ntpServer = "pool.ntp.org";
const long  gmtOffset_sec = 7 * 3600;
const int   daylightOffset_sec = 0;

void setup() {
  Serial.begin(9600);                   // initialize serial
  while (!Serial);
  WiFi.begin(ssid, password);

  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println(" Connected.");
  configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);
  // Serial.println("LoRa Duplex with callback");

  // override the default CS, reset, and IRQ pins (optional)
  LoRa.setPins(csPin, resetPin, irqPin);// set CS, reset, IRQ pin

  if (!LoRa.begin(915E6)) {             // initialize ratio at 915 MHz
    Serial.println("LoRa init failed. Check your connections.");
    while (true);                       // if failed, do nothing
  }

  Serial.println("LoRa init succeeded. SINK NODE ");
}

void loop() {
  onReceive(LoRa.parsePacket());
}

void onReceive(int packetSize) {
  if (packetSize == 0) return;          // if there's no packet, return
  // read packet header bytes:
  int penerima = LoRa.read();          // recipient address
  byte sender = LoRa.read();            // sender address
  byte panjangPesan = LoRa.read();    // incoming msg length
  String pesan = "";                 // payload of packet
  while (LoRa.available()) {            // can't use readString() in callback, so
    pesan += (char)LoRa.read();      // add bytes one by one
  }
  // if (incomingLength != incoming.length()) {   // check length for error
  //   Serial.println("error: message length does not match length");
  //   return;                             // skip rest of function
  // }

  // if the recipient isn't this device or broadcast,
  if (penerima != thisNode) {
    return;                             // skip rest of function
  }

  // if message is for this device, or broadcast, print details:
  Serial.println("Received from: 0x" + String(sender, HEX)); // pengirim address
  Serial.println("Sent to: 0x" + String(penerima, HEX)); // penerima address
  Serial.println("Message length: " + String(panjangPesan)); 
  Serial.println("Message: " + pesan);
  Serial.println("RSSI: " + String(LoRa.packetRssi()));
  Serial.println("Snr: " + String(LoRa.packetSnr()));
  Serial.println();
  
  String pesanCluster = pesan;
  Serial.print("Pesan Node : ");
  Serial.println(pesanCluster);

  int nodeIDtemp;         // Variabel untuk node ID
  float moistureTemp;     // Variabel untuk kelembapan
  float voltaseTemp;      // Variabel untuk voltase
  float arusTemp;         // Variabel untuk arus
  int chTemp;             // Variabel untuk ch
  String values[5];
  int startIndex = 0;
  int commaIndex;
  
  for (int i = 0; i < 5; i++) {
    commaIndex = pesan.indexOf(',', startIndex);  // Cari koma berikutnya
    if (commaIndex == -1) { // Jika tidak ada koma, berarti itu adalah bagian terakhir
      values[i] = pesan.substring(startIndex);
    } else {
      values[i] = pesan.substring(startIndex, commaIndex);
    }
    startIndex = commaIndex + 1; // Update posisi untuk iterasi berikutnya
  }

  nodeIDtemp = values[0].toInt();
  moistureTemp = values[1].toFloat();
  voltaseTemp = values[2].toFloat();
  arusTemp = values[3].toFloat();
  chTemp = values[4].toInt();
  
  // Menampilkan hasil
  Serial.print("Node ID: ");
  Serial.println(nodeIDtemp);
  Serial.print("Moisture: ");
  Serial.println(moistureTemp);
  Serial.print("Voltase: ");
  Serial.println(voltaseTemp);
  Serial.print("Arus: ");
  Serial.println(arusTemp);
  Serial.print("CH: ");
  Serial.println(chTemp);
}

