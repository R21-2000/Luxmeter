/*************************************************************
   WEMOS D1 MINI CLONE - ILLUMINANCE METER

   SENSOR:
   - BH1750
   - LDR

   OUTPUT:
   - Serial Monitor / Python CSV
   - Blynk IoT

   FITUR:
   - Power Law LDR
   - WiFi Auto Reconnect
   - Blynk Auto Reconnect
   - Sensor tetap bekerja walaupun WiFi terputus

   BLYNK:
   V0 = BH1750 Lux
   V1 = LDR ADC
   V2 = LDR Estimated Lux
   V3 = Difference Lux
   V4 = Error Percent
 *************************************************************/


// ============================================================
// BLYNK CONFIGURATION
// ============================================================

#define BLYNK_TEMPLATE_ID "isi id blynknya disini"
#define BLYNK_TEMPLATE_NAME "isi nama templatenya disini"
#define BLYNK_AUTH_TOKEN "isi tokennya disini"

// ============================================================
// LIBRARY
// ============================================================

#include <ESP8266WiFi.h>
#include <BlynkSimpleEsp8266.h>
#include <Wire.h>
#include <BH1750.h>
#include <math.h> 


// ============================================================
// WIFI
// ============================================================

char ssid[] = "taro nama wifi disini";
char pass[] = "taro password wifi disini";

// ============================================================
// SENSOR
// ============================================================

BH1750 lightMeter;


// ============================================================
// TIMER
// ============================================================

BlynkTimer timer;


// ============================================================
// POWER LAW LDR
//
// Lux = A × ADC^B
// ============================================================

const float A = 25932676.0;
const float B = -2.0738;


// ============================================================
// VARIABEL SENSOR
// ============================================================

float luxBH1750 = 0.0;
int ldrADC = 0;

float luxLDR = 0.0;
float selisih = 0.0;
float errorPersen = 0.0;


// ============================================================
// STATUS KONEKSI
// ============================================================

bool wifiSebelumnyaTerhubung = false;
bool blynkSebelumnyaTerhubung = false;


// ============================================================
// KONVERSI LDR ADC → LUX
// ============================================================

float hitungLuxLDR(int adc)
{
  // Kondisi sangat gelap
  if (adc >= 1023)
  {
    return 0.0;
  }

  // Hindari pangkat negatif pada ADC = 0
  if (adc <= 0)
  {
    return 0.0;
  }

  return A * pow((float)adc, B);
}


// ============================================================
// BACA SENSOR
// ============================================================

void bacaSensor()
{
  // ----------------------------------------------------------
  // BH1750
  // ----------------------------------------------------------

  luxBH1750 = lightMeter.readLightLevel();


  // ----------------------------------------------------------
  // LDR
  // ----------------------------------------------------------

  ldrADC = analogRead(A0);


  // ----------------------------------------------------------
  // POWER LAW
  // ----------------------------------------------------------

  luxLDR = hitungLuxLDR(ldrADC);


  // ----------------------------------------------------------
  // SELISIH
  // ----------------------------------------------------------

  selisih = abs(
    luxBH1750 - luxLDR
  );


  // ----------------------------------------------------------
  // ERROR
  // ----------------------------------------------------------

  if (luxBH1750 > 0.0)
  {
    errorPersen =
      (selisih / luxBH1750) * 100.0;
  }
  else
  {
    errorPersen = 0.0;
  }


  // ==========================================================
  // SERIAL MONITOR
  //
  // FORMAT TETAP SAMA
  // PYTHON LOGGER TETAP KOMPATIBEL
  // ==========================================================
  static unsigned long sampleCount = 0;
  sampleCount++;
  float time_s = millis() / 1000.0;

  Serial.print(sampleCount);
  Serial.print(",");
  Serial.print(time_s, 1);
  Serial.print(",");
  Serial.print(luxBH1750, 1);
  Serial.print(",");
  Serial.println(ldrADC);
}


// ============================================================
// KIRIM DATA KE BLYNK
// ============================================================

void kirimBlynk()
{
  // Hanya kirim kalau Blynk online
  if (!Blynk.connected())
  {
    return;
  }

  Blynk.virtualWrite(V0, luxBH1750);
  Blynk.virtualWrite(V1, ldrADC);
  Blynk.virtualWrite(V2, luxLDR);
  Blynk.virtualWrite(V3, selisih);
  Blynk.virtualWrite(V4, errorPersen);
}


// ============================================================
// CEK & RECONNECT WIFI
// ============================================================

void cekWiFi()
{
  // ==========================================================
  // WIFI TERHUBUNG
  // ==========================================================

  if (WiFi.status() == WL_CONNECTED)
  {
    // Tampilkan hanya ketika status berubah
    if (!wifiSebelumnyaTerhubung)
    {
      Serial.println();
      Serial.println("=======================================");
      Serial.println("WiFi : CONNECTED");

      Serial.print("SSID : ");
      Serial.println(WiFi.SSID());

      Serial.print("IP   : ");
      Serial.println(WiFi.localIP());

      Serial.println("=======================================");
      Serial.println();

      wifiSebelumnyaTerhubung = true;
    }

    return;
  }


  // ==========================================================
  // WIFI TERPUTUS
  // ==========================================================

  if (wifiSebelumnyaTerhubung)
  {
    Serial.println();
    Serial.println("=======================================");
    Serial.println("WiFi : DISCONNECTED");
    Serial.println("Sensor tetap bekerja...");
    Serial.println("Mencari WiFi kembali...");
    Serial.println("=======================================");
    Serial.println();

    wifiSebelumnyaTerhubung = false;
  }


  // ==========================================================
  // COBA HUBUNGKAN KEMBALI
  // ==========================================================

  WiFi.disconnect();

  WiFi.begin(
    ssid,
    pass
  );
}


// ============================================================
// CEK & RECONNECT BLYNK
// ============================================================

void cekBlynk()
{
  // Jangan mencoba Blynk kalau WiFi belum ada
  if (WiFi.status() != WL_CONNECTED)
  {
    blynkSebelumnyaTerhubung = false;
    return;
  }


  // ==========================================================
  // BLYNK SUDAH CONNECTED
  // ==========================================================

  if (Blynk.connected())
  {
    if (!blynkSebelumnyaTerhubung)
    {
      Serial.println();
      Serial.println("Blynk : CONNECTED");
      Serial.println();

      blynkSebelumnyaTerhubung = true;
    }

    return;
  }


  // ==========================================================
  // COBA CONNECT BLYNK
  //
  // Timeout pendek supaya sensor tidak freeze lama
  // ==========================================================

  Serial.println("Mencoba koneksi Blynk...");

  if (Blynk.connect(1000))
  {
    Serial.println("Blynk : CONNECTED");

    blynkSebelumnyaTerhubung = true;
  }
  else
  {
    Serial.println("Blynk : belum terhubung");

    blynkSebelumnyaTerhubung = false;
  }
}


// ============================================================
// SETUP
// ============================================================

void setup()
{
  Serial.begin(115200);

  delay(500);


  Serial.println();
  Serial.println("=======================================");
  Serial.println("         WEMOS LUX METER");
  Serial.println("=======================================");
  Serial.println();


  // ==========================================================
  // I2C
  //
  // SDA = D2
  // SCL = D1
  // ==========================================================

  Wire.begin(D2, D1);


  // ==========================================================
  // BH1750
  // ==========================================================

  if (lightMeter.begin())
  {
    Serial.println("BH1750 : OK");
  }
  else
  {
    Serial.println("BH1750 : ERROR");
  }


  // ==========================================================
  // WIFI
  // ==========================================================

  WiFi.mode(WIFI_STA);

  // ESP8266 mencoba reconnect otomatis
  WiFi.setAutoReconnect(true);
  WiFi.persistent(false);

  Serial.println();
  Serial.print("Mencari WiFi : ");
  Serial.println(ssid);


  // Mulai koneksi WiFi
  // TIDAK menunggu sampai connected
  WiFi.begin(
    ssid,
    pass
  );


  // ==========================================================
  // BLYNK
  //
  // HANYA CONFIG
  // TIDAK menggunakan Blynk.begin()
  // ==========================================================

  Blynk.config(
    BLYNK_AUTH_TOKEN
  );


  // ==========================================================
  // TIMER SENSOR
  // ==========================================================

  timer.setInterval(
    1000L,
    bacaSensor
  );


  // ==========================================================
  // TIMER BLYNK
  // ==========================================================

  timer.setInterval(
    1000L,
    kirimBlynk
  );


  // ==========================================================
  // CEK WIFI SETIAP 5 DETIK
  // ==========================================================

  timer.setInterval(
    5000L,
    cekWiFi
  );


  // ==========================================================
  // CEK BLYNK SETIAP 5 DETIK
  // ==========================================================

  timer.setInterval(
    5000L,
    cekBlynk
  );


  Serial.println();
  Serial.println("SYSTEM READY");
  Serial.println("Sensor tidak bergantung pada WiFi.");
  Serial.println();
}


// ============================================================
// LOOP
// ============================================================

void loop()
{
  // Jalankan Blynk hanya jika WiFi tersedia
  if (WiFi.status() == WL_CONNECTED)
  {
    Blynk.run();
  }

  // Sensor dan reconnect tetap berjalan
  timer.run();
}