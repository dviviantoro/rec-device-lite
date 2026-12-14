# Langkah 2: Pesan papan sirkuit

Hanya untuk jalur A. Kalau Anda memilih sensor PZEM, lanjut ke [langkah 3](s3-load-software.md).

**Papan antarmuka** berada di antara meter dan layar. Papan ini mengambil 24 V dari panel Anda, memberi layar 5 V, dan menyambungkan dua kabel meter dengan aman. Anda memesannya dalam keadaan sudah terpasang komponen dari **JLCPCB**, pabrik yang membuat papan sirkuit dan menyolder komponennya.

<img src="../../../hardware/rec-modbus/img/3d-angle.png" width="520" alt="Gambar 3D papan antarmuka">

Gambar 3D memakai terminal sekrup yang mirip dan bentuk pengganti untuk sekringnya.

> **Papan ini belum pernah dibuat atau diuji.** Desainnya lulus pemeriksaan KiCad, program untuk menggambar papan. Itu tidak membuktikan bahwa papannya bekerja. Pesan sedikit saja, dan periksa setiap papan di [langkah 6](s6-check-board.md) sebelum dipakai.

## Yang Anda perlukan

- Komputer dengan internet.
- Akun JLCPCB dan cara membayar.
- Tiga berkas ini dari [folder papan](https://github.com/dviviantoro/rec-device-lite/tree/main/hardware/rec-modbus). Klik masing-masing untuk mengunduh:

| Berkas | Apa itu |
|---|---|
| [rec-modbus-gerbers.zip](https://github.com/dviviantoro/rec-device-lite/raw/main/hardware/rec-modbus/fab/rec-modbus-gerbers.zip) | berkas **Gerber**: gambar yang dipakai pabrik untuk membuat papan |
| [rec-modbus-bom-jlcpcb.csv](https://github.com/dviviantoro/rec-device-lite/raw/main/hardware/rec-modbus/fab/rec-modbus-bom-jlcpcb.csv) | **BOM**: daftar komponen |
| [rec-modbus-cpl-jlcpcb.csv](https://github.com/dviviantoro/rec-device-lite/raw/main/hardware/rec-modbus/fab/rec-modbus-cpl-jlcpcb.csv) | **CPL**: letak dan arah setiap komponen |

## Lakukan ini

### Unggah papan

1. Buka jlcpcb.com dan masuk ke akun Anda.
2. Unggah `rec-modbus-gerbers.zip`. Jangan diekstrak.
3. Periksa pengaturannya: 2 lapis, tebal 1.6 mm, tembaga 1 oz. Ukurannya 96 x 64 mm.

Bagian terhalus adalah jalur 0.25 mm, celah 0.2 mm dan lubang 0.3 mm.

### Tambahkan komponen

1. Aktifkan **PCB Assembly** (pabrik menyolder komponennya) untuk sisi atas.
2. Unggah berkas BOM dan berkas CPL.
3. Pastikan semua komponen ditemukan dan stoknya ada.

### Periksa arah komponen

Sebagian komponen hanya bekerja kalau arahnya benar. Lihat setiap komponen ini pada gambar pratinjau dari pabrik dan bandingkan dengan gambar di bawah.

| Komponen | Yang dibandingkan |
|---|---|
| C1, D2, D3, D4, D5, D6 | sisi bertanda plus, atau garisnya |
| U1, U2, U3, U4, D7 | pin 1, ditandai titik atau takik |

<img src="../../../hardware/rec-modbus/img/2d-assembly.png" width="620" alt="Gambar perakitan dengan semua komponen dan namanya">

### Periksa stok lalu pesan

Nomor komponen dicek pada 9 Desember 2026. Yang paling mungkin habis adalah U4, isolatornya (sekitar 8 USD pada tanggal itu).

J1 sampai J4 adalah terminal sekrup yang kakinya menembus papan. Minta pabrik menyoldernya. Kalau Anda ingin menyolder sendiri, hapus barisnya dari kedua berkas CSV.

Pesan jumlah papan paling sedikit yang ditawarkan pabrik.

Sambil papan dikirim, kerjakan langkah 3, 4 dan 5. Ketiganya hanya memerlukan layar, komputer dan ponsel Anda.

## Yang akan Anda lihat

- Pesanan yang menunjukkan 2 lapis, 96 x 64 mm dan perakitan di sisi atas.
- Semua komponen cocok, dan arah semua komponen pada pratinjau benar.

## Kalau tidak sesuai

| Masalah | Yang harus dilakukan |
|---|---|
| Situs tidak bisa membaca berkas Gerber | Unduh lagi lewat tautan di atas. Hasil unduhan harus berkas `.zip`, bukan halaman web |
| Ada komponen yang habis | Jangan menggantinya kalau Anda tidak paham fungsinya. Tanya orang yang mengerti elektronika, atau tunggu |
| Ada komponen yang arahnya salah | Jangan konfirmasi pesanan. Tanya bagian bantuan JLCPCB, atau betulkan putaran komponen itu di berkas CPL |

## Selanjutnya

[Langkah 3: Pasang perangkat lunak ke layar](s3-load-software.md).
