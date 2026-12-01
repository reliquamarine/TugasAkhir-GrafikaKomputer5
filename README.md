# Abyss Explorer: Deep Sea River Expedition
**Proyek Akhir Praktikum Grafika Komputer (OpenGL 3D & FreeGLUT - C++)**  
**S-1 Ilmu Komputer - Universitas Sumatera Utara**  
**Dosen Pengampu:** Herriance, S.T., M.Kom.

---

## Tim Pengembang
1. **Frito Radestya S. (241401030)**  
   *Fokus:* Pemodelan 3D Kapal Selam & Peti Harta Karun, Isolasi Matriks Baling-baling, Sistem Pencahayaan Dual (`GL_LIGHT0` & `GL_LIGHT1` Spotlight).
2. **Muhammad Al Farel Azhar (241401009)**  
   *Fokus:* Pemodelan Biota Laut (Kawanan Ikan Patroli, Terumbu Karang, Formasi Batu & Ngarai Sungai), Partikel Gelembung & Arus 3D, Sistem Ketahanan & Navigasi Input.

---

## Fitur Utama & Mekanik Tantangan Eksplorasi

### 1. Eksplorasi Ngarai Sungai Bawah Laut Berkelok (*Winding Underwater River Canyon*)
- **Topografi Alur Sungai Berkelok (*S-Curve Canyon*)**: Dunia permainan dirancang menyerupai sungai ngarai bawah laut yang berkelok-kelok tajam diapit dinding tebing batu tinggi di sisi kiri dan kanan.
- **Eksplorasi Progresif 4 Zona Kedalaman**:
  - `Zona 1: Hulu Sungai Karang` (`0 - 110 m`)
  - `Zona 2: Jeram Ngarai Sempit` (`110 - 260 m`)
  - `Zona 3: Arus Bioluminescent` (`260 - 450 m`)
  - `Zona 4: Palung Sungai Abyssal` (`450 m+`)
- **Streaming Ekosistem Sungai & Aliran Arus**: Terumbu karang, batu tebing, batu rintangan tengah sungai, kawanan ikan patroli, garis aliran arus (*current flow streaks*), dan gelembung 3D terus tergenerasi mulus sepanjang alur sungai sejauh apa pun pemain menjelajah.
- **Jejak Peti Harta Karun Hilir**: Setiap kali peti berhasil diambil, peti harta karun berikutnya muncul lebih jauh di tikungan hilir sungai dengan suar cahaya emas.

### 2. Tantangan Ketahanan Kapal Selam (*Submarine Hull Integrity & Survival*)
- **Bar Ketahanan Kapal Selam (*Dual-Layer Hull Bar*)**: Ditampilkan secara menonjol pada kokpit tengah lengkap dengan ikon perisai, status kondisi (`KONDISI PRIMA`, `WASPADA - LAMBUNG RETAK`, `KRITIS - BAHAYA HANCUR!`), persentase ketahanan, serta efek animasi *trauma bar* saat menerima kerusakan.
- **Sumber Tantangan & Kerusakan**:
  - **Senggolan Ikan Patroli Sungai**: Mengakibatkan kerusakan **`-18%`** pada ketahanan lambung (atau **`-24%`** saat menabrak dalam kecepatan *Turbo Boost*), disertai guncangan kamera (*screen shake*), *vignette* merah, dan turbulensi daya dorong sementara.
  - **Benturan Batu Rintangan Tengah Sungai**: Menabrak formasi batu di dasar alur sungai mengurangi ketahanan **`-14%`** dan memantulkan kapal.
  - **Goresan Dinding Tebing Ngarai**: Menghantam tebing kiri/kanan sungai pada kecepatan tinggi menggores lambung sebesar **`-8%` s/d `-16%`**.
  - **Indikator Kebocoran Kritis**: Saat ketahanan di bawah `35%`, lampu darurat periskop berkedip cepat dan lambung kapal mengeluarkan gelembung kebocoran udara.
- **Mekanik Pemulihan (*Risk vs Reward*)**: Mengambil **Peti Harta Karun Emas** memberikan skor sekaligus memperbaiki ketahanan lambung sebesar **`+12%`**.
- **Layar *Game Over* (`KAPAL SELAM RUSAK`)**: Jika ketahanan mencapai `0%`, ekspedisi terhenti dan menampilkan laporan pencapaian (total peti, jarak sungai dijelajahi, zona tercapai, serta opsi *Coba Lagi*).

### 3. Desain UI/UX Modern (*Deep Abyssal Sci-Fi Telemetry*)
- **Interactive Main Menu, Pause Menu (`ESC`/`P`), & Modal (`H`/`TAB`)** dengan dukungan klik mouse maupun navigasi keyboard.
- **Live River Sonar Radar**: Radar melingkar di kiri-bawah menggambar **garis lekukan dinding sungai kiri & kanan** secara *real-time*, posisi batu rintangan, ikan patroli (merah saat dekat), dan sinyal emas peti harta karun.
- **Tactical Compass & 3D Target Waypoint**: Pita kompas dengan indikator nama zona sungai aktif serta penanda berlian emas langsung di atas peti harta karun (`gluProject`).
- **Kamera Anti-Clip Tebing**: Sistem *Chase Camera* dan *Orbit 360°* dilengkapi pencegah tembus dinding ngarai sungai di tikungan tajam.

### 4. Pemodelan 5 Objek 3D Primitif GLUT & Transformasi Lengkap
1. **Kapal Selam Peneliti**: `glutSolidSphere`, `glutSolidCube`, `glutSolidCone`, serta 4 bilah baling-baling dengan isolasi matriks `glPushMatrix()`.
2. **Kawanan Ikan Patroli**: `glutSolidSphere`, `glutSolidCone`, & `glutSolidCube` dengan kibasan ekor sinusoidal `glPushMatrix()`.
3. **Terumbu Karang Sungai**: Kombinasi `glutSolidSphere` & cabang `glutSolidCone` 8 warna rancangan yang mengayun mengikuti arus sungai.
4. **Batu Tebing & Rintangan Sungai**: `glutSolidDodecahedron` dengan variasi kemiringan 3 sumbu dan skala.
5. **Peti Harta Karun & Gelembung 3D**: `glutSolidCube` + `glutSolidSphere` lengkap dengan cincin sonar emas dan gelembung transparan.

---

## Panduan Kontrol Lengkap

| Input / Tombol | Fungsi |
| :--- | :--- |
| **Klik Kiri Mouse** | Memilih tombol pada Menu Utama, Pause, Game Over, Modal, & Pil HUD |
| **Drag Mouse + Scroll** | Memutar Kamera *Free Orbit 360°* & mengatur jarak *Zoom* kamera |
| **Panah Atas / Bawah** | Maju / Mundur Menyusuri Alur Sungai (*Smooth Hold 60 FPS*) |
| **Panah Kiri / Kanan** | Belok Mengikuti Kelokan Sungai (*Yaw Rotation & Dynamic Banking*) |
| **W / S** | Naik / Turun Kedalaman menghindari batu dasar (*Depth Pitch*) |
| **A / D** | Geser Samping Kiri / Kanan menghindari ikan (*Strafe*) |
| **Q / E** | Miring Kapal (*Roll*) & Rotasi Lokal Batu |
| **SPACE (Tahan)** | *Turbo Boost* Kecepatan Penuh & Semburan Gelembung |
| **F1** | Nyalakan / Padamkan Lampu Sorot Kapal (*GL_LIGHT1 Spotlight*) |
| **C** | Ganti Mode Kamera (*Follow Chase* <-> *Free Orbit 360°*) |
| **I / J / K / L** | Putar Kamera *Orbit 360°* via Keyboard |
| **Page Up / Page Down** | Perbesar / Perkecil Ukuran Geometri Kapal Selam |
| **Home / End** | Perbesar / Perkecil Ukuran Biota Laut (Ikan & Terumbu Karang) |
| **+ / -** | Skala Global Seluruh Objek Dunia 3D |
| **R** | Reset Ekspedisi ke Hulu Sungai & Pulihkan Ketahanan 100% |
| **H** | Buka / Tutup Modal Panduan Kontrol & Survival |
| **TAB** | Buka / Tutup Modal Profil Tim Pengembang & Proyek |
| **F2** | Mode Sinematik (Sembunyikan / Tampilkan HUD) |
| **F11** | Mode Layar Penuh (*Fullscreen Toggle*) |
| **ESC / P** | Buka Menu Jeda (*Pause*) / Kembali |

---

## Petunjuk Menjalankan

1. **Lewat Visual Studio**: Buka **`AbyssExplorer.sln`** -> pastikan konfigurasi **`Debug`** / **`Release`** dan **`x86`** -> tekan **F5**.
2. **Lewat `run.bat`**: Klik dua kali **`run.bat`** untuk kompilasi otomatis dan langsung bermain.
