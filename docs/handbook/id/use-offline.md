# Saat jaringan putus

Kalau Wi-Fi atau server tidak bisa dijangkau, alat tetap mengukur dan menyimpan setiap data di memorinya sendiri, beserta waktu pengambilannya. Saat sambungan kembali, alat mengirim data tersimpan, yang paling lama lebih dulu, lalu berjalan seperti biasa.

<img src="../../screens/id-m4-offline.png" width="190" alt="Peringatan offline pada layar Langsung">

## Yang Anda lihat

| Di mana | Selama offline |
|---|---|
| Lampu | kuning jingga, menyala terus |
| Layar Langsung | peringatan offline, dan tanda Wi-Fi atau server tampak putus |
| **Info perangkat** | jumlah data yang menunggu bertambah |
| Dasbor | tidak ada data baru. Kartu alat diam |

Saat sambungan kembali, lampu menjadi hijau, jumlahnya turun, dan data yang tadinya belum terkirim muncul di server dengan waktu aslinya.

## Berapa banyak yang disimpan

| | |
|---|---|
| Ruang | 21000 data, sekitar 500 KB dari area data alat sebesar 896 KB |
| Kerincian | semua data untuk satu jam pertama offline (720 pada jeda standar 5 detik), setelah itu satu data setiap 30 detik. Jumlahnya cukup untuk sekitar 7 hari |
| Total | penghitung energi terus bertambah, jadi totalnya tetap tepat. Hanya grafik daya yang jadi kurang rinci |
| Saat penuh | data paling lama dihapus untuk memberi ruang |

Pengiriman tumpukan data berlangsung cepat: sampai 160 data pada setiap jeda, jadi simpanan penuh perlu sekitar 11 menit. Data baru terus masuk sementara alat mengejar.

## Yang masih bisa hilang

> Listrik padam menghilangkan beberapa data terakhir. Data ditulis ke memori per 10 data, atau setelah 2 menit. Listrik padam biasanya juga mematikan meternya.

> Data yang diambil sebelum alat tahu waktu akan ditahan, tidak pernah dikirim dengan waktu yang salah. Saat alat mendapat waktu, data itu diberi waktu sebenarnya lalu dikirim. Kalau listrik padam lagi sebelum itu, datanya hilang. Log serial menyebutkan berapa banyak.

- Gangguan lebih lama dari kira-kira seminggu menghilangkan bagian yang paling lama.
- Kalau server menjawab `400`, `413` atau `422`, alat membuang kelompok data itu, supaya tidak menghalangi yang lain. Server yang baik tidak pernah melakukan ini pada data yang benar.

## Yang harus dilakukan server

Setelah listrik padam atau jawaban yang hilang, alat bisa mengirim satu kelompok untuk kedua kalinya. Server harus menganggap data dengan `id` dan `ts` (waktunya) yang sama sebagai data yang sama dan mengabaikannya. Server uji melakukan ini. Untuk server buatan Anda sendiri, lihat [antarmuka server](ref-server-api.md).

## Coba sendiri

1. Mulai dengan server berjalan dan alat online.
2. Hentikan server, atau matikan router Wi-Fi.
3. Tunggu beberapa menit. Lampu menjadi kuning jingga. Angka pada **Info perangkat** bertambah sekitar 12 per menit pada jeda standar.
4. Jalankan server lagi.
5. Dalam kira-kira satu menit lampu hijau, angkanya 0, dan grafik dasbor tidak berlubang.

> Memori alat yang sebenarnya belum pernah diuji. Uji di komputer mencakup urutan data, penyalaan ulang, listrik padam saat menulis, simpanan penuh, ruang sempit dan jam yang terlambat. Setelah beberapa jam pertama offline, lihat angka pada **Info perangkat**.

Untuk cara kerjanya di dalam, lihat [bab firmware](how-firmware.md#antrean-offline).
