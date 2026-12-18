# Langkah 5: Pairing dengan ponsel

**Pairing** artinya memberi layar kata sandi Wi-Fi, alamat server, kunci dan pengaturan meter. Anda melakukannya dari halaman web di ponsel, lewat **Bluetooth**. Anda tidak perlu mengetik di layarnya.

Halaman webnya berbahasa Inggris. Arti setiap tombol ditulis dalam kurung.

> Pairing antara halaman web dan papan asli belum pernah dicoba. Saat pertama kali, biarkan log serial dari langkah 3 tetap terbuka.

## Yang Anda perlukan

- Layar yang sedang menampilkan layar pairing.
- Alamat server dan kunci perangkat dari [langkah 4](s4-server.md).
- Nama dan kata sandi Wi-Fi Anda.
- Pengaturan meter dari [langkah 1](s1-parts.md).
- Ponsel Android dengan Chrome, Bluetooth menyala. Komputer dengan Bluetooth dan Chrome atau Edge juga bisa.

## Lakukan ini

### Buka halaman pairing

Di ponsel, buka <https://dviviantoro.github.io/rec-device-lite/pair/> dengan Chrome.

### Sambungkan ke layar

1. Baca kode pairing 6 digit di layar.
2. Ketik kode itu di halaman.
3. Ketuk **Find my device** (cari perangkat saya).
4. Pilih `REC-XXXX` pada daftar. `XXXX` adalah nama yang tampil di layar Anda.

Kalau tidak mau mengetik kodenya, tempel teks isi kode QR ke kotak yang sama.

> Layar menulis "Buka app, ketuk Tambah perangkat, pindai kode ini" (dalam bahasa Inggris: "Open the app, tap Add device, scan this code"). Halaman web tidak punya tombol "Add device". Ketik kodenya lalu ketuk **Find my device**.

<img src="../../screens/app-1-connect.png" width="200" alt="Layar sambung pada halaman pairing">

### Pilih Wi-Fi

1. Ketuk **Scan for networks** (cari jaringan).
2. Ketuk jaringan Anda.
3. Ketik kata sandinya.

Hanya jaringan 2.4 GHz yang bisa dipakai.

<img src="../../screens/app-2-wifi.png" width="200" alt="Layar Wi-Fi pada halaman pairing">

### Isi server

1. Ketik **alamat server** (Server address) dari langkah 4. Halaman tidak mengisinya otomatis.
2. Ketik **kunci perangkat** (Device key).
3. Ketik nama lokasi kalau mau, misalnya nama ruangan.
4. Pada **Display language** (bahasa layar), pilih English atau Bahasa Indonesia. Pilihan ini menentukan bahasa di layar.

Pada **Admin PIN, limits and time zone** (PIN admin, batas dan zona waktu) Anda juga bisa mengatur:

| Pengaturan | Arti | Nilai bawaan |
|---|---|---|
| Admin PIN | 6 digit untuk mengunci Pengaturan di layar | tidak ada |
| Power limit | batas atas pengukur daya | 4400 W |
| Upload every | seberapa sering data dikirim | 5 detik |
| Time zone | diambil dari ponsel Anda | zona ponsel Anda |

### Pilih meter

1. Pilih meter Anda pada daftar. Daftar ini berasal dari layarnya sendiri.
2. Atur alamat Modbus, baud rate dan format serial sesuai meter Anda.

Dengan meter tiruan, pilih apa saja: angkanya dibuat-buat. Anda memilih meter asli Anda di [langkah 7](s7-connect-meter.md).

<img src="../../screens/app-3-meter.png" width="200" alt="Layar meter pada halaman pairing">

### Kirim

1. Ketuk **Send to the device** (kirim ke perangkat).
2. Tunggu sampai halaman mencentang setiap tahap: Wi-Fi, alamat, server, kunci. Layar menampilkan **Sudah terhubung**.
3. Ketuk **Save and finish** (simpan dan selesai) di halaman.

Layar menyimpan pengaturan, mematikan Bluetooth dan menyala ulang. Kalau Anda menunggu lebih dari sekitar 10 detik, layar melakukannya sendiri.

<img src="../../screens/app-4-online.png" width="200" alt="Semua tahap tercentang">

Selama proses ini, layar ikut berubah:

<table><tr>
<td><img src="../../screens/id-p2-connected.png" width="150" alt="Layar: ponsel terhubung"><br>Ponsel terhubung</td>
<td><img src="../../screens/id-p3-joining.png" width="150" alt="Layar: menghubungkan"><br>Menghubungkan</td>
<td><img src="../../screens/id-p4-ready.png" width="150" alt="Layar: sudah terhubung"><br><b>Sudah terhubung</b></td>
</tr></table>

### Cara lain membuka halaman

Bluetooth di halaman web hanya bekerja pada halaman aman (`https://`, atau `http://localhost`) di Chrome atau Edge. iPhone tidak bisa.

| Cara | Kapan | Bagaimana |
|---|---|---|
| Halaman di komputer Anda | komputer Anda punya Bluetooth | bangun halaman dan jalankan server (perintah di bawah), buka <http://localhost:8787/app/> |
| Ponsel Android lewat kabel USB | ponsel dan komputer bersama | aktifkan USB debugging, jalankan `adb reverse tcp:8787 tcp:8787`, buka <http://localhost:8787/app/> di Chrome pada ponsel |
| Ponsel lewat Wi-Fi dengan HTTPS | tanpa kabel. Hanya macOS atau Linux. Belum dicoba di ponsel | jalankan `npm run cert` dan `HTTPS=1 npm start` di `server`, buka `https://<computer-ip>:8787/app/`, terima peringatannya |
| Pengaturan Chrome | uji singkat di jaringan yang dipercaya | isi `chrome://flags/#unsafely-treat-insecure-origin-as-secure` dengan alamat server. Ini menurunkan perlindungan browser: kembalikan setelahnya |

Untuk membangun halaman di komputer dan menjalankan server:

```bash
cd app
npm install
npm run build
cd ../server
npm start
```

Di sini `<computer-ip>` adalah alamat komputer Anda, angka dari langkah 4.

### Berlatih tanpa layar

Di halaman pertama, buka **No device at hand? Try a simulated one** (tidak ada perangkat? coba yang tiruan) dan pakai kode `123456`. Semua tahap dijalankan terhadap alat tiruan, termasuk kegagalannya. Ini tidak membuktikan bahwa layar asli Anda bekerja.

## Yang akan Anda lihat

- Halaman menulis **The device is set up** (perangkat sudah diatur).
- Layar menyala ulang dan menampilkan layar **Langsung**. Dengan meter tiruan, layar itu berisi angka.
- Dasbor di komputer menampilkan kartu alat Anda, bertanda online.

Dengan cara B dan meter yang belum tersambung, layar malah menampilkan **Meter tidak merespons**. Kartu di dasbor menulis "hello received, no readings yet" (sudah menyapa, belum ada data) dan tandanya menjadi "quiet" (diam) setelah setengah menit. Itu wajar sampai [langkah 7](s7-connect-meter.md).

<img src="../../screens/id-m1-live.png" width="200" alt="Layar Langsung">

## Kalau tidak sesuai

| Anda melihat | Artinya | Yang harus dilakukan |
|---|---|---|
| Halaman mengatakan kode pairing salah | kode berganti setiap 5 menit dan setiap alat menyala ulang | baca kode baru di layar |
| **Gagal masuk Wi-Fi** | kata sandi salah, jaringan terlalu jauh, atau jaringan 5 GHz. Alasannya bisa tertulis "Kata sandi salah, atau jaringan di luar jangkauan" atau "Jaringan tidak ditemukan" | ketuk **Change Wi-Fi settings** (ubah pengaturan Wi-Fi) dan betulkan |
| **Server menolak** | server menolak kunci, atau tidak menjawab | periksa kunci (`demo-key` untuk server uji), alamat, apakah server berjalan, apakah keduanya di jaringan yang sama, dan firewall |
| Daftar di Chrome tidak menampilkan alat | layar tidak dalam mode pairing, atau Bluetooth atau Lokasi di ponsel mati | pastikan kode QR tampil di layar, dan izinkan Chrome mencari perangkat di sekitar |
| "connection lost" | sambungan Bluetooth putus. Kalau muncul setelah semua tahap tercentang, bisa jadi layar sudah menyimpan sendiri lalu menyala ulang | kalau layar menampilkan **Langsung**, Anda sudah selesai. Kalau tidak, ulangi dari "Sambungkan ke layar" |

<table><tr>
<td><img src="../../screens/id-p5-wifi-fail.png" width="150" alt="Layar: gagal masuk Wi-Fi"><br>Gagal masuk Wi-Fi</td>
<td><img src="../../screens/id-p6-key-fail.png" width="150" alt="Layar: server menolak"><br>Server menolak</td>
<td><img src="../../screens/app-5-failure.png" width="150" alt="Halaman menampilkan kegagalan"><br>Hal yang sama di halaman</td>
</tr></table>

Untuk mengubah pengaturan nanti, buka **Pengaturan**, lalu **Pasangkan ulang** di layar, dan pairing lagi. Lihat [Pemakaian sehari-hari](use-daily.md).

## Selanjutnya

Jalur A: [Langkah 6: Periksa papan baru](s6-check-board.md).

Jalur B: [Langkah 7: Sambungkan meter](s7-connect-meter.md).
