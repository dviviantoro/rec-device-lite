# Langkah 3: Pasang perangkat lunak ke layar

Perangkat lunak di dalam alat disebut **firmware**. Papan ESP32 baru belum punya, jadi Anda memasangnya satu kali lewat kabel USB. Ini disebut **flashing**.

## Yang Anda perlukan

- Papan ESP32-3248S035.
- Kabel USB yang bisa mengirim data.
- Komputer dengan Chrome atau Edge.

## Lakukan ini

### Pilih cara memasang

| Cara | Pilih kalau |
|---|---|
| **A: dengan PlatformIO** (alat pemrograman gratis) | Anda ingin berlatih dulu dengan meter tiruan. Paling baik untuk rakitan pertama |
| **B: dari halaman web** | meter Anda sudah tersambung, dan Anda tidak ingin memasang alat pemrograman |

Halaman web hanya memasang perangkat lunak untuk meter **asli**. Sebelum meter tersambung, layar menampilkan **Meter tidak merespons**. Itu wajar. Anda tetap bisa mengerjakan langkah 4 dan 5.

> Kedua cara ini belum pernah dicoba pada papan asli. Kalau halaman web gagal, pakai cara A dan catat pesan dari halaman itu.

### Cara A: dengan PlatformIO, memakai meter tiruan

1. Unduh [berkas proyek](https://github.com/dviviantoro/rec-device-lite/archive/refs/heads/main.zip).
2. Ekstrak unduhan itu. Anda mendapat folder bernama `rec-device-lite-main`.
3. Pasang [Visual Studio Code](https://code.visualstudio.com/), editor teks gratis.
4. Di Visual Studio Code, buka **Extensions**.
5. Cari `PlatformIO IDE` lalu pasang. Mulai ulang kalau diminta.
6. Pilih **File**, **Open Folder**, lalu pilih folder `rec-device-lite-main`.
7. Sambungkan papan ke komputer dengan kabel USB.
8. Buka terminal PlatformIO (jendela tempat mengetik perintah): klik ikon PlatformIO, lalu **PlatformIO Core CLI**.
9. Ketik ini lalu tekan Enter:

```bash
pio run -e sim -t upload
```

Pertama kali, banyak alat diunduh dan perlu beberapa menit. Langkah 7 mengganti meter tiruan dengan meter asli Anda.

Untuk melihat laporan dari perangkat lunak di layar, ketik:

```bash
pio device monitor
```

Ini disebut **log serial**. Kecepatannya 115200 baud. Tekan Ctrl+C untuk berhenti.

### Cara B: dari halaman web

1. Di komputer, buka <https://dviviantoro.github.io/rec-device-lite/pair/> dengan Chrome atau Edge.
2. Buka **Fresh ESP32? Install the firmware from this page** (pasang firmware dari halaman ini).
3. Sambungkan papan dengan kabel USB.
4. Tekan **Install firmware** (pasang firmware) dan pilih port serial papan pada daftar.
5. Di jendela yang terbuka, pilih **Install REC energy monitor** (pasang REC energy monitor).
6. Centang **Erase device** (hapus perangkat), lalu tekan **Next** (lanjut). Untuk papan baru, ini yang benar: semua isinya terhapus, termasuk pengaturan tersimpan. Teks di halaman itu menyebut semuanya dihapus, tetapi itu hanya terjadi kalau kotak itu dicentang.
7. Tekan **Install** (pasang) dan tunggu sampai selesai. Papan menyala ulang.

Chrome di Android, Safari dan Firefox tidak bisa melakukan ini.

### Tiga jenis perangkat lunak

| Perintah | Meter | Alamat server yang diawali `http://` |
|---|---|---|
| `pio run -t upload` | asli | diizinkan |
| `pio run -e sim -t upload` | tiruan, sekitar 1200 W | diizinkan |
| `pio run -e release -t upload` | asli | ditolak: hanya `https://` |

Jenis pertama bernama `esp32-3248s035`, dan itulah yang dipasang halaman web. Pakai `release` untuk alat yang benar-benar dipakai, bersama server yang punya sertifikat publik.

Untuk menghapus papan sampai bersih, jalankan ini lalu pasang lagi perangkat lunaknya:

```bash
pio run -t erase
```

Tidak ada pembaruan lewat Wi-Fi. Untuk memperbarui alat, pasang lagi lewat USB. Pengaturannya tetap ada kecuali papan dihapus (`pio run -t erase`, atau **Erase device** dicentang di halaman web).

## Yang akan Anda lihat

Layar menampilkan kode QR, nama seperti `REC-A1B2` dan **kode pairing** 6 digit. Lampu di papan berkedip biru. Di bagian bawah, ketuk **ID** untuk bahasa Indonesia atau **EN** untuk bahasa Inggris. Jangan ketuk **Lanjut offline**: tombol itu meninggalkan layar pairing. Kalau terlanjur, matikan lalu nyalakan lagi papannya.

<img src="../../screens/id-p1-pair.png" width="200" alt="Layar pairing dengan kode QR dan kode 6 digit">

Layar mula-mula berbahasa Inggris. Gambar di atas memperlihatkannya setelah **ID** diketuk.

Log serial menampilkan baris seperti ini di bagian awal:

```output
REC energy monitor 0.1.0
[prov] BLE started, name REC-A1B2, pop 482913, free heap ...
```

## Kalau tidak sesuai

| Masalah | Yang harus dilakukan |
|---|---|
| Tidak ada port serial | Pakai kabel yang bisa mengirim data. Pasang driver untuk chip USB papan |
| Tidak bisa tersambung | Tahan tombol **BOOT** di papan saat menyambung |
| Proses bangun berhenti dengan exit code 137 | Memori komputer habis. Tutup program lain lalu coba lagi |
| Layar tetap putih atau acak | Lihat [Mengatasi masalah](use-problems.md#layar) |
| Warnanya salah | Lihat [Mengatasi masalah](use-problems.md#layar) |

## Selanjutnya

[Langkah 4: Jalankan server](s4-server.md).
