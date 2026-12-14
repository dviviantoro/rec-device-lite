# Langkah 1: Pilih meter dan siapkan komponen

Anda akan membuat layar kecil untuk dipasang di dinding. Layar ini membaca meter listrik, menampilkan angkanya, dan mengirimnya lewat Wi-Fi ke sebuah komputer (**server**) yang menyimpannya.

<img src="../../screens/id-m1-live.png" width="190" alt="Layar Langsung dengan daya, tegangan dan energi">

> **Listrik PLN bisa membunuh.** Listrik PLN adalah listrik dari stopkontak atau jaringan. Kerjakan kabel listrik PLN hanya saat listrik mati. Kalau Anda tidak terlatih, minta bantuan teknisi listrik yang berkompeten.

> Alat ini bukan alat ukur bersertifikat. Jangan gunakan angkanya untuk tagihan.

> **Belum ada bagian proyek ini yang dijalankan pada perangkat keras asli.** Perangkat lunaknya bisa dibangun dan lulus uji di komputer. Siapkan diri untuk memperbaiki hal-hal kecil pada rakitan pertama Anda. Lihat [Apa yang belum diuji](ref-not-tested.md).

## Yang Anda perlukan

Hanya halaman ini, dan buku manual meter Anda kalau Anda sudah punya meter.

## Lakukan ini

### Pilih meter Anda

Layar ini bisa membaca satu meter. Ada dua cara.

| | **Jalur A: meter yang sudah ada** | **Jalur B: sensor PZEM** |
|---|---|---|
| Apa itu | meter energi yang sudah terpasang dan punya sambungan **RS-485** | modul sensor kecil dan murah bernama **PZEM-004T v3** |
| Cocok untuk | pabrik, gedung, panel dengan meter yang baik | satu jalur listrik di rumah atau di meja kerja |
| Papan sirkuit tambahan | ya, Anda memesannya di langkah 2 | tidak |
| Anda memasang kabel listrik PLN | tidak: meternya sudah terpasang. Terminal datanya bisa berada di dalam panel yang bertegangan: lihat [langkah 7](s7-connect-meter.md) | ya, sensornya mengukur listrik PLN langsung |
| Langkah yang diikuti | kedelapan langkah | lewati langkah 2 dan 6 |

**RS-485** adalah sepasang kabel yang dipakai alat industri untuk berkomunikasi. Lewat kabel itu meter memakai bahasa **Modbus RTU**: layar bertanya, meter menjawab dengan angka.

1. Cari terminal bertanda `A` dan `B` (atau `D+` dan `D-`, atau `RS485`) pada meter Anda.
2. Pastikan model meter Anda ada di [daftar meter](ref-meters.md).
3. Kalau keduanya benar, ambil jalur A. Kalau Anda tidak punya meter seperti itu, ambil jalur B.

### Catat pengaturan meter Anda (jalur A)

Cari di menu atau buku manual meter. Anda memerlukannya di langkah 5.

| Pengaturan | Apa itu | Contoh |
|---|---|---|
| Alamat Modbus | nomor meter pada kabel | 1 |
| Baud rate | seberapa cepat meter berbicara | 9600 |
| Parity dan stop bit | cara setiap karakter diperiksa | 8N1 |

### Siapkan komponen

| Komponen | Jalur | Catatan |
|---|---|---|
| **Papan ESP32-3248S035** | A dan B | layarnya: ESP32-WROOM, layar 3.5" 320x480 ST7796, sentuh GT911, lampu RGB, flash 4 MB |
| Kabel USB yang bisa mengirim data | A dan B | sebagian kabel hanya untuk mengisi daya dan tidak akan berfungsi |
| Komputer dengan Chrome atau Edge | A dan B | untuk memasang perangkat lunak dan menjalankan server |
| Ponsel Android dengan Chrome | A dan B | untuk mengatur layar. iPhone tidak bisa |
| Jaringan Wi-Fi 2.4 GHz | A dan B | layar tidak bisa masuk ke jaringan 5 GHz |
| [Papan antarmuka](s2-order-board.md) | A | Anda memesannya di langkah 2 |
| Catu daya 24 V DC | A | **DC** berarti arus searah, seperti baterai. Papan menerima 9 sampai 36 V DC. Adaptor colok membuat Anda tidak perlu memasang kabel listrik PLN |
| Kabel twisted pair (berpilin) | A | untuk dua kabel meter `A` dan `B`. Kabel jaringan bisa dipakai |
| Empat kabel pendek | A | dari papan antarmuka ke layar |
| **PZEM-004T v3** | B | dengan trafo arusnya (cincin yang dilewati kabel fasa) |
| Dua resistor, 10 k dan 20 k | B | atau **level shifter** jadi. Gunanya menurunkan sinyal 5 V menjadi 3.3 V |
| Terminal block (terminal sambung), atau solder | B | untuk menyambung kedua resistor dan kabelnya |
| Pengisi daya ponsel dengan keluaran USB | B | memberi daya layar, lalu layar memberi daya PZEM |
| Kabel dengan colokan kecil 4 pin untuk konektor **P1** dan **P3** di layar | A dan B | periksa colokan apa yang dipakai papan Anda, dan apakah kabelnya sudah disertakan |

Sebagai ganti papan antarmuka, Anda bisa memakai modul RS-485 jadi. Pilih yang **terisolasi** (tidak ada kabel langsung antara sisi meter dan sisi layar), **auto-direction** (tidak perlu pin kendali tambahan) dan memakai logika **3.3 V**.

### Siapkan alat

| Alat | Jalur | Untuk apa |
|---|---|---|
| Multimeter | A dan B | mengukur tegangan sebelum menyambung apa pun |
| Obeng minus kecil | A dan B | terminal sekrup |
| Pengupas kabel | A dan B | menyiapkan kabel |
| Catu daya meja dengan pembatas arus | A | memeriksa papan baru dengan aman di langkah 6 |

Pengkabelan meter yang menyentuh listrik PLN perlu alat berisolasi dan kotak pelindung.

## Yang akan Anda lihat

- Semua komponen untuk jalur Anda tersedia di meja.
- Catatan berisi model meter, alamat, baud rate, parity dan stop bit (jalur A).

## Kalau tidak sesuai

| Masalah | Yang harus dilakukan |
|---|---|
| Meter Anda tidak ada di daftar | Pakai jalur B, atau [tambahkan meter Anda](how-add-meter.md) kalau Anda bisa memprogram dan punya tabel register resminya |
| Anda tidak punya ponsel Android | Komputer dengan Bluetooth dan Chrome atau Edge juga bisa mengatur layar |
| Anda ragu soal kabel listrik PLN | Jangan kerjakan. Minta bantuan teknisi listrik yang berkompeten |

## Selanjutnya

Jalur A: [Langkah 2: Pesan papan sirkuit](s2-order-board.md).

Jalur B: [Langkah 3: Pasang perangkat lunak ke layar](s3-load-software.md).
