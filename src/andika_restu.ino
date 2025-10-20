#include <SPI.h>
#include <MFRC522.h>

#define SS_PIN 21
#define RST_PIN 22
#define BUZZER_PIN 4
#define RELAY_PIN 16

MFRC522 mfrc522(SS_PIN, RST_PIN);

// UID kartu yang diizinkan
byte kartuTerdaftar[][4] = {
  {0xB9, 0xC8, 0x3A, 0x03},
  {0x64, 0x1C, 0xC5, 0xC0}
};
int jumlahKartu = sizeof(kartuTerdaftar) / sizeof(kartuTerdaftar[0]);

String perintahSerial = "";

// Variabel buka pintu tanpa delay
bool pintuTerbuka = false;
unsigned long waktuBuka = 0;
const unsigned long durasiBuka = 5000; // 5 detik

void setup() {
  Serial.begin(115200);
  SPI.begin();
  mfrc522.PCD_Init();

  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, HIGH); // Relay mati awal (asumsi aktif LOW)

  Serial.println("Scan kartu atau ketik 'open' di Serial.");
}

void loop() {
  cekSerialInput();    // Baca perintah dari Serial

  cekKartuRFID();      // Cek kartu RFID

  cekTimerPintu();     // Tutup pintu setelah waktu habis
}

void cekSerialInput() {
  while (Serial.available()) {
    char karakter = Serial.read();
    if (karakter == '\n' || karakter == '\r') {
      if (perintahSerial.equalsIgnoreCase("open")) {
        Serial.println("Perintah 'open' diterima ✅");
        bunyikanBuzzer(); // Bunyikan buzzer saat perintah diterima
        bukaPintu();
      }
      perintahSerial = "";
    } else {
      perintahSerial += karakter;
    }
  }
}

void cekKartuRFID() {
  if (!mfrc522.PICC_IsNewCardPresent()) {
    return;
  }
  if (!mfrc522.PICC_ReadCardSerial()) {
    return;
  }

  Serial.print("UID Kartu: ");
  for (byte i = 0; i < mfrc522.uid.size; i++) {
    Serial.print(mfrc522.uid.uidByte[i] < 0x10 ? "0" : "");
    Serial.print(mfrc522.uid.uidByte[i], HEX);
    Serial.print(" ");
  }
  Serial.println();

  if (kartuValid(mfrc522.uid.uidByte)) {
    Serial.println("Kartu valid ✅");
    bunyikanBuzzer(); // Bunyikan buzzer saat kartu valid
    bukaPintu();

    // Tidak perlu loop while ini, karena PICC_HaltA() akan mereset.
    // Jika Anda ingin memastikan kartu diangkat, Anda bisa menambahkan delay
    // singkat di sini atau setelah PICC_HaltA() untuk memberi waktu.
    // Namun, untuk kasus Anda, ini malah menghambat deteksi berikutnya.
    // Serial.println("Kartu sudah diangkat, siap scan lagi."); // Ini mungkin tidak akurat

  } else {
    Serial.println("Kartu tidak dikenal ❌");
    // Gunakan fungsi bunyikanBuzzer() untuk konsistensi
    digitalWrite(BUZZER_PIN, HIGH);
    delay(1500); // Buzzer lebih lama untuk kartu tidak dikenal
    digitalWrite(BUZZER_PIN, LOW);
  }

  // Wajib reset komunikasi kartu setelah setiap percobaan pembacaan
  mfrc522.PICC_HaltA();
  mfrc522.PCD_StopCrypto1();
}

void cekTimerPintu() {
  if (pintuTerbuka && (millis() - waktuBuka >= durasiBuka)) {
    digitalWrite(RELAY_PIN, HIGH); // Relay OFF (tutup pintu)
    SPI.begin();
    mfrc522.PCD_Init();
    pintuTerbuka = false; // Reset status agar bisa buka lagi
    Serial.println("Pintu terkunci kembali 🔒");
  }
}

void bukaPintu() {
  // Hapus kondisi if (!pintuTerbuka) di sini
  // agar pintu selalu bisa dibuka jika perintah diberikan,
  // dan timer yang akan menutupnya kembali.
  digitalWrite(RELAY_PIN, LOW);     // Relay ON (buka pintu)
  waktuBuka = millis();             // Catat waktu buka
  pintuTerbuka = true;              // Status pintu terbuka
  Serial.println("Pintu terbuka 🚪🔓");

  // Buzzer sudah dibunyikan di cekKartuRFID() atau cekSerialInput()
  // Ini bisa dipertahankan jika Anda ingin buzzer khusus saat pintu dibuka
  digitalWrite(BUZZER_PIN, HIGH);
  delay(300);
  digitalWrite(BUZZER_PIN, LOW);
  SPI.begin();
  mfrc522.PCD_Init();

}

bool kartuValid(byte *uid) {
  for (int i = 0; i < jumlahKartu; i++) {
    bool cocok = true;
    for (int j = 0; j < 4; j++) {
      if (kartuTerdaftar[i][j] != uid[j]) {
        cocok = false;
        break;
      }
    }
    if (cocok) return true;
  }
  return false;
}

void bunyikanBuzzer() {
  digitalWrite(BUZZER_PIN, HIGH);
  delay(300);
  digitalWrite(BUZZER_PIN, LOW);
}