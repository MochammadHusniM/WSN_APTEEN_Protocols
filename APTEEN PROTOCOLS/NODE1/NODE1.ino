#include <SPI.h>              // include libraries
#include <LoRa.h>
#include <WiFi.h>
#include "RTClib.h"
#include <Wire.h>
#include <Adafruit_INA219.h>
RTC_DS3231 rtc;
Adafruit_INA219 ina219;

#ifdef ARDUINO_SAMD_MKRWAN1300
#error "This example is not compatible with the Arduino MKR WAN 1300 board!"
#endif

const int csPin = 5;          // LoRa radio chip select
const int resetPin = 14;       // LoRa radio reset
const int irqPin = 2;         // change for your board; must be a hardware interrupt pin // change for your board; must be a hardware interrupt pin
String outgoing;              // outgoing message
byte chBool[2] = {0, 1};  // Contoh isi array
byte thisNode = 0xAA;     // address of this device
byte NODE2 = 0xBB;      // destination to send to
byte sinkNode = 0xCC;      // destination to send to
long lastSendTime = 0;        // last send time
int interval = 2000;          // interval between sends

bool cluster[2]= {0,0}; // cek cluster apakah semua terisi

bool clusterHead[2] = {0, 0};

///
int detik;
int menit;

bool sudahKirim = false;
int lastDetik = -1;

// Variabel global penentuan CH -------------------------------------------------------
bool isCH = false;       // Apakah node ini Cluster Head?
float P = 0.5;           // Probabilitas jadi CH (misal 10%)
int roundNumber = 0;     // Hitungan round
bool sudahCetakCH = false;    // Flag: sudah cetak pesan "Saya menjadi Cluster Head" di ronde ini
//-------------------------------------------------------


//---------------------variabel sensor
int soil = 13;
int soilValue;
#define soilPin 34
int persentaseCurrent;
int persentase;

int currentSoil; 
float currentFlow;
float currentVoltage;

//averagesum
int soilAvg;
int soilSum;

float arusAvg;
float arusSum;

float voltageAvg;
float voltageSum;

int totalPacketData;

// ------------------------------------

int sendSecond[5];
int sendMinutes[5];


void setupPhase();
void pilihCH();
void steadyPhase();
void sendToSink();

bool setupPhaseMode = true;
bool steadyPhaseMode = false;
bool currentCH = false;
bool pastCH = false;

//variabelKirim
String pesanCluster;



void setup() {
  Serial.begin(9600);                   // initialize serial
  while (!Serial);
  if (! rtc.begin()) {
    Serial.println("Couldn't find RTC");
    Serial.flush();
    while (1) delay(10);
  }
  if (! ina219.begin()) {
    Serial.println("Failed to find INA219 chip");
    while (1) { delay(10); }
  }
  // Serial.println("LoRa Duplex with callback");
  // override the default CS, reset, and IRQ pins (optional)
  LoRa.setPins(csPin, resetPin, irqPin);// set CS, reset, IRQ pin

  if (!LoRa.begin(915E6)) {             // initialize ratio at 915 MHz
    Serial.println("LoRa init failed. Check your connections.");
    while (true);                       // if failed, do nothing
  }
  Serial.println("LoRa init succeeded. NODE 1");
}

void loop() {
  DateTime now = rtc.now() + TimeSpan(0,0,0,20);
  menit = now.minute();
  detik = now.second();
  // Serial.print(menit);
  // Serial.print(":");
  // Serial.println(detik);
  // sensorIna();
  if(setupPhaseMode){
    setupPhase();
  }
  if(steadyPhaseMode){
    steadyPhase();
  }
}
bool sent = true;
bool chDipilih = false;

void setupPhase() {
  int blok = detik % 15; // akan berulang 0-14

  if (blok > 0 && blok <= 5) {
    // sending
    if(!chDipilih){
      pilihCH();
      chDipilih = true;
    }
    sendMessage(isCH ? "1" : "0");
    delay(1000);
  } 
  else if (blok > 5 && blok <= 10) {
    // receive
    onReceive(LoRa.parsePacket());
  } 
  else if (blok > 10 && blok <= 14) { 
    // checking
    checkingCluster();
    resetCetakCH();
    chDipilih = false;
  }
}


void steadyPhase(){
  if(clusterHead[0]){
    onReceive(LoRa.parsePacket());
    if(menit == sendMinutes[4] && detik > 56 && detik < 58){
      Serial.print("Total Paket data diterima : ");
      Serial.println(totalPacketData);
      Serial.print("Total Soil : ");
      Serial.println(soilSum);
      Serial.print("Total Voltage : ");
      Serial.println(voltageSum);
      Serial.print("Total Arus : ");
      Serial.println(arusSum);

      soilAvg = soilSum/totalPacketData;
      Serial.print("Avg Soil : ");
      Serial.println(soilAvg);

      Serial.print("Voltage : ");
      Serial.println(voltageSum);

      Serial.print("Arus : ");
      Serial.println(soilSum);
      
      String sink = String("1") + "," + 
              String(soilAvg) + "," + 
              String(voltageSum) + "," + 
              String(arusSum) + "," + "1";
      sendToSink(sink);

      pastCH = isCH;
      resetCetakCH();
    }
    if(menit == sendMinutes[4] && detik == 59){
        setupPhaseMode = true;
        steadyPhaseMode = false;
        soilAvg = 0;
        soilSum = 0;
        arusAvg = 0;
        arusSum = 0;
        voltageAvg = 0;
        voltageSum = 0;
        totalPacketData = 0;
        roundNumber++;
    }
  }else{
    for (int i = 0; i < 5; i++) {
      if (menit == sendMinutes[i] && detik >= 50 && detik < 54) {
        Serial.println("Kirim ke CLuster head");
        
        //saat pertama kali dijalankan
        if(menit == sendMinutes[0] && roundNumber == 0){
          int value = analogRead(soilPin); // read the analog value from sensor
          Serial.print("Moisture value: ");
          Serial.println(value);
          currentSoil = value;
          persentaseCurrent = map(value, 4095, 0, 0, 100);
          
          Serial.print("Persentase: ");
          Serial.println(persentaseCurrent);
          
          sensorIna();
          Serial.print("Voltage battery: ");
          Serial.println(currentVoltage);

          Serial.print("Arus node: ");
          Serial.println(currentFlow);
          
          
          Serial.println("Kirim Pertama Kali. . . .");
          
          String stringPersentase = String("1") + "," + 
              String(persentaseCurrent) + "," + 
              String(currentVoltage) + "," + 
              String(currentFlow) + "," + "2";
          // Mengirim string..........................

          sendMessage(stringPersentase);
          continue;
        }

        if(menit == sendMinutes[4]){
          Serial.println("-----------------------COUNT TIME----------------------------");
          sensorIna();
          int value = analogRead(soilPin); // read the analog value from sensor
          Serial.print("Moisture value: ");
          Serial.println(value);
          currentSoil = value;
          persentaseCurrent = map(value, 4095, 0, 0, 100);
          
          Serial.print("Persentase: ");
          Serial.println(persentaseCurrent);

          Serial.print("Voltage battery: ");
          Serial.println(currentVoltage);

          Serial.print("Arus node: ");
          Serial.println(currentFlow);
          String stringPersentase = String("2") + "," + 
              String(persentaseCurrent) + "," + 
              String(currentVoltage) + "," + 
              String(currentFlow) + "," + "1";
          sendMessage(stringPersentase);
          Serial.println("---------------------------------------------------");

          continue;
        }
        

        bool treshold = tresholdValue(currentSoil);
        if(treshold){
          sensorIna();
          Serial.print("Voltage battery: ");
          Serial.println(currentVoltage);

          Serial.print("Arus node: ");
          Serial.println(currentFlow);
          
          
          Serial.println("Kirim Pertama Kali. . . .");
          Serial.println("Kirim . . . .");
          Serial.println("Kirim . . . .");
          String stringPersentase = String("1") + "," + 
              String(persentaseCurrent) + "," + 
              String(currentVoltage) + "," + 
              String(currentFlow) + "," + "2";
          // Mengirim string
          sendMessage(stringPersentase);
        }
      } 
    }
    if(menit == sendMinutes[4] && detik == 59){
        setupPhaseMode = true;
        steadyPhaseMode = false;
        pastCH = isCH;
        resetCetakCH();
        roundNumber++;
        
    }
  }
}

void sendMessage(String outgoing) {
  LoRa.beginPacket();                   // start packet
  LoRa.write(NODE2);              // tujuan
  LoRa.write(thisNode);             // alamat
  LoRa.write(outgoing.length());        // panjang payload
  LoRa.print(outgoing);                 // isi payload
  LoRa.endPacket();  
  onReceive(LoRa.parsePacket());
                     // finish packet and send it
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
  cluster[1] = true;
  if(pesan == "1"){
    clusterHead[1] = true;
  }else{
    clusterHead[1] = false;
  }

  if(steadyPhaseMode){
    pesanCluster = pesan;
    Serial.print("Pesan Node : ");
    Serial.println(pesanCluster);

    int nodeIDtemp;         // Variabel untuk node ID
    int moistureTemp;     // Variabel untuk kelembapan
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
    
    totalPacketData++;
    soilSum += moistureTemp;
    arusSum = arusTemp;
    voltageSum = voltaseTemp;

  }
}

void checkingClusterHead() {
  int intervalMinutes[] = {1, 2, 3, 4, 5}; // jadwal kirim (menit)
  bool allTrue = true; // Asumsikan awalnya semua benar
  for (byte i = 0; i < 2; i++) {
      if (clusterHead[i] == 0) { // Ada yang false
          allTrue = false;
          break; // Tidak perlu cek sisanya
      }
  }
  if (allTrue) {
      Serial.println("Semua Node Cluster Head");
      return;
  } 
  for (int i = 0; i < 2; i++) {
    if (clusterHead[i]) {
      Serial.print("Cluster Head telah dipilih Node ");
      Serial.println(i + 1); 
      pastCH = currentCH;
      setupPhaseMode = false;
      steadyPhaseMode = true;
      Serial.println("Masuk Steady");
      /*Atur jadwal kirim permenit
      +2 -> round pertama mengirim biasa
      +4 -> memperhatikan treshold
      +6 -> memperhatikan treshold 
      +8 -> memperhatikan treshold
      +10 -> Count time
      */
      for (int idx = 0; idx < 5; idx++) {
        int totalMenit = menit + intervalMinutes[idx];
        sendMinutes[idx] = totalMenit % 60; // reset ke 0 kalau lewat 59
      }
      // Cetak jadwal
      for (int idx = 0; idx < 5; idx++) {
        Serial.print("Jadwal ke-");
        Serial.print(idx + 1);
        Serial.print(": ");
        Serial.println(sendMinutes[idx]);
      }
    }
  }
}

void checkingCluster() {
  bool allTrue = true; // Asumsikan awalnya semua benar

  for (byte i = 0; i < 2; i++) {
    if (cluster[i] == 1) { // TRUE
      Serial.print("Cluster[");
      Serial.print(i);
      Serial.println("] = TRUE");
    } else { // FALSE
      Serial.print("Cluster[");
      Serial.print(i);
      Serial.println("] = FALSE");
      allTrue = false;
    }
  }

  if (allTrue) {
    Serial.println("Semua TRUE");
    checkingClusterHead();
  } else {
    Serial.println("Ada yang FALSE");
  }
}



void pilihCH() {
  cluster[0] = true;
  currentCH = pastCH;
  
  if (!currentCH) {
    int modRound = roundNumber % int(1 / P);
    float T = P / (1 - P * modRound);
    float randNum = random(0, 100) / 100.0; // Random 0.00 - 0.99
    Serial.print("Random Num : ");
    Serial.println(randNum);
    Serial.print("T Num : ");
    Serial.println(T);
    Serial.print("Round : ");
    Serial.println(roundNumber);
    if (randNum < T) {
      isCH = true;
      currentCH = true;
      
      if (!currentCH) { // Cek apakah sudah cetak
        Serial.println("-------------------------------Saya menjadi Cluster Head----------------------");
        currentCH = true; // Tandai sudah dicetak
      }
    } else {
      Serial.println("-------------------------------Saya Tidak Menjadi Cluster Head----------------------");

      isCH = false;
    }
  } else {
    Serial.println("-------------------------------Saya Tidak Menjadi Cluster Head----------------------132134");
    isCH = false; // Sudah pernah jadi CH
  }
  clusterHead[0] = isCH;
  Serial.print("Kondisi CH Saat ini : ");
  Serial.println(isCH);
}

// Panggil ini ketika ronde baru dimulai
void resetCetakCH() {
  currentCH = pastCH;
  for(int i = 0; i < 2; i++){
    cluster[i] = false;
  }
}


#define SOFT_TRESHOLD 5         // batas treshold soft dalam persen
#define HARD_TRESHOLD_MIN 20    // batas treshold keras minimal dalam persen
#define HARD_TRESHOLD_MAX 70    // batas treshold keras maksimal dalam persen

bool tresholdValue(int soil){
  //NODE ID
  //MOISTURE
  //V
  //A
  //CH
  Serial.print("Kelembapan tanah Sebelumnya: ");
  Serial.println(currentSoil);
  Serial.print("Persentase: ");
  Serial.println(persentaseCurrent);

  Serial.print("Kelembapan tanah saat ini: ");
  int value = analogRead(soilPin);
  Serial.println(value);
  Serial.print("Persentase: ");
  persentase = map(value, 4095, 0, 0, 100);
  Serial.println(persentase);
  //persentase update
  bool kirimTreshold;

  // Cek Soft Threshold terlebih dahulu
  if (persentase < (persentaseCurrent - SOFT_TRESHOLD)) {
    Serial.println("Kelembapan tanah sedikit lebih rendah dari Nilai sebelumnya (Soft Threshold)!");
    kirimTreshold = true;
  } else if (persentase > (persentaseCurrent + SOFT_TRESHOLD)) {
    Serial.println("Kelembapan tanah sedikit lebih tinggi dari Nilai sebelumnya (Soft Threshold)!");
    kirimTreshold = true;
    
  } else {
    Serial.println("Kelembapan tanah tidak berubah.");
    kirimTreshold = false;
  }

  // Treshold Keras (Hard Threshold): Membatasi nilai kelembapan tanah antara 20% dan 70%
  if (persentase < HARD_TRESHOLD_MIN) {
    Serial.println("Kelembapan tanah terlalu rendah. Menetapkan ke 20%.");
    kirimTreshold = true;

  } else if (persentase > HARD_TRESHOLD_MAX) {
    kirimTreshold = true;
    Serial.println("Kelembapan tanah terlalu tinggi. Menetapkan ke 70%.");
  }
  currentSoil = value;
  persentaseCurrent = persentase;
  return kirimTreshold;
}

void sendToSink(String outgoing){
  Serial.println("----------------Pengiriman dimulai-----------------");
  LoRa.beginPacket();                   // start packet
  LoRa.write(sinkNode);              // add destination address
  LoRa.write(thisNode);             // add sender address
  LoRa.write(outgoing.length());        // add payload length
  LoRa.print(outgoing);                 // add payload
  LoRa.endPacket(); 
  onReceive(LoRa.parsePacket());
  Serial.println("----------------Pengiriman Selesai-----------------");
}

void sensorIna(){
  float shuntvoltage = 0;
  float busvoltage = 0;
  float current_mA = 0;
  float loadvoltage = 0;
  float power_mW = 0;

  shuntvoltage = ina219.getShuntVoltage_mV();
  busvoltage = ina219.getBusVoltage_V();
  current_mA = ina219.getCurrent_mA();
  power_mW = ina219.getPower_mW();
  loadvoltage = busvoltage - (shuntvoltage / 1000);
  
  Serial.print("Bus Voltage:   "); Serial.print(busvoltage); Serial.println(" V");
  Serial.print("Shunt Voltage: "); Serial.print(shuntvoltage); Serial.println(" mV");
  Serial.print("Load Voltage:  "); Serial.print(loadvoltage); Serial.println(" V");
  Serial.print("Current:       "); Serial.print(current_mA); Serial.println(" mA");
  Serial.print("Power:         "); Serial.print(power_mW); Serial.println(" mW");
  Serial.println("");

  currentFlow = current_mA;
  currentVoltage = busvoltage;
}