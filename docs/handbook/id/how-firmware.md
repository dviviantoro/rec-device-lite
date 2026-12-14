# Firmware

Untuk orang yang mengubah perangkat lunak alat. Bab ini menjelaskan berkas mana melakukan apa, cara meter dibaca, dan cara data dikirim serta disimpan.

Semuanya ada di `src/`. Berkas yang tidak menyentuh perangkat keras ditulis dalam C++ biasa, sehingga bisa diuji di komputer.

## Berkas-berkasnya

| Berkas | Tugasnya | Bisa diuji di komputer |
|---|---|---|
| `main.cpp` | `setup()` memilih SETUP atau RUN. `loop()` menjalankan layar, sentuhan, aksi dan peredupan | tidak |
| `app.h`, `config_store.cpp` | struktur `Config`, penyimpanannya, dan PIN admin (SHA-256 dengan salt) | tidak |
| `prov.cpp/.h` | pairing Bluetooth: protocomm security 1, endpoint `rec-cfg`, kode pairing, pengaturan yang menunggu diterapkan | tidak |
| `net.cpp/.h` | Wi-Fi, `hello`, pengiriman, dan sambungan SPIFFS untuk simpanan offline | tidak |
| `offline_store.cpp/.h` | antrean data di memori flash | **ya** (`tools/offline_test.cpp`) |
| `meter.cpp/.h` | task meter: port serial, bertanya, penghitung waktu gangguan | tidak |
| `meter_profiles.cpp/.h` | peta register, pesan Modbus, apa yang dibaca, penerjemahan | **ya** (`tools/meter_test.cpp`) |
| `stats.cpp/.h` | energi per jam, hari dan menit untuk layar Tren | tidak |
| `display.cpp`, `led.cpp` | driver layar dan sentuh, lampu latar, lampu status | tidak |
| `i18n.cpp/.h` | kata-kata bahasa Inggris dan Indonesia | tidak |
| `ui/ui.cpp`, `ui/model.h` | semua layar, tanpa perangkat keras di dalamnya. `model.h` memuat `g_ui` (data masuk) dan `g_act` (aksi keluar) | **ya** (`sim/`) |

## Membaca meter

`meter.cpp` menjalankan sebuah task. Sekali per detik task itu:

1. bertanya kepada `mb_plan()` rentang register mana yang dibutuhkan profil terpilih;
2. membaca tiap rentang dengan permintaan Modbus RTU (fungsi 03 atau 04, disusun oleh `mb_build_read`);
3. memeriksa jawaban dengan `mb_parse_read` (checksum, alamat, fungsi, panjang, kode galat);
4. menyerahkan hasilnya ke `mb_decode()`.

**Register** adalah satu kotak data bernomor di dalam meter. Penerjemah mengalikan tiap nilai mentah dengan `scale` milik kolomnya, menjumlahkan fasa bila profil menyebut `AGG_SUM2` atau `AGG_SUM3`, membetulkan faktor daya yang dikodekan per kuadran, dan **mengembalikan false** untuk nilai yang hilang, bukan angka, atau tidak masuk akal. Kegagalan selama tiga detik dianggap gangguan: pengirim lalu berhenti menyimpan dan mengirim.

PZEM hanyalah satu profil lagi (`pzem`) dengan `min_count = 10`, karena ia hanya menjawab pembacaan tepat 10 register. Ia satu-satunya profil dengan `can_reset`.

Dua aturan:

- **Hanya baca.** Hanya kode fungsi 03 dan 04 yang pernah dikirim. Reset PZEM adalah satu-satunya pengecualian dan punya jalur kode sendiri.
- **Jangan pernah menebak pengaturan serial.** `prov.cpp` menolak nama meter yang tidak dikenal atau baud rate di luar daftar standar. Nilai awal tiap meter berasal dari profilnya.

## Mengirim data

`push_task` di `net.cpp` berjalan di core 0. Setiap putaran:

1. Menjaga Wi-Fi tetap tersambung. Saat sudah punya alamat, memanggil `hello` (jam diatur dari jawabannya dan kunci diperiksa).
2. Saat jam pertama kali benar, memanggil `store.clock_synced()` untuk memberi waktu pada data yang diambil tanpa waktu.
3. Setiap `interval_s`: mengirim tumpukan (sampai 4 kelompok berisi 40, yang paling lama lebih dulu), lalu menyusun data terbaru.
4. Mengirim data terbaru bila meter sehat, server dikenal, jam benar dan tumpukan kosong atau kecil. Kalau tidak, menyimpannya.

Yang terjadi setelah mengirim:

| Jawaban | Yang dilakukan alat |
|---|---|
| `2xx` | data dihapus dari antrean |
| tidak ada jawaban, `401`, `403`, `5xx` | menyimpan semuanya dan mencoba lagi |
| `400`, `413`, `422` untuk kelompok dari **tumpukan** | membuang kelompok itu, menghitungnya dan menulisnya ke log, supaya satu kelompok buruk tidak menghalangi antrean |

## Antrean offline

`OfflineStore` (`offline_store.h`) adalah antrean yang hanya bertambah di satu ujung, tersusun dari **berkas segmen** di SPIFFS. Ia menulis lewat antarmuka berkas kecil (`StoreFs`), sehingga uji bisa memakai memori tiruan.

| Topik | Cara kerjanya |
|---|---|
| Data | 24 byte: waktu, tegangan (0.1 V), arus (mA), daya (0.1 W, bisa negatif), penghitung energi (48 bit, Wh), frekuensi (0.1 Hz), faktor daya (0.01), sinyal Wi-Fi |
| Berkas | `q%08x.q` (waktu diketahui, siap dikirim) dan `q%08x.u` (waktu tidak diketahui: berisi detik sejak menyala, dengan bit teratas diset). Paling banyak 256 data per berkas dan 128 berkas |
| Menulis | `push()` mengumpulkan data di memori kerja. `flush()` menambahkannya ke berkas terbaru saat jumlahnya 10, atau saat `maintain()` melihat 120 s berlalu. Tulisan yang gagal menghapus berkas paling lama satu kali lalu mencoba lagi. Kalau itu juga gagal, data tetap di memori. Kalau memori penuh, data menunggu yang paling lama dibuang dan dihitung |
| Membaca | `peek()` mengembalikan data siap yang paling lama tanpa menghapusnya. `ack(n)` menghapus `n` di antaranya dan menghapus berkas setelah seluruh isinya dikonfirmasi. Posisinya hanya disimpan di memori, jadi setelah menyala ulang sampai 255 data yang sudah dikonfirmasi bisa terkirim lagi. Karena itu server harus mengabaikan pengulangan |
| Memberi ruang | pada 21000 data, atau saat flash bebas turun di bawah 48 KB ditambah satu berkas, berkas paling lama dihapus |
| Jam | `clock_synced(unix_now, uptime_now)` menulis ulang setiap berkas `.u`: membacanya, menambahkan selisih ke setiap waktu, menulis berkas `.t`, mengganti namanya menjadi `.q`, menghapus `.u`. Saat menyala, `.t` dihapus, `.u` yang juga punya `.q` dihapus, dan `.u` dari **penyalaan sebelumnya** dibuang dan dihitung, karena detiknya tidak bisa lagi diubah menjadi waktu sebenarnya |
| Penjarangan | `net.cpp` menyimpan semua data untuk `FULL_RATE_RECORDS` (720) yang pertama, lalu satu per `THIN_MS` (30 s). Aturan ini ada di `net.cpp`, bukan di simpanan |
| Tulisan terputus | data yang terpotong karena listrik padam diabaikan, dan tulisan berikutnya memulai berkas baru |

## Memori dan ukuran

Memori kerja terpakai sekitar 23 % dan flash sekitar 72 % dari ruang 3 MB, jadi ruang untuk bertambah tidak banyak. Sebelum menambah sesuatu, bangun ketiga jenisnya dan periksa angkanya. Memori pengendali Bluetooth dibebaskan saat mulai dalam mode RUN (`esp_bt_controller_mem_release`). Tanpa itu, sambungan aman gagal karena kekurangan memori.

## Pengaturan yang disimpan alat

`Config` (`app.h`) memuat yang diisi oleh pairing: `ssid`, `psk`, `key`, `url`, `site`, `pin_salt`, `pin_hash`, `limit_w` (standar 4400), `tz_s`, `interval_s` (standar 5), `lang`, `brightness`, `meter`, `maddr`, `mbaud`, `mpar`, `configured`.

Batas, yang juga diperiksa oleh halaman: nama Wi-Fi 32 byte, kata sandi 64, kunci 64, alamat 96, lokasi 32, PIN tepat 6 digit.

## Log serial

`[prov]` adalah pairing, `[net]` adalah Wi-Fi, `hello`, pengiriman dan antrean, `[meter]` adalah task meter. Lihat [Mengatasi masalah](use-problems.md#membaca-log-serial).
