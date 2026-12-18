# Langkah 8: Pasang di kotak dan periksa akhir

Anda bisa mencetak kotak atau membelinya. Ada [desain yang bisa dicetak](../../../hardware/enclosure/README.md) untuk papan antarmuka dan layar. **Desain itu belum pernah dicetak.** Aturan berikut berlaku untuk kotak apa pun.

> **Listrik PLN bisa membunuh.** Jalur B: Masukkan PZEM dan terminal listrik PLN-nya ke dalam kotak berisolasi, dengan sekring, supaya tidak ada bagian bertegangan yang bisa tersentuh. Kerjakan hanya saat listrik mati.

## Yang Anda perlukan

- Kotak yang cukup besar untuk papan layar, dengan lubang untuk layarnya.
- Jalur A: ruang untuk papan antarmuka juga, dengan empat sekrup M3 dan empat spacer (ganjal) untuknya.
- Jalur B: kotak berisolasi kedua, atau ruang tertutup, untuk PZEM dan terminal listrik PLN-nya, sekring dengan dudukannya, dan pengisi daya ponsel untuk layar.
- Obeng.

Papan antarmuka berukuran 96 x 64 mm. Keempat lubangnya berjarak 4 mm dari tiap sudut. [Model 3D](../../../hardware/rec-modbus/rec-modbus.step) membantu Anda memeriksa kecocokan sebelum membeli kotak.

Ada juga [papan modular](../../../hardware/rec-modular/README.md) yang disusun dari modul siap pakai, dengan kotak cetaknya sendiri. Papan itu menerima 220 V langsung dan belum pernah dibuat: baca halamannya dulu.

## Lakukan ini

### Masukkan ke kotak

1. Matikan semuanya.
2. Jalur A: pasang papan antarmuka dengan empat sekrup. Pakai spacer, supaya bagian bawahnya tidak menyentuh logam.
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
| Layar atau lampu tetap mati | jalur A: kabel 5 V dan GND, dan catu daya 24 V. Jalur B: pengisi daya dan kabelnya |
| Masalah server atau dasbor | [Mengatasi masalah](use-problems.md#wi-fi-dan-server) |
| Masalah meter | [Langkah 7](s7-connect-meter.md#kalau-tidak-sesuai) |

## Selanjutnya

Alat Anda sudah jadi. Baca [Pemakaian sehari-hari](use-daily.md) untuk merawatnya.
