# Menambah meter

Untuk orang yang bisa mengubah kode C++ dan punya meter yang tidak ada di daftar.

Satu meter adalah satu baris pada tabel profil di `src/meter_profiles.cpp`. Tidak ada berkas firmware lain dan tidak ada kode halaman yang perlu diubah: halaman pairing mendapat daftarnya dari alat (perintah `meters`).

> **Tambahkan hanya meter yang tabel register resminya sudah Anda baca.** Profil yang disusun dari tulisan forum atau dari ingatan menghasilkan angka energi yang salah tetapi terlihat benar. Cantumkan sumbernya di komentar di atas baris itu dan di [catatan riset](../../power-meter-research.md).

## Yang Anda perlukan dari buku manual

1. **Kode fungsi** untuk pengukuran (03 holding, atau 04 input).
2. **Alamat register** untuk masing-masing: tegangan, arus, daya aktif, frekuensi, faktor daya, total energi aktif.
3. **Format data** masing-masing: 16, 32 atau 64 bit, bertanda atau tidak, atau float IEEE.
4. **Skala**: arti satu hitungan (0.1 V, 0.001 A, dan seterusnya).
5. **Urutan word** untuk nilai 32 dan 64 bit: bagian atas dulu, atau bagian bawah dulu.
6. Apakah buku manual menghitung alamat dari **0 atau dari 1**. Itulah `addr_off`.
7. **Nilai awal**: alamat Modbus, baud rate, parity dan stop bit.
8. **Batas**: berapa register yang boleh dibaca dalam satu permintaan, dan apakah meter menerima pembacaan yang melompati celah.
9. Untuk tiga fasa: apakah ada register **rata-rata atau total**, atau hanya satu per fasa.

## Barisnya

```cpp
// Eastron SDM120 (protocol V2.4): FC04, float32 high word first, default 2400 baud.
{"sdm120", "Eastron SDM120", 4, false, 0, 1, 2400, 0, 40, 0, 0, false, false,
 F(0x0000, MF_F32, 1.0), F(0x0006, MF_F32, 1.0), F(0x000C, MF_F32, 1.0), F(0x0046, MF_F32, 1.0), F(0x001E, MF_F32, 1.0),
 F(0x0048, MF_F32, 1000.0)},
```

| Posisi | Kolom | Arti |
|---|---|---|
| 1, 2 | `key`, `name` | `key` tersimpan di alat, jadi **jangan pernah mengganti nama yang sudah dirilis**. `name` tampil di daftar pairing |
| 3 | `fc` | 3 atau 4 |
| 4 | `lo_word_first` | `true` bila bagian bawah datang dulu |
| 5 | `addr_off` | ditambahkan ke setiap alamat register saat mengirim (untuk tabel yang dihitung dari 1, pakai `-1`) |
| 6, 7, 8 | `addr_def`, `baud_def`, `par_def` | nilai awal yang tampil di halaman. `par_def`: 0 8N1, 1 8E1, 2 8O1, 3 8N2 |
| 9 | `max_regs` | jumlah register paling banyak per permintaan yang diterima meter |
| 10 | `merge_gap` | ikut membaca register yang tidak tercantum sebanyak ini untuk menghemat permintaan (0 = hanya yang bersebelahan) |
| 11 | `min_count` | baca paling sedikit sebanyak ini (PZEM minta tepat 10) |
| 12 | `can_reset` | hanya PZEM |
| 13 | `pf_quadrant` | faktor daya dikodekan dari -2 sampai 2, dan 1.2 berarti 0.8 (Schneider iEM3x50) |
| lalu | `v, i, p, f, pf, e_wh` | `F(register, format, scale)` untuk nilai biasa. Untuk jumlah 3 nilai berderet (arus tiga fasa) pakai `S3(register, format, scale)`. Untuk jumlah 2 (dua tarif) tulis lengkap `MbField{register, format, AGG_SUM2, scale}`: tidak ada singkatan `S2` |

Skala pada kolom energi mengubah nilai mentah menjadi **Wh**. Meter yang menghitung kWh dengan 2 desimal memakai `10.0`.

Format: `MF_U16 MF_I16 MF_U32 MF_I32 MF_U64 MF_F32 MF_F64`.

## Ujilah

`tools/meter_test.cpp` membuat **meter tiruan** dari profil: ia menaruh setiap nilai di register yang disebut tabel pabrik, dan **menolak setiap pembacaan register yang tidak dicantumkan profil**.

1. Anda tidak perlu mendaftarkan meternya: uji menelusuri seluruh tabel, memeriksa setiap profil (kode fungsi, alamat, panjang nama, tidak ada nama ganda) dan menjalankan uji meter tiruan padanya. Naikkan jumlah yang diharapkan di `test_profile_table` kalau mau.
2. Kalau buku manual punya contoh pesan, tambahkan uji yang memakainya dan memeriksa angka hasil terjemahannya. Inilah yang membuat uji itu lebih berarti daripada memeriksa dirinya sendiri.
3. Uji setiap hal khusus yang Anda tambahkan (skala baru, aturan tanda, pengodean kuadran).

```bash
make -C tools test
```

Perbarui juga `FIRMWARE_METERS` di `app/src/rec/meters.ts`. Itu salinan yang hanya dipakai **alat tiruan** di halaman pairing. Alat asli melaporkan daftarnya sendiri, jadi tidak ada yang rusak kalau Anda lupa, tetapi **tidak ada uji yang membandingkan keduanya**.

## Setelah itu

1. Jalankan `pio run` untuk memastikan program masih muat (flash terpakai sekitar 72 %).
2. Tambahkan meter ke [daftar meter](ref-meters.md) dan ke catatan riset, **dengan dugaannya ditulis**: urutan word yang diandaikan, aturan alamat yang diandaikan, apa pun yang belum dicek pada meter asli.
3. Sebutkan di pesan commit bahwa meter itu **belum dijalankan pada meter asli**, kecuali memang sudah.

## Hal yang sering salah

| Masalah | Yang harus dilakukan |
|---|---|
| Semua nilai bergeser satu register | banyak buku manual menghitung dari 1: ubah `addr_off` |
| Nilai 32 bit sangat besar atau sangat kecil | tukar urutan word (`lo_word_first`) |
| Nilai meleset sebesar suatu faktor | periksa apakah meter melaporkan nilai sebelum atau sesudah rasio CT |
| Total energi kehilangan ketelitian | float 32 bit tidak tepat di atas 16 juta. Pakai format bilangan bulat atau 64 bit kalau meter menyediakannya |
| Meter perlu ditulisi suatu pengaturan sebelum mengukur | tidak didukung: firmware tidak pernah menulis |
