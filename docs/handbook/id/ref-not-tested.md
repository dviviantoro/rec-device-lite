# Apa yang belum diuji

Baca ini sebelum mempercayakan proyek ini untuk hal yang sungguhan.

> Belum ada bagian proyek ini yang dijalankan pada perangkat keras asli. Firmware-nya berhasil dibangun. Logika yang paling penting diuji di komputer. Penjalanan pertama yang sesungguhnya kemungkinan memerlukan perbaikan kecil.

## Apa yang diuji, dan bagaimana

| Yang diuji | Caranya |
|---|---|
| Setiap layar muat di layar, dalam bahasa Inggris dan Indonesia | program komputer yang menggambar tiap layar dan memeriksa tepinya |
| Tabel register meter, penerjemahan dan perencanaan pembacaan, untuk 11 keluarga meter dan PZEM | 301 pemeriksaan terhadap contoh pesan dari pabrik dan meter tiruan yang ketat |
| Simpanan offline: urutan, penyalaan ulang, listrik padam, memori penuh, jam yang terlambat diatur | 45 pemeriksaan pada sistem berkas tiruan yang diberi gangguan |
| Server uji | 11 uji |
| Halaman pairing, dengan enkripsi Bluetooth dicek terhadap implementasi kedua | 21 uji, dan 33 pemeriksaan di browser tanpa jendela |
| Ketiga jenis pembangunan firmware | `pio run` |

## Belum pernah dijalankan pada perangkat keras asli

| Celah | Yang harus dilakukan |
|---|---|
| **Semua meter**, termasuk PZEM setelah driver-nya ditulis ulang menjadi profil | sambungkan satu dan bandingkan dengan tampilan meternya. Mulai dengan PZEM atau Eastron SDM |
| **Pin RS-485** IO35 (terima) dan IO22 (kirim) | periksa pin mana yang dikeluarkan papan Anda. Ubah `METER_RX` dan `METER_TX` di `src/meter.cpp` |
| **Pairing Bluetooth** antara halaman dan firmware asli | pairing satu kali dengan log serial terbuka. Jabat tangannya diuji terhadap implementasi kedua dari protokol, bukan terhadap alat |
| Firmware harus menautkan `protocomm_ble` | saat ini bisa. Kalau versi Arduino mendatang menghilangkannya, pakai bagian ESP-IDF atau NimBLE dengan tata letak GATT yang sama |
| **Memasang firmware dari halaman web** | coba dengan papan cadangan. Kalau gagal, pakai PlatformIO dan catat pesan dari halaman itu |
| **Web Bluetooth** di browser sungguhan | Chrome di Android, atau Chrome atau Edge dengan adaptor Bluetooth. Browser untuk uji tidak punya Bluetooth |
| **Pin layar, sentuh dan lampu** | disalin dari proyek terkait `washable-node` |
| **Antrean offline pada memori flash asli** | jalankan alat dalam keadaan offline beberapa jam dan amati `queued` dan `storage_pct` (jumlah yang menunggu dan seberapa penuh simpanannya). Keausan setelah berminggu-minggu menulis belum diketahui |
| **Mengirim 21000 data tersimpan** lewat jaringan sungguhan | ukur waktunya satu kali |

## Papan antarmuka

[Papan antarmuka](s2-order-board.md) lulus pemeriksaan aturan listrik dan desain di KiCad dan **belum pernah diproduksi**.

| Celah | Yang harus dilakukan |
|---|---|
| Seluruh rangkaiannya | pesan beberapa dan kerjakan [langkah 6](s6-check-board.md) |
| Arah komponen untuk perakitan | periksa setiap komponen yang punya arah pada pratinjau JLCPCB |
| Tata letak ferrite bead dan bidang ground di sekitar isolator | baca catatan AN-1349 dari Analog Devices. Catatan itu tidak bisa dibuka saat mendesain |
| Pancaran radio, lonjakan, sengatan statis, suhu | belum diuji |
| Kecepatan di atas 38400 baud | belum dicek |

## Papan modular dan kotak cetak

[Papan modular](../../../hardware/rec-modular/README.md) lulus pemeriksaan KiCad yang sama dan **belum pernah diproduksi**. [Kotaknya](../../../hardware/enclosure/README.md) **belum pernah dicetak**.

| Celah | Yang harus dilakukan |
|---|---|
| Keselamatan listrik PLN pada papan modular dan kotaknya | minta orang yang berkompeten memeriksa keduanya sebelum 220 V disambungkan |
| Seluruh rangkaian papan modular | ikuti langkah penyalaan pertama di halamannya |
| Ukuran layar, PZEM dan modul RS-485 | ukur punya Anda, dan cetak tutup kotaknya dulu |
| Panas di dalam kotak tertutup | jalankan dulu dalam keadaan terbuka dan rasakan seberapa hangat catu dayanya |

## Dugaan di dalam profil meter

Belum ada yang dicek pada meter. Nilai yang mustahil ditolak dan muncul sebagai gangguan meter, tetapi dugaan yang salah masih bisa menghasilkan angka salah yang terlihat masuk akal. Bandingkan dengan tampilan meternya.

| Meter | Dugaan |
|---|---|
| Lovato DMED330 | aturan alamat (bergeser satu atau tidak), alamat Modbus dan kecepatan standar |
| Siemens 7KT PAC1600 | tabelnya sama dengan DMED: dugaannya juga sama |
| Siemens PAC3120/3200/4200 | pergeseran alamat tabel, urutan kedua paruh nilai float 32 bit, pengaturan serial standar |
| ABB B23/B24 | urutan kedua paruh nilai 32 bit |
| Carlo Gavazzi EM210 | skala frekuensi (buku manualnya menyebut "Hz") |
| Chint DTSU666 | penskalaan, dan **rasio CT/VT tidak diterapkan**: nilainya seperti yang dilaporkan meter. Hanya peta register `0x2000` yang dicakup |
| Schneider iEM3150 to iEM3355 | kecepatan dan parity standar (atur di meternya), urutan kedua paruh nilai 32 bit |

**Tidak ada profil:** Selec, Socomec, Schneider PM2100/PM5100, Carlo Gavazzi EM24. Tidak ditemukan tabel resminya. Kalau Anda punya buku manualnya, [tambahkan](how-add-meter.md).

Sumbernya ada di [catatan riset](../../power-meter-research.md).

## Tidak direncanakan

- Tidak ada pembaruan lewat Wi-Fi. Hanya ada satu ruang program 3 MB, karena dua tidak muat. Perbarui lewat USB.
- Satu meter per alat, hanya total: tanpa layar per fasa, tanpa tarif, tanpa biaya.
- Meter industri hanya dibaca.
- Layar tegak saja. Hanya bahasa Inggris dan Indonesia.
- iPhone tidak bisa pairing: tidak ada browser di iOS yang punya Web Bluetooth.
- Alat tidak bisa mengubah satu pengaturan saja: untuk mengganti server atau Wi-Fi, Anda pairing lagi.

## Batas keamanan

- Kata sandi Wi-Fi dan kunci perangkat disimpan **tanpa enkripsi**. Siapa pun yang memegang alat dan kabel USB bisa membacanya. Enkripsi flash dan NVS tidak diaktifkan.
- Kode pairing melindungi sambungan Bluetooth, tetapi siapa pun yang bisa melihat layar bisa membacanya. Tidak ada tombol untuk konfirmasi.
- PIN admin hanya melindungi Pengaturan di layar. PIN itu tidak menghentikan orang yang membawa kabel USB.
- Server uji tidak punya akun dan kunci standarnya diketahui umum. Server itu bukan untuk internet.
- Alat tidak menerima sertifikat buatan Anda sendiri.

## Perilaku yang perlu diketahui

- Listrik padam menghilangkan sampai 10 data yang ada di memori (sampai 2 menit data).
- Data dari penyalaan sebelumnya yang tidak pernah mendapat waktu dibuang saat alat menyala ulang lagi.
- Setelah menyala ulang, alat bisa mengirim lagi sampai 255 data, jadi server harus mengabaikan pengulangan.
- Server yang menjawab `400`, `413` atau `422` untuk sebuah kelompok kehilangan kelompok itu.

## Saat Anda menutup sebuah celah

Ujilah, lalu perbarui bab ini dan halaman depan: sebutkan apa yang dicek, kapan, dan dengan apa. Celah yang ternyata kesalahan juga perlu dibuatkan uji.
