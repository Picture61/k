# MBsonic – 3 osilatörlü VST3 synthesizer (Windows 64 bit)

Arayüz: `Assets/MBsonic.png` (senin gönderdiğin resim). Tüm knob, LED ve mavi kutular resmin üstüne
yerleştirilmiş gerçek kontrollerdir; pencere boyutlandırılabilir (en/boy oranı sabit).

## Derleme (Windows 10/11 x64)
1. Kur: Visual Studio 2022 ("Desktop development with C++"), CMake 3.22+, Git.
2. `build_windows_x64.bat` dosyasına çift tıkla (internet gerekir, JUCE 8.0.6 otomatik iner).
3. Çıktı: `build\MBsonic_artefacts\Release\VST3\MBsonic.vst3`
   → `C:\Program Files\Common Files\VST3\` klasörüne kopyala, DAW'da tara.
   Hızlı test için: `build\MBsonic_artefacts\Release\Standalone\MBsonic.exe`

(VST2 SDK lisansı artık dağıtılmadığı için format VST3'tür; tüm modern DAW'lar destekler.)

## Kontroller
| Bölüm | Açıklama |
|---|---|
| master vol | Ana ses |
| OSC 1/2/3 | det (cent), semi (yarım ses), wave (sine, triangle, sawtooth, square, pulse 25%, bandpass saw, super saw, noise), vco (seviye) |
| FILTER | cutoff, resonance, type (LP24/LP12/HP24/HP12/BP/notch), keytrk, vel, route (filtreden geçen oran), apmode (amp zarfının cutoff'a etkisi, − değer ters çevirir) |
| AMP | ADSR, vel, pan, volume, apmode (zarf eğrisi: − yumuşak / + sert) |
| ENV 1/2 | a d s r + level (ses seviyesine), pan, cutoff (filtreye, ±), speed (zarf hızı) |
| REVERB | on, wet, damp, width, room, level, early (erken yansımalar), delay (pre-delay), type (hall/room/plate/chamber/cathedral) |
| DELAY | on, time (serbest), fb, type (stereo/mono/ping-pong), time kutusu (free, 1/2, 1/4, 1/8, 1/16, 1/8d, 1/4d, 1/8t – DAW tempoya kilitli) |
| GLIDE | on, time, speed |
| PITCH | bend (pitch wheel aralığı), depth (vibrato, mod wheel ile artar), vocal kutusu = polifoni (1–16) |
| arp / stp | arp: basılı notaları 1/16 hızda çalar (DAW tempo). stp: yukarı-aşağı yön + ritim boşlukları + aksan |
| LCD | Preset adı + numara, tempo, ölçü, bar.vuruş.tick. Knob çevirirken değeri gösterir. Ada tıkla → kategorili 127 preset menüsü. ▲▼ = önceki/sonraki preset |
| preset load/save | tek preset `.mbpreset` dosyası |
| bank load/save | 127 presetin tamamı `.mbbank` dosyası |
| Spektrum | Çıkış sesinin 96 bantlı canlı analizi (20 Hz – 24 kHz) |

Knob'a çift tık = varsayılan değer. Mod wheel, pitch wheel ve sustain pedalı (CC64) desteklenir.

## Presetler
127 preset, 8 kategori: Leads (1–20), Basses (21–40), Pads (41–60), Keys (61–75), Plucks (76–90),
Arps & Seq (91–102), FX & Textures (103–114), Strings & Brass (115–127). İlk preset: "Welcome".
Presetler `Source/Presets.cpp` içinde tanımlı; isim ve değerleri oradan değiştirebilirsin.

## Visual Studio kurmadan derleme (GitHub Actions)
1. github.com'da ücretsiz hesap aç, yeni bir **boş repo** oluştur.
2. Bu klasörün içindekileri (`.github` klasörü dahil) repoya yükle (Add file → Upload files).
3. Repoda **Actions** sekmesi → "Build MBsonic (Windows x64)" çalışır (~5-10 dk).
4. Bitince çalışmanın sayfasında **Artifacts** bölümünden `MBsonic-VST3-win64` dosyasını indir.
5. İçindeki `MBsonic.vst3` klasörünü `C:\Program Files\Common Files\VST3\` içine kopyala.
