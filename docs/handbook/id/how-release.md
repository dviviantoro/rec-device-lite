# Menerbitkan rilis

Untuk pemilik proyek yang ingin perubahannya muncul di internet.

## Yang diterbitkan

GitHub Pages menyajikan satu situs dari branch `main`:

| Alamat | Isinya |
|---|---|
| `/rec-device-lite/` | halaman beranda (`site/`); `/rec-device-lite/id/` adalah versi bahasa Indonesia |
| `/rec-device-lite/pair/` | halaman pairing dan pemasang firmware (`app/`) |
| `/rec-device-lite/pair/firmware/` | empat berkas flash dan `manifest.json` |
| `/rec-device-lite/handbook/` | buku panduan ini |
| `/rec-device-lite/handbook/assets/` | gambar yang dipakai buku panduan |

Workflow `.github/workflows/pages.yml` punya tiga pekerjaan:

1. **firmware**: memasang PlatformIO, menjalankan `make -C tools test`, membangun firmware standar, dan mengumpulkan berkas flash beserta daftarnya.
2. **build**: mengunduh berkas-berkas itu, membangun dan menguji halaman pairing, menguji buku panduan, lalu merakit halaman beranda, halaman pairing, dan buku panduan menjadi satu situs dan memeriksa setiap tautan.
3. **deploy**: menerbitkan hasilnya.

Workflow berjalan saat ada push ke `main` yang mengubah `app/`, `src/`, `data/`, `docs/`, `site/`, gambar papan, `platformio.ini` atau workflow itu sendiri. Anda juga bisa menjalankannya secara manual dari tab **Actions**.

Pengaturan satu kali di GitHub: **Settings**, **Pages**, **Source = GitHub Actions**.

## Firmware yang diterbitkan

Hanya jenis **standar** (`http://` diizinkan). Dengan begitu halaman bisa memasang alat yang bisa dicoba dengan laptop. Untuk produk yang berbicara ke internet, bangun `release` sendiri (`pio run -e release`) dan pasang lewat USB, atau tambahkan daftar berkas kedua.

## Nomor versi

`FW_VERSION` (diatur di `platformio.ini`) tampil di layar **Info perangkat**, dikirim dalam `hello` dan dalam setiap data, serta ditampilkan halaman pairing. Naikkan saat Anda mengubah sesuatu yang bisa dilihat server.

## Merilis perubahan

1. Jalankan `make -C tools test`, `make -C sim run`, dan uji bagian yang Anda ubah.
2. Kalau Anda mengubah `src/`, jalankan `pio run` untuk ketiga jenisnya. Perhatikan persentase flash.
3. Perbarui bab yang menjelaskan perubahan Anda, dan [Apa yang belum diuji](ref-not-tested.md).
4. Commit dan push ke `main`. Workflow menerbitkan dalam sekitar 10 menit, sebagian besar untuk membangun firmware.
5. Buka halaman yang sudah terbit, periksa versinya, dan pasang ke sebuah alat dari situ kalau Anda mengubah firmware.

## Salinan seluruh situs di komputer Anda

```bash
npm --prefix app ci && npm --prefix app run build
npm --prefix docs/handbook ci
node site/build.mjs app/dist site-out
```

Buka `site-out` lewat server web sederhana apa pun (`npx serve site-out`). Halaman beranda ada di paling atas, halaman pairing di `site-out/pair/`, buku panduan di `site-out/handbook/` dengan gambarnya di `site-out/handbook/assets/`. Proses build berhenti dengan daftar kalau ada tautan di halaman mana pun yang mengarah ke tempat yang tidak ada.

## Baik untuk diketahui

- Push yang hanya mengubah server atau README utama tidak menerbitkan apa pun: keduanya bukan bagian dari situs.
- Pekerjaan firmware mengunduh banyak hal (alat ESP32). Cache menyimpannya sampai `platformio.ini` berubah.
- Berkas firmware tidak dirilis di GitHub Releases. Situs selalu memuat `main` yang terbaru.
