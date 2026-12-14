# Server dan halaman web

Untuk orang yang mengubah server uji atau halaman pairing.

## Server uji (`server/`)

Node.js biasa tanpa pustaka tambahan. Gunanya untuk mencoba alat dan menunjukkan apa yang harus dilakukan sebuah server. Server untuk pemakaian sungguhan adalah milik Anda sendiri.

| Berkas | Tugasnya |
|---|---|
| `src/server.mjs` | `createServer()`: pengalihan rute, pemeriksaan kunci, batas ukuran (256 KB), menyajikan dasbor dan halaman pairing |
| `src/validate.mjs` | memeriksa setiap kolom data. Satu data yang buruk menolak seluruh kelompok dengan `400` |
| `src/store.mjs` | menyimpan data terbaru tiap alat di memori, menambahkannya ke `data/readings.ndjson`, mengabaikan (`id`, `ts`) yang berulang |
| `src/dashboard.mjs` | halaman dasbor di `/` |
| `scripts/send-sample.mjs` | berpura-pura menjadi alat (`npm run sample`) |
| `scripts/gen-cert.sh` | membuat sertifikat sendiri untuk `HTTPS=1` (`npm run cert`) |
| `test/server.test.mjs` | 11 uji dengan `node --test` |

Alamat yang dijawab: `POST /v1/hello`, `POST /v1/readings`, `GET /` (dasbor), `GET /api/devices`, `GET /api/readings?id=...`, `GET /api/info` (alamat jaringan komputer, yang dipakai halaman pairing untuk menyarankan alamat server), `GET /app/*` (halaman pairing yang sudah dibangun).

Data dengan `ts > 0` disimpan satu kali per (`id`, `ts`), dan pengulangannya **diterima lalu diabaikan**, sehingga alat boleh mengirim lagi dengan aman setelah menyala ulang. Data dengan `ts` 0 selalu disimpan.

> Server uji bisa kehilangan data kalau berhenti di antara menjawab dan menulis ke disk. Server sungguhan harus menulis dulu baru menjawab.

## Halaman pairing (`app/`)

Vite dan TypeScript, tanpa framework. `@noble/curves` untuk X25519, WebCrypto milik browser untuk SHA-256 dan AES, `esp-web-tools` untuk memasang firmware.

```
app/src/
  protocomm/   pb.ts         penyandi dan pembaca protobuf kecil
               ctr.ts        AES-256-CTR dengan keystream yang berlanjut antar pesan
               sec1.ts       jabat tangan security-1
               transport.ts  antarmuka Transport (kirim dan terima pada sebuah endpoint)
               webble.ts     Transport lewat Web Bluetooth (mencari endpoint lewat deskriptor 0x2901)
  rec/         client.ts     RecClient: hello, scan, meters, set, commit, status, retry (satu panggilan setiap kali)
               types.ts      tipe bersama
               validate.ts   batas yang disalin dari firmware
               meters.ts     daftar meter untuk alat tiruan
  mock/        mockDevice.ts alat tiruan yang berbicara dengan protokol yang sama, dengan kasus gagal
  ui/          main.ts       layar dan langkahnya
               flasher.ts    tombol pasang (esp-web-tools)
               dom.ts, style.css
```

**`Transport` adalah titik sambungnya.** `webble.ts` adalah satu-satunya kode yang memerlukan browser ber-Bluetooth. Uji dan alat tiruan memakai transport yang berbicara langsung ke `mockDevice.ts`, sehingga semua langkah bisa diuji tanpa alat. `mockDevice.ts` punya empat kasus: `ok`, `wrong-wifi-password`, `key-rejected`, `wifi-not-found`.

Aturan untuk mengubahnya:

- Perubahan pada pesan berlaku untuk **kedua** sisi: lihat [protokol pairing](how-pairing.md).
- `validate.ts` menyalin batas-batas milik firmware. Ubah keduanya bersamaan.
- Jangan pernah mengirim permintaan kedua sebelum yang pertama dijawab: keystream bersama membuat urutan penting. `RecClient` mengirim satu per satu, dan pertukaran yang gagal mengakhiri sesi.

Uji: `npm --prefix app test` (21 uji: `sec1.interop` melakukan pairing kode halaman dengan alat berbasis OpenSSL, `flow` menjalankan semua langkah terhadap alat tiruan, `firmware` memeriksa daftar berkas flash). `node app/e2e/pairing.e2e.mjs` menjalankan halaman yang sudah dibangun di browser tanpa jendela (33 pemeriksaan). Perlu Playwright terpasang di komputer Anda.

Pemasang membaca `firmware/manifest.json` di sebelah halaman. Pembangunan otomatis membuat berkas-berkas itu dari firmware (bootloader di `0x1000`, tabel partisi di `0x8000`, `boot_app0` di `0xe000`, firmware di `0x10000`) dengan `app/scripts/collect-firmware.mjs`. Halaman yang dibangun di komputer Anda sendiri tidak punya berkas firmware, dan halaman itu mengatakannya.
