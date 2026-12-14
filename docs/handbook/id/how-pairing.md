# Protokol pairing

Untuk orang yang mengubah cara halaman dan alat berbicara. **Protokol** adalah urutan dan bentuk pesan yang disepakati.

Alat memakai **protocomm** milik Espressif lewat Bluetooth Low Energy (BLE) dengan **security 1** (`protocomm_security1`) dan satu **endpoint** tambahan (kotak surat bernama) yang disebut `rec-cfg`. Halaman pairing (`app/src/protocomm/`) mengerjakan sisi ponsel dalam TypeScript.

## Menemukan alat

| | |
|---|---|
| Nama yang diumumkan | `REC-XXXX` (dua byte terakhir alamat perangkat kerasnya) |
| UUID service | `e1c0ffee-5e1f-4b0a-9c3d-7a1b2c3d4e5f` |
| Endpoint | masing-masing punya karakteristik GATT dengan deskriptor **User Description** (`0x2901`) yang berisi namanya: `prov-session`, `rec-cfg`, dan seterusnya. Halaman mencarinya lewat nama, bukan UUID |
| Teks kode QR | `{"ver":"v1","name":"REC-A1B2","pop":"482913","transport":"ble","svc":"e1c0ffee-..."}` |
| Kode pairing ("pop") | 6 digit acak, baru setiap kali mode setup dimulai dan setiap 5 menit (`PAIR_WINDOW_S`) |

## Security 1, seperti yang dilakukan halaman

1. **Permintaan sesi.** Halaman mengirim kunci publik X25519 ke endpoint `prov-session`, di dalam `SessionData` protobuf (`sec_ver = 1`, sebuah pesan `Session_Command0`).
2. **Jawaban sesi.** Alat mengirim kunci publiknya dan 16 byte acak.
3. **Kunci bersama.** `shared = X25519(client_private, device_public)`. Kalau kode pairing **tidak kosong**, `shared = shared XOR SHA256(pop)`. Dengan kode kosong, Espressif tidak mencampurkan apa pun.
4. **Pemeriksaan.** Halaman mengirim `AES-256-CTR(shared, counter = device random)` yang diterapkan pada kunci publik alat. Alat memeriksanya lalu menjawab dengan hal yang sama pada kunci publik halaman. Kode pairing yang salah gagal di sini.
5. **Pesan terenkripsi.** Setiap pesan sesudahnya pada endpoint mana pun dienkripsi dengan AES-256-CTR memakai **satu keystream berjalan untuk kedua arah**: penghitungnya tidak pernah diulang dan tidak pernah mundur. Pesan yang hilang atau terulang merusak sesi untuk seterusnya. Karena itu halaman mengirim satu panggilan setiap kali dan menganggap pertukaran yang gagal sebagai akhir sesi.

Rincian yang mudah salah (dan memang pernah salah): nomor kolom protobuf `SessionData sec_ver = 2, sec1 = 11` dan `Sec1Payload msg = 1, sc0 = 20, sr0 = 21, sc1 = 22, sr1 = 23`. Blok penghitung dimulai dari 16 byte acak milik alat dan naik sebagai bilangan 128 bit big-endian. Satu blok keystream bisa terpakai sebagian oleh beberapa pesan.

## Endpoint `rec-cfg`

Permintaan dan jawaban berupa teks JSON, dienkripsi seperti di atas. Satu permintaan, satu jawaban.

| `cmd` | Kolom permintaan | Jawaban |
|---|---|---|
| `hello` | `phone` (label untuk layar) | `{"ok":true,"name":"REC-A1B2","fw":"0.1.0","v":1}` |
| `scan` | | `{"ok":true}`, memulai pemindaian Wi-Fi |
| `scan_result` | | `{"done":bool,"nets":[{"ssid","rssi","enc"}]}` (tanyakan lagi sampai `done`) |
| `meters` | | `{"meters":[{"key","name","addr","baud","par"}]}`: profil dari `meter_profiles.cpp` beserta nilai awalnya |
| `set` | `ssid psk key url site limit_w tz_s interval_s lang pin ts meter maddr mbaud mpar` | `{"ok":true}` atau `{"ok":false,"err":"..."}`. Menampung pengaturan; sekitar 1.6 detik kemudian alat masuk sendiri |
| `commit` | | `{"ok":true}`. Hanya berlaku saat keadaannya `online`: simpan pengaturan, lalu menyala ulang |
| `status` | | `{"state","step","err","code","http","ip","rssi"}` untuk ditanyakan halaman |
| `retry` | | `{"ok":true}`, masuk lagi dengan pengaturan yang ditampung |

`state` bernilai `idle`, `joining` (dengan `step` 0 sampai 3: Wi-Fi, alamat, server, kunci), `online` (step 4), `wifi_fail` (`code` adalah alasan dari Wi-Fi) atau `key_fail` (`http` adalah status jawaban server, `0` kalau tidak menjawab).

`set` menolak, dengan teks `err`: nama Wi-Fi, kunci atau alamat yang kosong; nama meter yang tidak dikenal; alamat meter di luar 1 sampai 248, baud rate di luar daftar standar (1200 sampai 115200) atau kode parity di luar 0 sampai 3; PIN yang bukan 6 digit. `ts` adalah jam ponsel dalam detik Unix (detik sejak 1970). Kalau masuk akal, alat mengatur jamnya dari situ, sehingga waktunya sudah benar bahkan sebelum server menjawab.

Tidak ada perintah `done`. Dalam keadaan `online`, alat menyimpan ke NVS saat menerima `commit` (tombol **Save and finish** di halaman), atau sendiri setelah 10 detik, lalu menyala ulang ke mode RUN 3 detik kemudian. Mengetuk **Buka dasbor** di layar melakukan keduanya sekaligus. Bluetooth mati setelah menyala ulang, jadi halaman melihat sambungan putus. Itu memang diharapkan.

## Pemeriksaan server saat pairing

Setelah Wi-Fi tersambung, alat mengirim `POST {url}/hello` yang sama dengan yang dipakai pengirim. `401` atau `403` menjadi keadaan "server menolak" dengan angka itu. Tidak ada jawaban menjadi keadaan yang sama tanpa angka.

## Mengubah protokol

Jaga kedua ujungnya tetap sama: `src/prov.cpp`, `app/src/rec/client.ts` dan `app/src/rec/validate.ts` (yang menyalin batas-batas milik alat). `app/test/sec1.interop.test.ts` dan `app/test/flow.test.ts` gagal kalau halaman diubah dengan cara yang merusaknya.

> Kedua uji itu tidak berjalan terhadap firmware asli. Pairing asli yang pertama adalah ujian sebenarnya.
