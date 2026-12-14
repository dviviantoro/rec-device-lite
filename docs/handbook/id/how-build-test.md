# Membangun dan menguji

Bab ini berisi daftar program yang Anda perlukan untuk mengubah proyek dan perintah untuk memeriksa perubahan Anda.

## Yang Anda perlukan

| Untuk | Program |
|---|---|
| Firmware | [PlatformIO](https://platformio.org/). Versi platformnya dikunci (`espressif32@6.12.0`), dan pustaka diunduh saat pembangunan pertama |
| Uji di komputer dan simulator layar | compiler C++17 (`c++`) dan `make`. Simulator juga memerlukan pustaka LVGL yang diunduh oleh `pio run` |
| Server, halaman pairing, buku panduan | Node.js 20 atau lebih baru (pembangunan otomatis memakai 22) |

## Semua yang bisa dijalankan

| Apa | Perintah | Yang ditunjukkan |
|---|---|---|
| Firmware, meter asli | `pio run` | berhasil dibangun (memori kerja sekitar 23 %, flash sekitar 72 % dari ruang 3 MB) |
| Firmware, meter tiruan | `pio run -e sim` | sama, untuk bekerja di meja tanpa meter |
| Firmware, hanya https | `pio run -e release` | sama, menolak `http://` |
| Profil meter dan simpanan offline | `make -C tools test` | 301 + 45 pemeriksaan |
| Layar | `make -C sim run` | setiap layar muat di layar dalam kedua bahasa (18 layar, 0 masalah tata letak) |
| Server | `npm --prefix server test` | 11 uji |
| Halaman pairing, uji kecil | `npm --prefix app test` | 21 uji: enkripsi Bluetooth terhadap implementasi kedua, langkah pairing, pemeriksaan masukan, daftar berkas flash |
| Halaman pairing, di browser | `node app/e2e/pairing.e2e.mjs` | 33 pemeriksaan di browser tanpa jendela. Perlu `npm i -D playwright` dan `npx playwright install chromium` |
| Bangun halaman pairing | `npm --prefix app run build` | pemeriksaan tipe dan pengemasan |
| Uji buku panduan | `npm --prefix docs/handbook test` | kalimat keselamatan, nama layar dan kedua bahasa |
| Tautan buku panduan | `npm --prefix docs/handbook run check` | setiap tautan dan tautan judul berfungsi |

Jalankan uji di komputer dan simulator setiap kali mengubah kode yang dicakupnya. Hanya perlu beberapa detik.

## Seberapa berarti uji-uji itu

- `tools/meter_test.cpp` membuat **meter tiruan** dari setiap profil, memakai tata letak register dari pabriknya, dan menolak menjawab register yang tidak tercantum di profil. Uji ini menerjemahkan contoh pesan dari buku manual. Ia membuktikan bahwa kode melakukan apa yang disebut tabel, **bukan** bahwa tabel itu cocok dengan meter asli.
- `tools/offline_test.cpp` menjalankan antrean offline pada sistem berkas tiruan yang bisa gagal menulis atau memutus tulisan di tengah. Ia membuktikan langkah pemulihan, **bukan** perilaku SPIFFS.
- `app/test/sec1.interop.test.ts` melakukan pairing halaman dengan alat tiruan yang ditulis memakai OpenSSL milik Node, mengikuti protokol Espressif. Ia membuktikan halaman cocok dengan **pemahaman kita** tentang protokol itu. Hanya alat asli yang membuktikan bahwa halaman cocok dengan firmware.
- `sim/` hanya memeriksa ukuran dan posisi. Ia tidak memeriksa apakah teks enak dibaca, atau sentuhannya.

## Pembangunan otomatis

`.github/workflows/pages.yml` berjalan saat perubahan pada `app/`, `src/`, `data/`, `docs/`, `platformio.ini` atau workflow itu sendiri di-push. Ia menjalankan uji di komputer, membangun firmware standar, menguji dan membangun halaman pairing serta buku panduan, lalu menerbitkannya. Lihat [Menerbitkan rilis](how-release.md).

## Hal yang pernah salah

| Masalah | Sebab dan perbaikan |
|---|---|
| Proses bangun berhenti dengan exit code 137 | penggabungan program memerlukan banyak memori: tutup program lain |
| `iram0_0_seg overflowed` | jangan menambahkan `LV_ATTRIBUTE_FAST_MEM=IRAM_ATTR`. Bluetooth dan Wi-Fi hanya menyisakan sedikit memori itu |
| Program terlalu besar untuk dua ruang pembaruan (118 % dari satu ruang) | bagian layar yang tidak terpakai dimatikan di `platformio.ini`, `-O2` dipertahankan, dan tata letak `huge_app` dipilih |
| Teks terpotong di layar Tren | label terdiri dari satu baris dengan lebar tetap. Lebarkan kolomnya, lalu jalankan simulator lagi |
