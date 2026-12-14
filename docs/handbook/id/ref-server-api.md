# Antarmuka server

Untuk orang yang menulis server sendiri. Alat hanya memakai dua alamat.

Setiap permintaan membawa `Authorization: Bearer <device key>` dan `Content-Type: application/json`. Alamat dasarnya adalah yang diisikan saat pairing.

## Hello

**`POST {url}/hello`** dengan `{"id":"REC-A1B2","fw":"0.1.0"}`.

- Kalau kuncinya benar, jawab `200` dengan `{"time": 1764200000}`: waktu Unix saat ini dalam detik. Alat mengatur jamnya dari situ.
- Kalau tidak, jawab `401` atau `403`. Alat lalu menampilkan layar "server menolak".

## Data

**`POST {url}/readings`** dengan satu data, atau daftar berisi sampai 40:

```json
{"id":"REC-A1B2","ts":1764200000,"v":229.8,"i":5.431,"p":1203.4,"e_wh":142600,"f":50.0,"pf":0.97,"fw":"0.1.0","rssi":-58}
```

| Kolom | Satuan | Catatan |
|---|---|---|
| `ts` | detik Unix | kapan data diambil |
| `v`, `i`, `p` | V, A, W | tegangan, arus, daya aktif |
| `e_wh` | Wh | penghitung energi total milik meter. Bisa lebih besar dari 32 bit |
| `f`, `pf` | Hz, 0 sampai 1 | frekuensi, faktor daya |
| `rssi` | dBm | sinyal Wi-Fi. `0` untuk data yang disimpan saat offline |

## Aturan yang harus diikuti server Anda

1. Jawab `2xx` hanya bila data sudah tersimpan dengan aman. Alat menghapus data itu begitu Anda menjawab begitu.
2. Abaikan data yang sudah Anda punya (`id` dan `ts` sama). Setelah listrik padam atau jawaban yang hilang, alat bisa mengirim satu kelompok lagi.
3. Jawab `400`, `413` atau `422` hanya untuk data yang tidak akan pernah Anda terima. Alat **membuang** kelompok seperti itu, supaya tidak menghalangi antrean. Untuk hal yang sementara, jawab `5xx`, atau jangan menjawab, dan alat akan mencoba lagi.
4. Dengan `401` atau `403`, alat menyimpan semua data tersimpan dan mencoba lagi. Betulkan kuncinya dan tidak ada yang hilang.

Server uji memeriksa kunci, memeriksa setiap data (satu data yang buruk menolak seluruh kelompok), menyimpan setiap `id` dan `ts` satu kali, dan membatasi satu permintaan sampai 256 KB.

## HTTPS

- Firmware **release** hanya berbicara dengan alamat `https://`, dan hanya dengan server yang sertifikatnya berasal dari otoritas publik (firmware membawa daftar sertifikat Mozilla). **Sertifikat buatan Anda sendiri ditolak.**
- Server uji bisa melayani HTTPS dengan sertifikat buatan Anda sendiri (`npm run cert`, lalu `HTTPS=1 npm start`). Itu untuk membuka **halaman pairing** dari ponsel lewat Wi-Fi, bukan untuk alat. Lihat [cara lain membuka halaman](s5-pair.md#cara-lain-membuka-halaman).
