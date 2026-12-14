# Langkah 7: Sambungkan meter

Sekarang Anda menyatukan semua bagian. Matikan semuanya sebelum menyentuh kabel.

> **Listrik PLN bisa membunuh.** Jangan membuka atau menyentuh terminal listrik PLN pada meter. Meter yang terpasang dikerjakan oleh orang yang berkompeten: Anda hanya menyambung kabel datanya yang bertegangan rendah.

> **Jangan pernah memberi daya layar dari USB dan dari J2 secara bersamaan.** Sebelum mencolokkan kabel USB, lepas kabel 5 V dari J2.

> Papan memisahkan sisi layar dan sisi meter. Ini melindungi elektronik dari beda tegangan dan gangguan. Ini bukan pelindung keselamatan terhadap listrik PLN.

> Pin pada konektor layar belum dicek pada papan asli. Ikuti nama yang tercetak di papan layar Anda, bukan urutan posisi atau warna kabel. Ukur dulu sebelum menyambung.

## Yang Anda perlukan

- Layar yang sudah di-pairing ([langkah 5](s5-pair.md)).
- Jalur A: papan antarmuka yang sudah diperiksa ([langkah 6](s6-check-board.md)), catu daya 24 V, meter, kabel twisted pair dan empat kabel pendek.
- Jalur B: sensor PZEM, dua resistor (10 k dan 20 k) dan kabel.
- Obeng kecil.

## Lakukan ini

### Pertama, kalau Anda tadi memakai meter tiruan

1. Sambungkan layar ke komputer dengan USB, tanpa apa pun yang lain tersambung ke layar.
2. Pasang perangkat lunak meter asli: `pio run -t upload`.
3. Di layar, buka **Pengaturan**, ketuk **Pasangkan ulang**, lalu pairing lagi ([langkah 5](s5-pair.md)). Kali ini pilih meter asli Anda, dengan alamat, baud rate dan format serialnya.
4. Cabut kabel USB dari layar sebelum menyambung kabel apa pun.

### Jalur A: meter industri

> **Listrik PLN bisa membunuh.** Terminal data meter, dan catu daya 24 V Anda, bisa berada di dalam panel yang memiliki bagian bertegangan. Matikan panel sebelum membukanya, atau minta teknisi listrik yang berkompeten. Adaptor colok 24 V membuat Anda tidak perlu memasang kabel listrik PLN.

<img src="../img/wiring-board.svg" width="700" alt="Sambungan antara catu daya 24 V, papan antarmuka, layar dan meter">

Terminal sekrup pada papan:

| Terminal | Pin 1 | Pin 2 | Pin 3 |
|---|---|---|---|
| **J1** catu daya | +24 V | 0 V | |
| **J2** ke layar | 5V | GND | |
| **J3** ke layar | IO22 (layar mengirim) | IO35 (layar menerima) | |
| **J4** ke meter | A (D+) | B (D-) | SG (ground sinyal) |

Dengan kabel USB tercabut, sambungkan layar dengan empat kabel pendek. **P1** dan **P3** adalah nama dua konektor di papan layar.

| Papan antarmuka | Papan layar |
|---|---|
| J2 `5V` | `VIN` pada konektor P1 (pinnya: VIN, TX, RX, GND). Biarkan TX dan RX kosong |
| J2 `GND` | `GND` |
| J3 `IO22` | `IO22` pada konektor P3 (pinnya: GND, IO35, IO22, IO21) |
| J3 `IO35` | `IO35` pada konektor P3 |

Lalu meternya:

1. Sambungkan `A` meter ke J4 `A` dan `B` meter ke J4 `B`. Pakai satu pasang kabel berpilin untuk keduanya.
2. Kalau meter punya ground sinyal (disebut juga common), sambungkan ke J4 `SG`.
3. Geser `SW1` ke **ON** kalau papan berada di ujung kabel. Ini menambahkan resistor **terminasi** yang menghentikan pantulan sinyal di kabel. Dengan satu meter pada kabel panjang, posisinya ON. Di tengah rangkaian banyak alat, biarkan OFF.
4. Pastikan ujung kabel yang lain juga diberi terminasi.
5. Jangan lepas resistor R13 dan R14. Papan memerlukannya untuk mengirim.
6. Cabut kabel USB dari layar. Lalu sambungkan catu daya 24 V ke J1 dan nyalakan. Kalau memakai catu daya meja, atur batas arus ke 1 A.

Tiap pabrik menamai `A` dan `B` secara berbeda. Kalau meter tidak menjawab, tukar kedua kabel itu.

Modul RS-485 jadi sebagai ganti papan: dua pin datanya (sering bernama `RXD` dan `TXD`) disambung ke `IO22` (layar mengirim) dan `IO35` (layar menerima). Pastikan modulnya memakai logika 3.3 V.

### Jalur B: sensor PZEM

> **Listrik PLN bisa membunuh.** PZEM mengukur tegangan listrik PLN, dan sensor arusnya melingkari kabel fasa. Pasang sisi listrik PLN saat listrik mati, di dalam kotak pelindung, dengan sekring, atau minta teknisi listrik yang berkompeten. Ikuti buku manual PZEM. Jangan lakukan uji pertama pada listrik yang hidup: coba dulu meter tiruan.

<img src="../img/wiring-pzem.svg" width="700" alt="Sambungan antara sensor PZEM dan layar, dengan dua resistor pada kabel TX PZEM">

| PZEM | Papan layar |
|---|---|
| `5V` | `VIN` |
| `GND` | `GND` |
| `RX` | `IO22` |
| `TX` | `IO35`, lewat pembagi tegangan |

PZEM mengirim sinyal 5 V, sedangkan layar hanya menerima 3.3 V. **Pembagi tegangan** menurunkannya: 10 k dari `TX` PZEM ke `IO35`, dan 20 k dari `IO35` ke `GND`. Level shifter jadi melakukan hal yang sama.

Sambungkan kabel dengan kabel USB tercabut. Sebelum menyambung `5V` PZEM, colokkan layar ke pengisi daya ponsel dengan keluaran USB dan ukur `VIN` terhadap `GND`: harus sekitar 5 V. Cabut lagi, sambungkan kabelnya, lalu beri daya layar dari pengisi daya itu.

### Bandingkan angka dengan meter

1. Lihat layar **Langsung**.
2. Bandingkan tegangan, arus, daya dan total energi dengan tampilan meternya.
3. Angkanya harus sama. Kalau meter Anda menampilkan nilai yang sudah dikalikan rasio trafo arus (CT), bandingkan dengan dasar yang sama.

Pengaturan meter dipilih di [langkah 5](s5-pair.md). Untuk mengubahnya, pairing lagi.

<img src="../../screens/id-m1-live.png" width="200" alt="Layar Langsung dengan angka dari meter">

### Kalau papan layar Anda memakai pin lain

Perangkat lunak menganggap layar menerima di IO35 dan mengirim di IO22. Ini dugaan terbaik. Untuk mengubahnya, sunting `METER_RX` dan `METER_TX` di `src/meter.cpp`, lalu pasang lagi perangkat lunaknya ([langkah 3](s3-load-software.md)).

## Yang akan Anda lihat

- Layar Langsung menampilkan angka yang sama dengan meter.
- Lampu di papan layar berwarna hijau.
- Jalur A: lampu `TX` dan `RX` di papan antarmuka berkedip kira-kira sekali per detik.

## Kalau tidak sesuai

Setelah 3 detik tanpa jawaban, layar menganggap meter bermasalah dan berhenti menyimpan serta mengirim data. Setelah 5 detik muncul peringatan dan lampu menjadi merah. Dengan perangkat lunak meter asli, layar tidak pernah menampilkan angka karangan atau angka lama.

<img src="../../screens/id-m3-fault.png" width="200" alt="Peringatan meter bermasalah">

| Masalah | Yang harus dilakukan |
|---|---|
| **Meter tidak merespons** (jalur A) | cocokkan alamat, baud rate, parity dan stop bit dengan meter. Tukar `A` dan `B`. Periksa empat kabel ke layar |
| **Meter tidak merespons** (jalur B) | periksa kabel dan pembagi tegangan, serta apakah PZEM mendapat listrik PLN dan 5 V |
| Angkanya salah | bandingkan dengan tampilan meter. Periksa rasio CT. Lihat [seberapa bisa dipercaya tiap meter](ref-meters.md) |
| Angka naik turun di sekitar 1200 W dan tidak sama dengan meter (jalur A: lampu `TX` dan `RX` tetap padam) | layar masih memakai perangkat lunak meter tiruan: pasang perangkat lunak meter asli (`pio run -t upload`) lalu pairing lagi |

Untuk tahu apakah masalahnya di layar atau di meter, pasang perangkat lunak meter tiruan ([langkah 3](s3-load-software.md)). Sesudahnya, pasang lagi perangkat lunak meter asli (`pio run -t upload`).

## Selanjutnya

[Langkah 8: Pasang di kotak dan periksa akhir](s8-mount.md).
