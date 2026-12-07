# The maze

Game tembak-menembak 3D (first person) yang dibangun dengan C++, SDL2, OpenGL, dan FMOD.
Pemain menjelajahi labirin berisi 7 ruangan dan harus membersihkan semua musuh (kucing merah)
yang berpatroli di dalamnya. Berbasis kode *Game Programming in C++* (Sanjay Madhav, Chapter 12)
yang dikembangkan lebih lanjut.

## Cara main

| Input | Aksi |
|---|---|
| W A S D | Jalan |
| Mouse | Lihat sekeliling |
| Klik kiri (tahan) | Tembak |
| Space | Lompat |
| Shift | Sprint |
| V atau F5 | Ganti kamera First Person / Third Person (default: First Person) |
| Esc | Pause |
| R / Enter | Main lagi di layar akhir misi |

Bunuh semua musuh untuk menang. Membersihkan satu ruangan memberi +25 HP.
Detail fitur, format level, dan perubahan engine ada di [`ProjekKomfis/README_FITUR.md`](ProjekKomfis/README_FITUR.md).

## Struktur repositori

| Folder | Isi |
|---|---|
| `ProjekKomfis/` | Kode game, aset (`Assets/`), shader, dan project Visual Studio / Xcode |
| `External/` | Library pihak ketiga: SDL2, GLEW, SOIL, rapidjson, FMOD |

## Cara build (Windows)

1. Buka `ProjekKomfis/The maze.sln` di Visual Studio (toolset v145, platform **Win32**).
2. Pilih konfigurasi **Debug** lalu build.
3. Jalankan dari Visual Studio. Working directory harus folder `ProjekKomfis` (default), karena aset dimuat lewat path relatif `Assets/...`.

Catatan:
- Konfigurasi Debug memakai FMOD dari folder `External`. Konfigurasi Release dan langkah post-build menyalin DLL dari `C:\Program Files (x86)\FMOD SoundSystem\FMOD Studio API Windows`, jadi FMOD perlu terpasang di komputer.
- Project Xcode (`The maze.xcodeproj`) belum menyertakan file-file baru, sehingga build di Mac belum didukung.

## Suara

- Musik latar dimatikan.
- Suara musuh mati memakai suara tembakan.
- Bank suara: `ProjekKomfis/Assets/Master Bank.bank` dan `Master Bank.strings.bank`. Project FMOD Studio sumbernya tidak disertakan di repo ini.

## Lisensi

Kode dasar dari *Game Programming in C++* berlisensi BSD, lihat `ProjekKomfis/Assets/LICENSE.txt`.
Library di `External/` mengikuti lisensinya masing-masing.
