# Pemakaian sehari-hari

Apa yang Anda lihat setelah alat jadi dan sudah di-pairing, dan cara merawatnya.

Setelah pairing, alat menampilkan layar **Langsung** dan mengirim data setiap 5 detik, atau sesuai jeda yang Anda pilih.

## Layar-layarnya

<table><tr>
<td><img src="../../screens/id-m1-live.png" width="170" alt="Layar Langsung"><br><b>Langsung</b></td>
<td><img src="../../screens/id-m2-trend-today.png" width="170" alt="Layar Tren"><br><b>Tren</b></td>
<td><img src="../../screens/id-m5-settings.png" width="170" alt="Layar Pengaturan"><br><b>Pengaturan</b></td>
<td><img src="../../screens/id-m6-info.png" width="170" alt="Layar Info perangkat"><br><b>Info perangkat</b></td>
</tr></table>

| Layar | Isinya |
|---|---|
| **Langsung** | daya, tegangan, arus, frekuensi, faktor daya, energi hari ini dan total (kWh), pengukur sampai batas daya Anda, serta tanda untuk Wi-Fi dan server. Peringatan muncul kalau meter bermasalah dan kalau offline |
| **Tren** | energi per jam hari ini, energi per hari selama 7 hari, dan watt per menit selama satu jam terakhir. Perlu jam yang benar, yang didapat alat dari server atau internet |
| **Pengaturan** | kecerahan, bahasa (Inggris atau Indonesia), **Info perangkat**, **Pasangkan ulang** dan **Reset penghitung energi** (hanya PZEM) |
| **Info perangkat** | nama, lokasi, versi perangkat lunak, ID chip, keadaan Wi-Fi dan server, nama dan kecepatan meter, jumlah data yang menunggu, waktu sejak menyala, memori bebas |

Layar meredup, sampai 15 %, setelah 60 detik tanpa sentuhan. Sentuh untuk membangunkannya.

## PIN admin

Kalau Anda memasang PIN saat pairing, seluruh tab **Pengaturan** memintanya. Tiga kali salah mengunci tombol selama 60 detik.

Tidak ada PIN bawaan pabrik. PIN yang lupa tidak bisa dipulihkan. Satu-satunya cara adalah menghapus alat: jalankan `pio run -t erase` lalu pasang lagi perangkat lunaknya, atau pasang dari halaman web dengan **Erase device** dicentang ([langkah 3](s3-load-software.md)). Setelah itu pairing lagi. Upload biasa tidak menghapus PIN. Di jalur A, lepas kabel 5 V dari J2 sebelum mencolokkan kabel USB.

<img src="../../screens/id-m8-pin.png" width="170" alt="Tombol angka PIN">

## Reset penghitung energi (hanya PZEM)

1. Buka **Pengaturan**.
2. Ketuk **Reset penghitung energi**.
3. Konfirmasi.

Ini mengosongkan penghitung milik PZEM sendiri. Angka **Tren** tetap berlanjut dan mengabaikan lompatan kembali ke nol. Meter industri hanya dibaca, jadi baris ini tidak muncul untuk meter tersebut.

## Pairing ulang

Pakai ini untuk memindahkan alat ke jaringan atau server lain, atau untuk mengganti meter.

1. Buka **Pengaturan**.
2. Ketuk **Pasangkan ulang**.
3. Konfirmasi.

Alat menghapus nama dan kata sandi Wi-Fi, alamat server, kunci perangkat, nama lokasi dan PIN. Lalu alat menyala ulang dalam mode pairing. Pengaturan meter tetap ada sampai pairing berikutnya menggantinya.

<img src="../../screens/id-m7-repair.png" width="170" alt="Konfirmasi pairing ulang">

## Lampu status

| Warna | Arti |
|---|---|
| Biru, berkedip pelan | menunggu ponsel |
| Biru, menyala terus | ponsel terhubung |
| Kuning jingga, berdenyut | sedang masuk ke Wi-Fi |
| Hijau | online dan mengirim |
| Kuning jingga, menyala terus | offline: data sedang disimpan |
| Merah, menyala terus | meter tidak menjawab selama 5 detik (peringatan juga muncul) |
| Merah, 3 kali berkedip lalu menyala terus | kesalahan pairing |

## Periksa rutin

- Lampu **hijau** dan tanda **Server** pada layar Langsung dalam keadaan baik.
- Dasbor menampilkan alat sebagai **online**, dengan data berumur beberapa detik.
- **Info perangkat** menunjukkan 0 data menunggu (baris **Data antre**). Angka yang terus di atas nol berarti server tidak menerimanya. Lihat [Saat jaringan putus](use-offline.md).
- Sesekali, bandingkan total energi dengan meternya sendiri.

## Memindahkan, mengubah, memensiunkan

| Kejadian | Yang dilakukan |
|---|---|
| Wi-Fi atau server lain | pairing lagi |
| Kunci baru | tambahkan ke daftar kunci yang diterima server, pairing alat dengannya, lalu hapus kunci lama |
| Perangkat lunak baru | pasang lagi lewat USB ([langkah 3](s3-load-software.md)). Pengaturannya tetap ada. Tidak ada pembaruan lewat Wi-Fi |
| Alat tidak dipakai lagi | hapus isinya (`pio run -t erase`, atau pasang dari halaman web dengan **Erase device** dicentang), supaya kata sandi Wi-Fi dan kuncinya hilang. Keduanya disimpan tanpa enkripsi |

Di jalur A, lepas kabel 5 V dari J2 sebelum mencolokkan kabel USB.
