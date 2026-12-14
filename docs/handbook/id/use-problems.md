# Mengatasi masalah

Cari bagian yang tidak bekerja, lalu telusuri tabelnya. Kalau tabel tidak membantu, baca [log serial](#membaca-log-serial).

Pesan dari halaman web berbahasa Inggris. Artinya ditulis dalam kurung.

## Memasang perangkat lunak

Di jalur A, lepas kabel 5 V dari J2 sebelum mencolokkan kabel USB, baik untuk memasang perangkat lunak maupun untuk membaca log serial.

| Masalah | Yang harus dilakukan |
|---|---|
| Tidak ada port serial | pakai kabel USB yang bisa mengirim data. Pasang driver untuk chip USB papan |
| Halaman tidak bisa tersambung saat memasang | tahan tombol **BOOT** selagi menyambung, lalu lepas |
| "Flashing needs Web Serial" (perlu Web Serial) | pakai Chrome atau Edge di komputer. Android, Safari dan Firefox tidak bisa |
| Kartu firmware menulis "no firmware files" (tidak ada berkas firmware) | Anda membuka salinan halaman yang dibangun di komputer sendiri. Pakai halaman yang sudah terbit, atau ikuti [catatan halaman web](../../../app/README.md) |
| Proses bangun berhenti dengan exit code 137 | memori komputer habis. Tutup program lain lalu coba lagi |
| Galat bangun `iram0_0_seg overflowed` | jangan menambahkan `LV_ATTRIBUTE_FAST_MEM=IRAM_ATTR`. Bluetooth dan Wi-Fi sudah memakai sebagian besar memori itu |

## Layar

| Masalah | Yang harus dilakukan |
|---|---|
| Layar tetap putih atau acak | di `platformio.ini`, ubah `-DST7796_DRIVER=1` menjadi `-DILI9488_DRIVER=1` |
| Warna terbalik, atau merah dan biru tertukar | aktifkan `-DTFT_INVERSION_ON=1` atau `-DTFT_RGB_ORDER=TFT_BGR` (ada baris yang diberi komentar di `platformio.ini`) |
| Sentuhan tercermin atau terputar | ubah `TOUCH_SWAP_XY`, `TOUCH_INVERT_X` dan `TOUCH_INVERT_Y` di `src/display.cpp` |
| Lampu tidak bereaksi atau warnanya salah | periksa `LED_R`, `LED_G` dan `LED_B` di `src/led.cpp`. Lampu menyala saat pinnya rendah |

Setelah mengubah sesuatu, pasang lagi perangkat lunaknya ([langkah 3](s3-load-software.md)).

## Pairing

| Masalah | Yang harus dilakukan |
|---|---|
| "This browser has no Web Bluetooth" (browser ini tidak punya Web Bluetooth) | pakai Chrome atau Edge. Bukan Safari, Firefox atau browser apa pun di iPhone |
| "Web Bluetooth only works on https:// pages or on localhost" (hanya bekerja di halaman https:// atau di localhost) | buka halaman dengan [salah satu cara ini](s5-pair.md#cara-lain-membuka-halaman) |
| Daftar di Chrome tidak menampilkan alat | layar harus menampilkan kode QR. Di Android nyalakan Bluetooth dan Lokasi dan izinkan Chrome mencari perangkat di sekitar. Dekatkan ponsel |
| "The pairing code is wrong" (kode pairing salah) | kode berganti setiap 5 menit dan setiap alat menyala ulang. Baca yang baru |
| `no "rec-cfg" endpoint` | alat tidak dalam mode pairing, atau menjalankan perangkat lunak lain |
| "connection lost" (sambungan putus) | mulai lagi dari langkah pertama. Sesi yang rusak tidak bisa dilanjutkan |
| Layar pairing tidak pernah muncul | alat sudah diatur. Pakai **Pengaturan**, **Pasangkan ulang** |
| Pairing berjalan di halaman tetapi layar tidak bereaksi | laporkan beserta log serialnya. Bagian ini belum pernah dijalankan pada perangkat keras asli |

## Wi-Fi dan server

| Masalah | Yang harus dilakukan |
|---|---|
| "Gagal masuk Wi-Fi" | kode 201 berarti jaringan tidak ditemukan. Kode lain ditampilkan sebagai kata sandi salah, atau jaringan di luar jangkauan (202 bila router tidak memberi alasan). Hanya 2.4 GHz yang bisa |
| "Server menolak" dengan HTTP 401 atau 403 | server tidak menerima kunci perangkat. Periksa `REC_KEYS` di server, lalu pairing lagi dengan kunci yang benar |
| "Server menolak" tanpa angka HTTP | alat tidak bisa menjangkau server. Pakai alamat komputer yang berisi angka (bukan `localhost`), jaringan yang sama, port yang benar, dan buka port itu di firewall |
| "Plain http:// is not allowed in this build" (di layar: http:// polos tidak diizinkan di build ini) | Anda memasang perangkat lunak `release`. Pakai alamat `https://`, atau pasang perangkat lunak standar |
| Sertifikat server ditolak | alat hanya percaya sertifikat dari otoritas publik, bukan yang Anda buat sendiri |
| Jam menampilkan `--:--` dan Tren kosong | alat belum tahu waktu. Waktu didapat dari server atau internet setelah online |

## Meter

| Masalah | Yang harus dilakukan |
|---|---|
| **Meter tidak merespons** (PZEM) | periksa kabel dan pembagi tegangan, pin `METER_RX` dan `METER_TX` di `src/meter.cpp`, serta apakah PZEM mendapat listrik PLN dan 5 V. Pasang perangkat lunak `sim` untuk memastikan bagian lainnya bekerja, lalu pasang lagi perangkat lunak meter asli |
| **Meter tidak merespons** (RS-485) | cocokkan alamat, baud rate, parity dan stop bit dengan meter. Tukar `A` dan `B`. Periksa level tegangan modul. Periksa pinnya |
| Angka tampil tetapi salah | bandingkan dengan tampilan meter. Periksa pengaturan rasio CT atau VT (cara meter menskalakan arus dan tegangan besar). Lihat [seberapa bisa dipercaya tiap meter](ref-meters.md) |
| Baris reset tidak ada | hanya PZEM yang punya |

## Data offline dan server

| Masalah | Yang harus dilakukan |
|---|---|
| Angka menunggu tetap di atas 0 padahal online | server menolak atau tidak menjawab. Periksa log server. Dengan `401` atau `403` semuanya disimpan. Dengan `400` kelompok itu dibuang |
| Dasbor menampilkan titik dua kali | server tidak mengabaikan `id` dan `ts` yang berulang |
| Data tidak punya waktu | data ditahan sampai alat tahu waktu |

## Halaman pairing

| Masalah | Yang harus dilakukan |
|---|---|
| Alamat server kosong di halaman yang sudah terbit | ketik sendiri. Alamat hanya terisi otomatis bila halaman berasal dari server uji |
| **Find my device** (cari perangkat saya) berwarna abu-abu | browser tidak punya Web Bluetooth, atau halamannya tidak aman |

## Membaca log serial

```bash
pio device monitor
```

Kecepatannya 115200 baud dan menampilkan apa yang sedang dilakukan alat.

| Baris yang diawali | Tentang |
|---|---|
| `[prov]` | pairing |
| `[net]` | Wi-Fi, server dan data tersimpan, misalnya `[net] hello -> 200`, `[net] clock set, ...`, `[net] server rejected ... dropped` |
| `[meter]` | meter |

Saat melaporkan masalah, kirim log sejak alat dinyalakan.
