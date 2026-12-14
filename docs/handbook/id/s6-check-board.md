# Langkah 6: Periksa papan baru

Hanya untuk jalur A. Lakukan sebelum papan menyentuh layar atau meter Anda.

> Papan ini belum pernah dibuat atau diuji. Lewat pemeriksaan inilah Anda tahu apakah papan Anda bekerja.

## Yang Anda perlukan

- Papan antarmuka yang baru.
- Catu daya meja yang diatur ke 24 V, dengan pembatas arus.
- Multimeter.
- Tidak ada yang lain tersambung: tanpa layar, tanpa meter.

**Test point** (TP, titik uji) adalah lingkaran logam kecil di papan dengan nama tercetak di sebelahnya. Anda menyentuhnya dengan ujung probe multimeter.

## Lakukan ini

### Lihat papannya dulu

1. Bandingkan papan dengan gambar. Arah setiap chip dan dioda harus sama dengan [gambar perakitan](s2-order-board.md#periksa-arah-komponen).
2. Cari gumpalan timah yang menyatukan dua kaki bersebelahan.

<img src="../../../hardware/rec-modbus/img/3d-top.png" width="520" alt="Gambar 3D papan dilihat dari atas">

### Nyalakan

1. Atur catu daya ke 24 V dan batas arus ke 200 mA. Keluarannya tetap mati.
2. Sambungkan plus catu daya ke `+24V` pada terminal J1.
3. Sambungkan minus catu daya ke `0V` pada terminal J1.
4. Nyalakan keluarannya.

### Ukur

Atur multimeter ke tegangan DC, kecuali tabel menyebut lain. Tempelkan probe hitam pada titik yang disebut kedua.

| Pemeriksaan | Seharusnya |
|---|---|
| Lampu **PWR** hijau | menyala, dan arus catu daya jauh di bawah batas |
| TP `5V` ke TP `GND` | 4.8 sampai 5.1 V |
| TP `3V3` ke TP `GND` | 3.2 sampai 3.4 V |
| TP `VISO` ke TP `ISOG` | sekitar 3.3 V |

Yang terakhir adalah catu daya terpisah untuk sisi meter.

### Periksa bahwa kedua sisi terpisah

1. Matikan catu daya.
2. Atur multimeter ke resistansi (Ω).
3. Ukur antara TP `GND` dan TP `ISOG`.

Multimeter harus menunjukkan **rangkaian terbuka** (biasanya `OL` atau `1`). Artinya tidak ada kabel yang menyatukan sisi layar dan sisi meter.

### Periksa jalur meter

1. Geser saklar `SW1` ke **ON**.
2. Nyalakan catu daya.
3. Ukur antara TP `A` dan TP `B`, probe hitam di `B`.

Hasilnya sekitar +0.4 V.

## Yang akan Anda lihat

- Semua nilai pada tabel sesuai, tidak ada hubungan antara `GND` dan `ISOG`, dan sekitar +0.4 V antara `A` dan `B`.

## Kalau tidak sesuai

Matikan catu daya. Jangan sambungkan layar.

| Masalah | Yang diperiksa |
|---|---|
| Catu daya mencapai batas arus | hubung singkat: komponen terbalik, atau timah menyatukan dua kaki |
| Lampu PWR tidak menyala | plus dan minus di J1 tidak terbalik, dan keluaran catu daya menyala |
| Ada tegangan yang hilang atau salah | komponen di dekat titik uji itu. Tanya orang yang mengerti elektronika kalau tidak ketemu |
| `GND` dan `ISOG` tersambung | timah atau kotoran melintasi celah di papan. Papan tidak boleh dipakai dalam keadaan ini |

## Selanjutnya

[Langkah 7: Sambungkan meter](s7-connect-meter.md).
