# Buku panduan REC Energy Monitor

Buku ini memandu Anda dari nol sampai punya layar kecil di dinding yang menampilkan hasil ukur meter listrik Anda.

<table><tr>
<td><img src="../../screens/id-m1-live.png" width="200" alt="Layar Langsung"><br>Layar yang akan Anda buat</td>
<td><img src="../../../hardware/rec-modbus/img/3d-angle.png" width="320" alt="Papan antarmuka"><br>Papan sirkuit untuk meter industri</td>
</tr></table>

## Apa yang akan Anda buat

Sebuah papan **ESP32-3248S035** (layar sentuh 3.5") membaca meter listrik, menampilkan angkanya, dan mengirimnya lewat Wi-Fi ke server. Anda mengaturnya dari halaman web di ponsel, lewat Bluetooth, jadi Anda tidak perlu mengetik di layarnya.

```
  listrik PLN ── PZEM-004T v3 ──UART──►  ESP32-3248S035  ──Wi-Fi──►  server Anda
  (atau meter yang sudah ada lewat RS-485 Modbus: Eastron, Carlo Gavazzi, Lovato,
   Siemens, ABB, Chint, Schneider)             ▲
                                     Bluetooth │ hanya untuk pengaturan
                                     ponsel: halaman web pairing
```

> Belum ada bagian proyek ini yang dijalankan pada perangkat keras asli. Perangkat lunaknya bisa dibangun dan diuji di komputer. Papan sirkuitnya belum pernah dibuat. Siapkan diri untuk memperbaiki hal-hal kecil pada rakitan pertama Anda.

## Mulai dari mana

| Anda ingin | Baca |
|---|---|
| Merakit, langkah demi langkah | [Langkah 1: Pilih meter dan siapkan komponen](s1-parts.md), lalu ikuti "Selanjutnya" |
| Memakai atau merawat yang sudah jadi | [Pemakaian sehari-hari](use-daily.md), [Saat jaringan putus](use-offline.md), [Mengatasi masalah](use-problems.md) |
| Mengubah atau mengembangkan proyek | [Gambaran besar](how-overview.md), lalu bab "Cara kerjanya" lainnya. Anda perlu menguasai C++ dan TypeScript |
| Menambah meter Anda | [Menambah meter](how-add-meter.md) |
| Tahu apa yang bisa dipercaya | [Apa yang belum diuji](ref-not-tested.md) |
| Mencari arti kata | [Daftar istilah](ref-words.md) |

Merakit tidak memerlukan pemrograman.

## Delapan langkah

| Langkah | Yang Anda lakukan |
|---|---|
| [1](s1-parts.md) | memilih meter, menyiapkan komponen dan alat |
| [2](s2-order-board.md) | memesan papan sirkuit (hanya meter industri) |
| [3](s3-load-software.md) | memasang perangkat lunak ke layar |
| [4](s4-server.md) | menjalankan server di komputer |
| [5](s5-pair.md) | pairing dengan ponsel |
| [6](s6-check-board.md) | memeriksa papan baru (hanya meter industri) |
| [7](s7-connect-meter.md) | menyambungkan meter |
| [8](s8-mount.md) | memasang di kotak dan periksa akhir |

Anda bisa mengerjakan langkah 3, 4 dan 5 dengan meter tiruan sambil menunggu papan sirkuit datang.

## Dokumen lain

- [README utama](../../../README.md) berisi tabel rujukan: pin, protokol pairing, antarmuka server, pengaturan.
- [Riset meter listrik](../../power-meter-research.md) berisi peta register, bukti untuk setiap profil meter, dan semua dugaan yang masih harus dicek.
- [Halaman pairing](../../../app/README.md) dan [server uji](../../../server/README.md) punya catatan sendiri.

Buku ini ditulis dalam Markdown di `docs/handbook/` dan diterbitkan bersama halaman pairing. `npm --prefix docs/handbook run check` memeriksa bahwa semua tautan di dalamnya berfungsi.
