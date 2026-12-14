# Gambaran besar

Bab ini untuk orang yang ingin mengubah proyek atau memahami cara kerjanya. Isinya bagian-bagian proyek dan bagaimana semuanya tersambung. Anda tidak memerlukannya untuk merakit alat.

```
                         ┌──────────────────────── ESP32-3248S035 ────────────────────────┐
  meter ──UART/RS-485──► │ task meter ──► MeterReading ──┬──► stats ──► layar LVGL         │
  (PZEM atau Modbus)     │ (tabel profil,                │                                 │
                         │  Modbus RTU)                  └──► task push ──► HTTP POST ─────┼──► server
                         │                                       │                         │
                         │                              OfflineStore (antrean SPIFFS)      │
                         │                                                                 │
  ponsel / browser ─BLE─►│ prov (protocomm sec1 + "rec-cfg") ──► Config (NVS) ──► restart  │
                         └─────────────────────────────────────────────────────────────────┘
```

## Bagian-bagiannya

| Bagian | Folder | Apa itu |
|---|---|---|
| Firmware (perangkat lunak alat) | `src/` | framework Arduino pada ESP32, dibangun dengan PlatformIO. LVGL 8.3 menggambar layar, dengan TFT_eSPI dan ArduinoJson |
| Simulator layar | `sim/` | membangun `src/ui/ui.cpp` untuk komputer, menggambar setiap layar menjadi gambar dan memeriksa bahwa semuanya muat |
| Uji di komputer | `tools/` | uji profil meter dan simpanan offline, dalam C++ biasa |
| Server uji | `server/` | Node, tanpa pustaka tambahan: antarmuka untuk alat, dasbor, dan halaman pairing |
| Halaman pairing | `app/` | Vite dan TypeScript, Web Bluetooth dan Web Serial, serta alat tiruan |
| Buku panduan | `docs/handbook/` | buku ini, diterbitkan bersama halaman pairing |
| Riset | `docs/power-meter-research.md` | peta register dan bukti untuk setiap profil meter |
| Papan sirkuit | `hardware/rec-modbus/` | desain KiCad papan antarmuka |

**Profil meter** adalah satu baris tabel yang menyebutkan di mana setiap nilai berada di dalam sebuah meter. **Task** (tugas) adalah program kecil yang berjalan berdampingan dengan yang lain.

## Dua mode saat menyala

| Mode | Kapan | Yang berjalan |
|---|---|---|
| **SETUP** | belum ada yang tersimpan | pairing Bluetooth, layar P1 sampai P6 |
| **RUN** | pengaturan sudah tersimpan | Wi-Fi, meter, pengirim, layar M1 sampai M8. Memori pengendali Bluetooth dibebaskan saat mulai, sehingga Wi-Fi, TLS dan LVGL mendapat cukup |

Pairing yang berhasil menyimpan pengaturan lalu menyala ulang ke mode RUN. Bluetooth tidak berjalan lagi sampai Anda pairing lagi. Kedua mode tidak pernah berjalan bersamaan. Itu yang membuat memorinya cukup.

## Task

| Task | Core, prioritas, stack | Tugasnya |
|---|---|---|
| `loop` Arduino | core 1 | layar, sentuhan, aksi tombol, data untuk layar, peredupan |
| `meter` | core 1, 2, 6 KB | bertanya ke meter setiap detik, menerjemahkan jawabannya, menyimpan `MeterReading` terbaru dan penghitung waktu gangguan |
| `push` | core 0, 1, 12 KB | mengawasi Wi-Fi, mengirim `hello` ke server, menyusun data, mengirimnya, menjalankan antrean offline, mengatur waktu |
| Task host Bluetooth | (protocomm) | menjalankan penangan `rec-cfg`. Hanya menampung yang diterima. `prov_tick()` pada task utama yang menerapkannya |
| `hello` | 8 KB, berumur pendek | pemeriksaan server saat pairing |

Task-task berbagi data lewat struktur kecil: `g_ui` (yang dibaca layar, lihat `src/ui/model.h`), `g_act` (aksi yang bisa dipanggil layar), `NetStatus` (salinan keadaan jaringan, diambil tanpa kunci) dan `g_cfg` (pengaturan).

## Di mana data disimpan

| Apa | Di mana | Catatan |
|---|---|---|
| Pengaturan | NVS (memori pengaturan kecil milik ESP32), namespace `rec` | `ssid psk key url site psalt phash limit tz intv lang bri ok mtr maddr mbaud mpar`. Kata sandi Wi-Fi dan kunci perangkat **tidak dienkripsi** |
| Antrean offline | SPIFFS (sistem berkas kecil di memori flash), berkas `q<n>.q` dan `q<n>.u` | lihat [antrean offline](how-firmware.md#antrean-offline) |
| Angka tren | NVS, disimpan setiap 5 menit dan pada tengah malam | energi per jam dan per hari. Grafik per menit hanya disimpan di memori kerja |
| Program | satu ruang 3 MB (tata letak `huge_app`), 896 KB SPIFFS | tidak ada pembaruan lewat Wi-Fi: dua salinan program tidak muat |

## Keamanan

- Pairing memakai protocomm **security 1** milik Espressif: pertukaran kunci X25519, dicampur dengan SHA-256 dari kode pairing 6 digit, lalu enkripsi AES-256-CTR. Orang dalam jangkauan Bluetooth **tanpa** kodenya tidak bisa tersambung. Kodenya acak, dan baru setiap kali mode setup dimulai serta setiap 5 menit.
- PIN admin disimpan sebagai `SHA-256(salt + pin)` dengan salt acak, dibandingkan dalam waktu tetap, dan dikunci 60 detik setelah tiga kali salah.
- Kunci perangkat dikirim pada setiap permintaan di header `Authorization`.
- HTTPS memeriksa server terhadap daftar sertifikat Mozilla yang tertanam dalam program. Build `release` menolak `http://`.

> **Tidak dilindungi:** memori NVS dan flash tidak dienkripsi. Siapa pun yang memegang alat dan kabel USB bisa membaca kata sandi Wi-Fi dan kuncinya. Pairing tidak memeriksa apa pun tentang ponsel selain kode di layar.

## Keputusan yang sudah dibuat

Semua ini disepakati dengan pemilik proyek. Ubahlah dengan sengaja, bukan karena tidak sadar.

| Topik | Pilihan | Alasan |
|---|---|---|
| Pengaturan awal | provisioning Bluetooth Espressif dengan satu endpoint tambahan | terdokumentasi baik dan aman. Awalnya diinginkan aplikasi ponsel, lalu diganti halaman web |
| Pengiriman | HTTPS POST berisi JSON | server sederhana, bisa melewati firewall |
| Meter | satu per alat, hanya total (tanpa layar per fasa), hanya dibaca kecuali reset PZEM | layar dan keselamatan tetap sederhana |
| PIN admin | 6 digit, dibuat saat pairing, tanpa PIN bawaan pabrik | |
| Bahasa | Inggris dan Indonesia | |
| Layar | tegak; hanya kWh (tanpa tarif atau biaya) | |
| Antarmuka server | tidak diubah oleh pekerjaan meter: hanya `/hello` dan `/readings` | |
| Tata letak memori | `huge_app` (program 3 MB, tanpa pembaruan lewat Wi-Fi) | dua ruang pembaruan tidak muat |
| Aplikasi pendamping | hanya halaman web (Web Bluetooth). Aplikasi React Native dihentikan pada 2026-12-07 | tidak ada yang perlu dipasang |
| Simpanan offline | sekitar 7 hari: semua data selama 1 jam, lalu satu per 30 detik, yang paling lama dibuang saat penuh | |
