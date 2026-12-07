# The maze: Room Hunt (FPS/TPS)

## Kontrol
| Input | Aksi |
|---|---|
| W A S D | Jalan maju / mundur / geser kiri / kanan (relatif arah hadap) |
| Mouse | Putar badan (kiri-kanan) dan lihat atas-bawah |
| Klik kiri (tahan) | Tembak |
| Space | Lompat |
| Shift | Sprint |
| **V** atau F5 | Ganti kamera First Person ⇄ Third Person (default: First Person) |
| Esc | Pause |
| R / Enter | Main lagi (di layar akhir misi) |

## Objektif
Cari dan bunuh semua musuh (kucing merah) yang tersebar di 6 ruangan.
Membersihkan satu ruangan memberi +25 HP. Radar di kiri atas menunjukkan musuh dalam jarak dekat.
Musuh berpatroli di ruangannya, mengejar dan menembak saat melihat kamu,
dan membangunkan musuh lain di ruangan yang sama.

## Kamera dan suara
- Game selalu dimulai dalam **First Person**. Tekan V / F5 untuk pindah ke Third Person.
  Saat kamu mati, kamera otomatis pindah ke Third Person.
- **Musik latar dimatikan.** Efek suara tetap aktif.
- Suara musuh mati sekarang memakai suara tembakan (`event:/Shot`), bukan ledakan.

## Mengedit level: `Assets/Level.txt`
```
ROOM <huruf> <jumlah musuh> <tint r g b> <nama ruangan>
CORRIDOR <tint r g b>
MAP
#######...
```
- `#` dinding, `.` lantai koridor, `A`–`Z` lantai milik room tersebut, `P` posisi start player.
- `#` di dalam room menjadi pilar.
- Setiap sel = 250 x 250 unit, tinggi dinding 500.
- Musuh di-spawn acak di dalam room-nya, tidak terlihat dari posisi start.

## File baru
| File | Isi |
|---|---|
| `PlayerActor` | Gerak WASD + mouse look, lompat, sprint, tembak, HP, senapan FPS |
| `PlayerCamera` | Kamera TPS (over-the-shoulder, tidak tembus dinding) dan FPS, transisi halus |
| `EnemyActor` | AI musuh: idle → patroli → hunt (kejar + tembak), line-of-sight |
| `ProjectileActor` | Peluru player/musuh + partikel debris |
| `Level` | Loader `Level.txt`, grid, room, titik spawn acak |
| `WallActor` | Blok dinding 250³ dengan collision |
| `GameOverScreen` | Layar Mission Complete / You Died + Play Again |
| `Assets/WallBlock.gpmesh` | Kubus dinding dengan UV yang benar (tekstur batu) |

## Perubahan engine
- **Bug fix:** `MoveComponent` tidak menginisialisasi `mStrafeSpeed` (player bisa "terbang" ke posisi acak/NaN). `SkeletalMeshComponent` juga sekarang menginisialisasi field animasinya.
- `Phong.frag` + `MeshComponent`: `SetTint()` / `SetEmissive()` untuk warna per-mesh (room, musuh, efek hit).
- `PhysWorld`: `SegmentCast(..., ignoreActor)` dan `SegmentCastFiltered(...)`, plus broad-phase AABB supaya cepat dengan ribuan box.
- `Renderer`: frustum culling (mesh di luar layar tidak digambar).
- `Font::RenderString()` untuk teks dinamis (HP, counter musuh).
- `Texture::CreateFromSurface`: aman untuk SDL_ttf versi baru (row padding).
- `HUD`: crosshair aktif (merah saat mengarah ke musuh), HP, sisa musuh, nama ruangan, mode kamera, pesan.
- Teks baru di `English.gptext` dan `Russian.gptext`.

Project Visual Studio (`Game.vcxproj` dan `.filters`) sudah diperbarui. Project Xcode (`The maze.xcodeproj`) belum menyertakan file-file baru di atas.
