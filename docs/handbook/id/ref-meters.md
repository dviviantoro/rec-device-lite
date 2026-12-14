# Daftar meter

Meter apa saja yang bisa dibaca alat, dan seberapa bisa dipercaya tiap entrinya. Alat membaca **satu meter**. Anda memilihnya saat pairing.

## Jenis yang mana

| Meter | Sambungan | Pemakaian umum |
|---|---|---|
| **PZEM-004T v3** | disambung langsung ke papan layar (9600 baud) | satu jalur listrik: pilihan murah |
| **Meter industri yang sudah ada** | RS-485 Modbus RTU, lewat papan antarmuka atau modul RS-485 | meter yang sudah terpasang |

Alat hanya **membaca** meter industri. Alat tidak pernah menulis pengaturan atau mereset penghitung di meter itu. Satu-satunya pengecualian adalah perintah "reset energy" (reset energi) milik PZEM, yang Anda jalankan dari layar Pengaturan.

## Meter yang didukung

| Nama di daftar pairing | Alamat | Baud | Format | Yang perlu diketahui |
|---|---|---|---|---|
| PZEM-004T v3 | apa saja (`0xF8`) | 9600 | 8N1 | alamat dan kecepatannya tetap: tidak ada yang perlu diatur |
| Eastron SDM120 | 1 | 2400 | 8N1 | satu fasa |
| Eastron SDM630 | 1 | 9600 | 8N1 | tiga fasa |
| Carlo Gavazzi EM210 | 1 | 9600 | 8N1 | skala frekuensinya dugaan |
| Carlo Gavazzi EM330/EM340 | 1 | 9600 | 8N1 | |
| Lovato DMED330 | 1 | 9600 | 8N1 | aturan alamat dan kecepatan standarnya dugaan |
| Siemens 7KT PAC1600 | 1 | 9600 | 8N1 | tabel registernya sama dengan Lovato DMED |
| Siemens PAC3120/3200/4200 | 126 | 19200 | 8N2 | PAC3200 dan PAC4200 memerlukan modul tambahan RS-485 dari Siemens |
| ABB B23/B24 | 1 | 9600 | 8N1 | urutan kedua paruh nilai 32 bit masih dugaan |
| Chint DTSU666 | 1 | 9600 | 8N1 | hanya mencakup peta register `0x2000`. Rasio CT/VT tidak diterapkan |
| Schneider iEM3150 to iEM3355 | 1 | 19200 | 8E1 | kecepatan standarnya dugaan: atur di meternya |

Daftar di halaman pairing selalu berasal dari alat, jadi selalu cocok dengan perangkat lunak yang ada di dalamnya.

**Tidak didukung:** Selec, Socomec, Schneider PM2100/PM5100, Carlo Gavazzi EM24. Tidak ditemukan tabel register resmi untuk meter-meter itu.

Bukti untuk setiap entri ada di [catatan riset](../../power-meter-research.md). Untuk menambah meter, lihat [Menambah meter](how-add-meter.md).

## Seberapa bisa dipercaya

> Setiap entri disusun dari buku manual pabriknya dan diperiksa dengan uji terhadap contoh pesan dari buku manual itu sendiri. Belum satu pun dijalankan pada meter asli.

Dugaan yang masih tersisa:

- aturan alamat pada tabel Lovato, PAC1600 dan PAC3120/3200/4200 (bergeser satu atau tidak)
- urutan kedua paruh nilai 32 bit untuk ABB, Schneider dan Siemens
- skala frekuensi EM210
- pengaturan serial standar Schneider
- alamat dan kecepatan standar Lovato

Alat menolak angka yang tidak mungkin benar (tegangan di atas 100 kV, frekuensi di atas 1 kHz, faktor daya di atas 1.5) lalu menampilkan **Meter tidak merespons**. Tidak semua dugaan yang salah tertangkap: sebagian masih bisa menghasilkan angka salah yang terlihat masuk akal. Selalu bandingkan dengan tampilan meternya.

## Yang dibaca alat

Enam angka total: **tegangan, arus, daya aktif, frekuensi, faktor daya dan energi total** (dalam watt-jam).

Pada meter tiga fasa, alat menampilkan satu tegangan (rata-rata, atau fasa 1 bila tabelnya tidak punya rata-rata), **jumlah** ketiga arus, dan daya total. Tidak ada layar per fasa. Total energinya milik meter itu sendiri, jadi hanya berubah kalau angka di meter berubah.

## Saat meter berhenti menjawab

Setelah 3 detik tanpa jawaban, alat menganggap meter bermasalah dan berhenti menyimpan serta mengirim data. Setelah 5 detik layar menampilkan peringatan ("Tak ada balasan ...") dan lampu menjadi merah. Alat lanjut sendiri saat meter menjawab lagi. Dengan perangkat lunak meter asli, alat tidak pernah mengirim angka karangan atau angka lama.

Untuk membantu memperbaiki sebuah entri, laporkan model meter, pengaturannya dan apa yang ditampilkan alat.
