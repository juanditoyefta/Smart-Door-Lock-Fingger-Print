#include <HardwareSerial.h>
#include <Adafruit_Fingerprint.h>

#define RELAY_PIN 5

const uint8_t RELAY_ACTIVE = HIGH;
const uint8_t RELAY_INACTIVE = LOW;

// Serial AS608 pada UART2 (GPIO16 = RX, GPIO17 = TX)
HardwareSerial mySerial(2);
Adafruit_Fingerprint finger = Adafruit_Fingerprint(&mySerial);

/* =====================================================
                FUNCTION PROTOTYPES
   ===================================================== */
char readSerialChar();
int readSerialInt();
int getFingerprintID();
void unlockDoor();
void enrollFingerprint();
void deleteAllFingerprints();
/* ===================================================== */

void setup() {
    Serial.begin(115200);
    mySerial.begin(57600, SERIAL_8N1, 16, 17);

    pinMode(RELAY_PIN, OUTPUT);
    digitalWrite(RELAY_PIN, RELAY_INACTIVE);

    Serial.println("\n[ SISTEM DOOR LOCK AS608 + RELAY ]");
    delay(1000);

    if (finger.verifyPassword()) {
        Serial.println("Sensor AS608 terdeteksi!");
    } else {
        Serial.println("Gagal mendeteksi sensor sidik jari!");
        while (1) delay(1);
    }

    Serial.println("\nKetik perintah di Serial:");
    Serial.println("  d = daftar sidik jari baru");
    Serial.println("  h = hapus semua sidik jari");
    Serial.println("  (diam) = mode pencocokan sidik jari");
}

void loop() {
    if (Serial.available()) {
        char cmd = readSerialChar();

        if (cmd == 'd' || cmd == 'D') {
            Serial.println("\n[ MODE DAFTAR SIDIK JARI BARU ]");
            enrollFingerprint();
        } 
        else if (cmd == 'h' || cmd == 'H') {
            deleteAllFingerprints();
        }
    }
    else {
        int id = getFingerprintID();
        if (id >= 0) {
            Serial.print("Sidik jari cocok, ID: ");
            Serial.println(id);
            unlockDoor();
        }
        delay(500);
    }
}

/* =====================================================
                FINGERPRINT MATCHING
   ===================================================== */

int getFingerprintID() {
    uint8_t p = finger.getImage();
    if (p != FINGERPRINT_OK) return -1;

    p = finger.image2Tz();
    if (p != FINGERPRINT_OK) return -1;

    p = finger.fingerFastSearch();
    if (p != FINGERPRINT_OK) return -1;

    return finger.fingerID;
}

/* =====================================================
                    RELAY CONTROL
   ===================================================== */

void unlockDoor() {
    Serial.println("Pintu terbuka!");

    digitalWrite(RELAY_PIN, RELAY_ACTIVE);
    delay(5000);
    digitalWrite(RELAY_PIN, RELAY_INACTIVE);

    Serial.println("Pintu terkunci kembali");
}

/* =====================================================
                   MODE DAFTAR SIDIK JARI
   ===================================================== */

void enrollFingerprint() {
    Serial.print("Masukkan ID (1-127): ");
    int id = readSerialInt();

    if (id <= 0 || id > 127) {
        Serial.println("❌ ID tidak valid!");
        return;
    }

    Serial.print("Mendaftarkan ID #");
    Serial.println(id);

    int p = -1;
    Serial.println("Tempelkan jari anda ke sensor...");

    while (p != FINGERPRINT_OK) {
        p = finger.getImage();
        if (p == FINGERPRINT_NOFINGER) continue;
    }

    Serial.println("Gambar diterima");
    p = finger.image2Tz(1);
    if (p != FINGERPRINT_OK) {
        Serial.println("❌ Gagal memproses gambar pertama");
        return;
    }

    Serial.println("Lepaskan jari...");
    delay(2000);
    while (finger.getImage() != FINGERPRINT_NOFINGER);

    Serial.println("Tempelkan lagi jari yang sama...");
    p = -1;
    while (p != FINGERPRINT_OK) {
        p = finger.getImage();
        if (p == FINGERPRINT_NOFINGER) continue;
    }

    p = finger.image2Tz(2);
    if (p != FINGERPRINT_OK) {
        Serial.println("❌ Gagal memproses gambar kedua");
        return;
    }

    p = finger.createModel();
    if (p == FINGERPRINT_OK) {
        Serial.println("✅ Model berhasil dibuat!");
    } else {
        Serial.println("❌ Gagal membuat model");
        return;
    }

    p = finger.storeModel(id);
    if (p == FINGERPRINT_OK) {
        Serial.println("✅ Sidik jari berhasil disimpan!");
    } else {
        Serial.println("❌ Gagal menyimpan sidik jari");
    }
}

/* =====================================================
                 HAPUS SEMUA SIDIK JARI
   ===================================================== */

void deleteAllFingerprints() {
    Serial.println("\nHapus semua sidik jari? (y/n)");
    char confirm = readSerialChar();
    if (confirm != 'y' && confirm != 'Y') {
        Serial.println("❌ Batal hapus.");
        return;
    }

    Serial.println("Menghapus semua sidik jari...");
    uint8_t p = finger.emptyDatabase();

    if (p == FINGERPRINT_OK) {
        Serial.println("✅ Semua sidik jari berhasil dihapus!");
    } else {
        Serial.println("❌ Gagal menghapus database");
    }
}

/* =====================================================
                    INPUT SERIAL UTILITIES
   ===================================================== */

char readSerialChar() {
    while (!Serial.available()) delay(10);
    String input = Serial.readStringUntil('\n');
    input.trim();
    if (input.length() > 0) return input.charAt(0);
    return '\0';
}

int readSerialInt() {
    while (!Serial.available()) delay(10);
    String input = Serial.readStringUntil('\n');
    input.trim();
    return input.toInt();
}
