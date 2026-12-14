# Langkah 8: Pasang di kotak dan periksa akhir

> Belum ada desain kotak untuk proyek ini. Berikut aturan untuk memilih dan memasang kotak sendiri.

## Yang Anda perlukan

- Kotak yang cukup besar untuk papan layar dan papan antarmuka, dengan lubang untuk layarnya.
- Empat sekrup M3 dan empat spacer (ganjal) untuk papan antarmuka.
- Obeng.

Papan antarmuka berukuran 96 x 64 mm. Keempat lubangnya berjarak 4 mm dari tiap sudut. [Model 3D](../../../hardware/rec-modbus/rec-modbus.step) membantu Anda memeriksa kecocokan sebelum membeli kotak.

## Lakukan ini

### Masukkan ke kotak

1. Matikan semuanya.
2. Pasang papan antarmuka dengan empat sekrup. Pakai spacer, supaya bagian bawahnya tidak menyentuh logam.
3. Pasang papan layar sehingga layarnya terlihat dan bisa disentuh.
4. Jauhkan kabel listrik PLN dari kabel tegangan rendah.
5. Tahan setiap kabel di tempat masuk kotak, supaya tidak bisa tertarik lepas dari terminal sekrup.
6. Kencangkan setiap terminal sekrup, lalu tarik pelan tiap kabel.

### Periksa akhir

Nyalakan dan periksa daftar ini:

1. Lampu di papan layar berwarna hijau.
2. Layar **Langsung** menunjukkan tanda **Server** dalam keadaan baik.
3. Dasbor server menampilkan alat sebagai online, dengan data berumur beberapa detik.
4. **Pengaturan**, lalu **Info perangkat**, menunjukkan 0 data menunggu.
5. Tegangan, arus, daya dan energi sama dengan meter.
6. Hentikan server beberapa menit. Lampu menjadi kuning jingga dan jumlah data menunggu bertambah.
7. Jalankan server lagi. Lampu menjadi hijau dan jumlahnya turun kembali ke 0.

Lihat [Saat jaringan putus](use-offline.md) untuk penjelasan poin 6 dan 7.

## Yang akan Anda lihat

- Ketujuh poin lolos.

## Kalau tidak sesuai

| Masalah | Lihat di mana |
|---|---|
| Layar atau lampu tetap mati | kabel 5 V dan GND, dan catu daya 24 V |
| Masalah server atau dasbor | [Mengatasi masalah](use-problems.md#wi-fi-dan-server) |
| Masalah meter | [Langkah 7](s7-connect-meter.md#kalau-tidak-sesuai) |

## Selanjutnya

Alat Anda sudah jadi. Baca [Pemakaian sehari-hari](use-daily.md) untuk merawatnya.
