import serial
import csv
import time
from datetime import datetime


# ============================================================
# KONFIGURASI
# ============================================================

PORT = "COM8"
BAUD = 115200

# Interval penyimpanan data ke CSV
INTERVAL = 1.0

# Timeout pembacaan serial
SERIAL_TIMEOUT = 0.2

# Waktu tunggu reconnect
RECONNECT_DELAY = 2

ser = None


# ============================================================
# NAMA FILE CSV OTOMATIS
# ============================================================

filename = datetime.now().strftime(
    "LuxMeter_%Y-%m-%d_%H-%M-%S.csv"
)


# ============================================================
# FUNGSI KONEKSI SERIAL
# ============================================================

def connect_serial():

    global ser

    while True:

        try:

            print()
            print(f"Menghubungkan ke {PORT} ...")

            ser = serial.Serial(
                port=PORT,
                baudrate=BAUD,
                timeout=SERIAL_TIMEOUT
            )

            # Tunggu koneksi USB/serial stabil
            time.sleep(2)

            # Buang data lama yang mungkin masih ada
            # di buffer serial
            ser.reset_input_buffer()

            time.sleep(1)

            # Bersihkan sekali lagi sebelum logging
            ser.reset_input_buffer()

            print(f"TERHUBUNG : {PORT}")
            print("program by Ir. Yohanes Calvinus., ST., MT.")
            print("DATA LOGGER SIAP MEREKAM")
            print()

            return

        except (
            serial.SerialException,
            PermissionError,
            OSError
        ) as error:

            print()
            print(f"Gagal membuka {PORT}")
            print(error)

            print(
                f"Mencoba kembali dalam "
                f"{RECONNECT_DELAY} detik..."
            )

            time.sleep(RECONNECT_DELAY)


# ============================================================
# FUNGSI MEMBACA / VALIDASI DATA WEMOS
# ============================================================

def parse_sensor(line):

    # Data dari Wemos:
    #
    # Sample,Time_s,BH1750_Lux,LDR_ADC
    #
    # Contoh:
    # 25,25.1,140.8,340

    parts = line.split(",")

    # Harus ada 4 kolom
    if len(parts) != 4:
        return None

    # Abaikan header Arduino
    if parts[0].strip() == "Sample":
        return None

    try:

        # Kita hanya membutuhkan:
        # BH1750 = kolom 3
        # LDR     = kolom 4

        lux = float(parts[2])
        ldr = int(parts[3])

    except ValueError:

        # Abaikan data rusak / boot message
        return None


    # ========================================================
    # VALIDASI DATA
    # ========================================================

    # BH1750 tidak boleh negatif
    if lux < 0:
        return None

    # ADC ESP8266
    if not 0 <= ldr <= 1023:
        return None


    return lux, ldr


# ============================================================
# TAMPILAN AWAL
# ============================================================

print()
print("=" * 60)
print("             BH1750 + LDR DATA LOGGER")
print("=" * 60)

print(f"Port       : {PORT}")
print(f"Baud       : {BAUD}")
print(f"Interval   : {INTERVAL:.1f} detik")
print(f"File CSV   : {filename}")

print()
print("CTRL+C = STOP PENGUKURAN")
print()


# ============================================================
# PROGRAM UTAMA
# ============================================================

try:

    # ========================================================
    # BUKA FILE CSV
    # ========================================================

    with open(
        filename,
        "w",
        newline="",
        encoding="utf-8"
    ) as file:

        writer = csv.writer(file)


        # ====================================================
        # HEADER CSV
        # ====================================================

        writer.writerow([
            "Timestamp",
            "BH1750_Lux",
            "LDR_ADC"
        ])

        # Langsung tulis header ke disk
        file.flush()


        # ====================================================
        # HUBUNGKAN SERIAL
        # ====================================================

        connect_serial()


        # Agar sampel pertama langsung boleh disimpan
        last_save_time = (
            time.monotonic() - INTERVAL
        )


        # ====================================================
        # LOOP LOGGER
        # ====================================================

        while True:

            try:

                # ============================================
                # BACA SERIAL
                # ============================================

                raw = ser.readline()

                # Tidak ada data
                if not raw:
                    continue


                # ============================================
                # DECODE
                # ============================================

                line = raw.decode(
                    "utf-8",
                    errors="ignore"
                ).strip()


                # ============================================
                # VALIDASI
                # ============================================

                sensor = parse_sensor(line)

                if sensor is None:
                    continue


                lux, ldr = sensor


                # ============================================
                # KONTROL INTERVAL PC
                # ============================================

                now_mono = time.monotonic()

                if (
                    now_mono - last_save_time
                    < INTERVAL
                ):

                    # Jika data datang terlalu cepat,
                    # jangan simpan sebagai record baru

                    continue


                # ============================================
                # TIMESTAMP KOMPUTER
                # ============================================

                now = datetime.now()

                timestamp = now.strftime(
                    "%Y-%m-%d %H:%M:%S"
                )


                # ============================================
                # SIMPAN KE CSV
                # ============================================

                writer.writerow([
                    timestamp,
                    round(lux, 1),
                    ldr
                ])


                # Pastikan data langsung tersimpan
                file.flush()


                # Update waktu penyimpanan terakhir
                last_save_time = now_mono


                # ============================================
                # TAMPILKAN KE CMD
                # ============================================

                print(
                    f"{timestamp} | "
                    f"BH1750: {lux:8.1f} lux | "
                    f"LDR: {ldr:4d}"
                )


            # =================================================
            # JIKA SERIAL / USB TERPUTUS
            # =================================================

            except (
                serial.SerialException,
                PermissionError,
                OSError
            ) as error:

                print()
                print("=" * 60)
                print("KONEKSI SERIAL TERPUTUS")
                print("=" * 60)

                print(error)

                # Tutup port lama
                try:

                    if ser is not None:
                        ser.close()

                except:
                    pass


                print()
                print("Menunggu Wemos terhubung kembali...")


                # =================================================
                # RECONNECT
                # =================================================

                connect_serial()


                # Reset timer sampling setelah reconnect
                last_save_time = (
                    time.monotonic() - INTERVAL
                )


# ============================================================
# CTRL+C
# ============================================================

except KeyboardInterrupt:

    print()
    print()
    print("=" * 60)
    print("              PENGUKURAN SELESAI")
    print("=" * 60)


# ============================================================
# SELALU DIJALANKAN SAAT PROGRAM SELESAI
# ============================================================

finally:

    # ========================================================
    # TUTUP SERIAL
    # ========================================================

    try:

        if ser is not None:

            if ser.is_open:
                ser.close()

    except:
        pass


    print()
    print(f"Serial port {PORT} sudah dilepas.")
    print()
    print("Data tersimpan pada:")
    print(filename)

    print()
    print("=" * 60)
    print(
        f"{PORT} RELEASED - "
        "APLIKASI SERIAL MONITOR LAINNYA BISA DIGUNAKAN"
    )
    print("=" * 60)