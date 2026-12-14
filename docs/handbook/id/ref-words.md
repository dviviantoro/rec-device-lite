# Daftar istilah

| Istilah | Arti |
|---|---|
| **Baud rate** | seberapa cepat data berjalan di jalur serial, dalam bit per detik |
| **BLE** | Bluetooth Low Energy. Hanya dipakai untuk pairing |
| **BOM** | bill of materials: daftar komponen untuk papan sirkuit |
| **Commit** | pesan terakhir halaman saat pairing, dikirim oleh **Save and finish**: simpan pengaturan sekarang. Alat juga melakukannya sendiri setelah 10 detik online |
| **CPL** | component placement list: di mana setiap komponen diletakkan di papan dan ke arah mana |
| **CT, VT** | trafo arus, trafo tegangan. Rasionya menskalakan angka yang ditampilkan meter |
| **Dasbor** | halaman web milik server yang menampilkan data terbaru |
| **Daya aktif (P)** | daya nyata yang dipakai beban, dalam watt |
| **DC** | arus searah, seperti dari baterai atau catu daya 24 V |
| **Endpoint** | kotak surat bernama untuk pesan, pada protokol pairing atau pada server |
| **ESP Web Tools** | perangkat lunak di balik tombol **Install firmware** (pasang firmware). Memasang lewat Web Serial |
| **Faktor daya berkode kuadran** | faktor daya dari -2 sampai 2, dengan rentangnya menunjukkan apakah beban mendahului atau tertinggal (Schneider iEM3x50) |
| **FC03 / FC04** | kode fungsi Modbus: baca holding register, baca input register |
| **Firewall** | bagian komputer yang memblokir atau mengizinkan koneksi jaringan |
| **Firmware** | perangkat lunak di dalam alat |
| **Flashing** | memasang firmware ke alat |
| **Gerber** | berkas gambar yang dipakai pabrik untuk membuat papan sirkuit |
| **Hello** | permintaan pertama ke server: memeriksa kunci dan mengembalikan waktu |
| **KiCad** | program gratis untuk menggambar papan sirkuit |
| **Kode pairing / pop** | 6 digit yang tampil di alat, diperlukan untuk membuka sambungan Bluetooth ("proof of possession", bukti kepemilikan) |
| **Kunci perangkat** (bearer key) | teks rahasia yang dikirim alat pada setiap permintaan. Server memakainya untuk menerima alat |
| **Level shifter** | modul kecil yang mengubah sinyal dari satu tegangan ke tegangan lain |
| **Listrik PLN** | listrik dari stopkontak atau jaringan. Bisa membunuh |
| **Log serial** | teks yang dikirim alat lewat USB untuk memberi tahu apa yang sedang dikerjakannya |
| **LVGL** | pustaka grafis yang menggambar layar |
| **Modbus RTU** | protokol sederhana untuk meter: alat bertanya, meter menjawab |
| **Node.js** | program gratis yang menjalankan server uji dan membangun halaman web |
| **NVS** | memori pengaturan kecil di dalam ESP32 |
| **Pairing** | memberi alat pengaturan Wi-Fi, server dan meternya lewat Bluetooth |
| **PCB** | printed circuit board, papan sirkuit cetak |
| **Pembagi tegangan** | dua resistor yang menurunkan tegangan |
| **Penghitung energi** | total kWh milik meter (dikirim sebagai Wh). Hanya bertambah, kecuali direset |
| **Penjarangan** | setelah satu jam pertama offline, menyimpan satu data setiap 30 detik |
| **PlatformIO** | alat gratis yang membangun dan memasang firmware |
| **Profil (meter)** | satu baris tabel meter: di mana setiap nilai berada, format dan skalanya |
| **protocomm** | sistem Espressif untuk pengaturan aman lewat Bluetooth atau Wi-Fi |
| **PZEM-004T v3** | modul meter AC murah dengan keluaran serial |
| **Register** | satu kotak data bernomor di dalam meter |
| **RS-485** | sambungan serial dua kabel yang umum pada meter industri |
| **Security 1** | cara protocomm menyepakati kunci, memakai kode pairing |
| **Segmen** | satu berkas berisi sampai 256 data di antrean offline |
| **Server** | program di komputer yang menerima data dan menyimpannya |
| **SPIFFS** | sistem berkas di memori flash yang menyimpan antrean offline |
| **Terisolasi** | tanpa kabel langsung antara dua sisi, sehingga beda tegangan tidak bisa lewat |
| **Terminasi** | resistor di tiap ujung kabel RS-485 yang menghentikan pantulan |
| **Test point** (titik uji) | bidang logam kecil di papan untuk probe multimeter |
| **Tumpukan** (backlog) | data tersimpan di alat yang belum dikirim |
| **Waktu Unix (ts)** | detik sejak 1 Januari 1970. Cap waktu setiap data |
| **Web Bluetooth / Web Serial** | fitur browser yang membuat halaman web bisa memakai Bluetooth atau serial USB. Hanya Chrome dan Edge |
| **`.q` / `.u` segment** | data dengan waktu yang diketahui / data yang menunggu waktu |
