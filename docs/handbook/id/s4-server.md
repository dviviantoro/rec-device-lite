# Langkah 4: Jalankan server

**Server** adalah program yang menerima data ukur dan menyimpannya. Proyek ini menyertakan server uji kecil yang berjalan di komputer Anda sendiri. Server ini menampilkan **dasbor**, halaman web berisi data terbaru.

> Server uji ini alat untuk mencoba. Tidak ada akun pengguna, siapa pun yang bisa menjangkau portnya bisa melihat dasbor, dan kunci bawaannya diketahui umum. Jangan pasang di internet.

## Yang Anda perlukan

- Komputer yang berada di jaringan Wi-Fi yang sama dengan layar.
- Berkas proyek dari [langkah 3](s3-load-software.md). Kalau Anda memakai cara B, unduh sekarang: [berkas proyek](https://github.com/dviviantoro/rec-device-lite/archive/refs/heads/main.zip). Ekstrak unduhan itu: Anda mendapat folder `rec-device-lite-main`.
- **Node.js** versi 20 atau lebih baru, program gratis untuk menjalankan server.

## Lakukan ini

### Buka terminal di folder proyek

**Terminal** adalah jendela tempat Anda mengetik perintah lalu menekan Enter. Folder proyek adalah `rec-device-lite-main`, folder hasil ekstrak tadi.

| Komputer | Cara membuka terminal di folder itu |
|---|---|
| Windows | buka folder itu di File Explorer, klik kolom alamat, ketik `cmd` lalu tekan Enter |
| macOS | buka aplikasi Terminal, ketik `cd`, satu spasi, seret folder itu ke jendelanya lalu tekan Enter |
| Linux | buka folder itu di pengelola berkas, klik kanan di tempat kosong lalu pilih **Open in Terminal** |
| Visual Studio Code di macOS atau Linux | dengan folder itu terbuka, pilih **Terminal**, lalu **New Terminal** di menu |

### Pasang Node.js

1. Unduh dari [nodejs.org](https://nodejs.org/) lalu pasang.
2. Buka terminal dan ketik:

```bash
node --version
```

Jawabannya harus diawali `v20` atau angka yang lebih besar.

### Jalankan server

Di terminal, di dalam folder proyek, ketik:

```bash
cd server
npm start
```

Hasilnya kira-kira seperti ini:

```output
REC test server on http://localhost:8787   (dashboard: /, web app: /app/)
Device keys accepted: demo-key (default, set REC_KEYS to change)
  server URL for the device: http://192.168.1.20:8787/v1
```

1. Catat alamat di baris terakhir. Angka milik Anda berbeda.
2. Catat **kunci perangkat**, `demo-key`. Itu kata sandi yang dipakai layar untuk server.
3. Kalau komputer bertanya apakah koneksi diizinkan, izinkan. **Firewall** yang memblokir port 8787 membuat layar tidak bisa menjangkau server.
4. Biarkan terminal ini terbuka. Kalau ditutup, server berhenti.

`localhost` berarti "komputer ini". Layar memerlukan alamat yang satunya, yang berisi angka.

### Coba server tanpa layar

Buka terminal kedua di folder proyek dan ketik:

```bash
cd server
npm run sample
```

Perintah ini berpura-pura menjadi alat dan mengirim data setiap 5 detik:

```output
hello ok, server time 1797216743
reading 0: HTTP 200  P=1222 W
reading 1: HTTP 200  P=1275 W
```

Tekan Ctrl+C untuk berhenti.

### Pengaturan yang bisa diubah

| Pengaturan | Nilai bawaan | Arti |
|---|---|---|
| `PORT` | `8787` | port yang didengarkan server |
| `REC_KEYS` | `demo-key` | kunci perangkat yang diterima, dipisah koma, jadi setiap alat bisa punya kunci sendiri |
| `DATA_DIR` | `server/data` | folder untuk `readings.ndjson`, tempat data disimpan |
| `HTTPS=1` | mati | melayani HTTPS dengan sertifikat buatan sendiri. Hanya untuk halaman pairing |

Untuk memakai sebuah pengaturan, tulis di depan perintahnya. Di macOS atau Linux:

```bash
PORT=9000 npm start
```

Di jendela perintah Windows (`cmd`, bukan PowerShell), ketik `set PORT=9000`, tekan Enter, lalu ketik `npm start`. Pengaturan lain bekerja dengan cara yang sama.

Data juga disimpan di `server/data/readings.ndjson` dan dimuat lagi saat server dijalankan berikutnya.

Anda juga bisa membuat server sendiri. Lihat [antarmuka server](ref-server-api.md).

## Yang akan Anda lihat

- Dasbor di <http://localhost:8787/> pada komputer.
- Setelah `npm run sample`, sebuah kartu untuk `REC-TEST` berisi tegangan, arus, daya dan grafik kecil.

## Kalau tidak sesuai

| Masalah | Yang harus dilakukan |
|---|---|
| `node` tidak ditemukan | Tutup terminal lalu buka yang baru. Kalau masih gagal, pasang Node.js lagi |
| Port sudah dipakai | Program lain memakai 8787. Ubah `PORT` ke angka lain dan pakai angka itu di alamat |
| Tidak ada baris "server URL for the device" | Komputer tidak tersambung ke jaringan. Sambungkan ke Wi-Fi lalu jalankan server lagi |
| Dasbor kosong | Belum ada alat yang mengirim data. Itu wajar sebelum langkah 5 |

## Selanjutnya

[Langkah 5: Pairing dengan ponsel](s5-pair.md).
