<p align="center"><a href="https://github.com/drophlex/OMEGA/releases/latest"><img src="docs/images/omega_main.png" width="760" alt="OMEGA"></a></p>

<h1 align="center">Ω OMEGA Ω</h1>
<p align="center"><b>The last plug-in on your master</b><br>
Mix-bus &amp; mastering processor · honest level-matched A/B · BS.1770 loudness &amp; true peak · a living universe<br>
<i>15-day full trial · US$49 · VST3 · AU · Mac &amp; Windows · stereo → 7.1.4</i></p>

<p align="center">
<a href="https://drophlex.github.io/OMEGA/demo/"><img src="https://img.shields.io/badge/%E2%96%B6%20HEAR%20IT-IN%20YOUR%20BROWSER-ff4f12?style=for-the-badge" alt="Hear it in your browser"></a>
<a href="https://github.com/drophlex/OMEGA/releases/latest"><img src="https://img.shields.io/badge/DOWNLOAD-15--DAY%20FULL%20TRIAL-ffd166?style=for-the-badge" alt="Download"></a>
<a href="manual/Omega-Manual-EN.pdf"><img src="https://img.shields.io/badge/MANUAL-EN%20%C2%B7%20ES-b67cff?style=for-the-badge" alt="Manual"></a>
</p>
<p align="center">
<a href="https://github.com/drophlex/OMEGA/releases/latest"><b>⬇ Latest release</b></a> ·
<a href="manual/Omega-Manual-EN.pdf"><b>📗 Manual (English)</b></a> · <a href="manual/Omega-Manual-EN-ES.pdf"><b>English + Español</b></a> ·
<a href="https://github.com/drophlex/CONSTELLATION"><b>✦ CONSTELLATION</b></a> ·
<a href="#español"><b>Español</b></a>
</p>

Everything comes **in English**; press **ES** (top right) for **Spanish**.

---

## ✨ Why OMEGA

| What people ask for in one-knob mix-bus plug-ins | OMEGA |
|---|---|
| *"You can't tell what it's doing"* | **Signal Path**: 10 stages lit in real time with their numbers. Nothing hidden. |
| *"No LUFS metering"* | Full **BS.1770 / EBU R128**: momentary, short-term, integrated, LRA, **true peak (4×)**, PLR. |
| *"Louder always sounds better"* | **COMPARE** plays your mix without OMEGA **at the same loudness**. **Δ ONLY OMEGA** plays only what it adds. |
| *"Sometimes too hyped, dull or too wide"* | 6 **Universes** (transparent → heavy), **Tone Compass** + one-click Balance, dynamic **Tame**, **correlation guard** on the widener. |
| *"Not very versatile"* | Simple + **Advanced** view (SCULPT + **PRO**), A/B, undo/redo, **reference match**, **your own sound signatures**, stereo → **7.1.4**, surround-file mastering. |
| *"So easy it's boring / no room to make it mine"* | **AUTOPILOT** makes it sound finished with zero setup — then **PRO** (the Sun, Magic, Stardust, Character) lets you build your own sound signature. |
| *"Needs an online account"* | Offline licence. No account, no internet. |
| *"Expensive"* | **US$49** · bundle with CONSTELLATION **US$69** · **15-day full trial**. |

## ✦ New in 1.3

<p align="center"><img src="docs/images/omega_pro.png" width="760" alt="OMEGA PRO"></p>

- **AUTOPILOT** (on by default): keeps the input in OMEGA's sweet spot and learns the Target the first time you press play. Pick a Universe, drag the galaxy, done.
- **☀ The Sun · warmth**: the brighter it shines, the warmer the sound (low-mid bloom, softer top, tube harmonics). At zero it's the **moon**: off.
- **Magic · de-click**: finds clicks & pops and repairs only those milliseconds. Every fix flashes a spark on the record.
- **✦ Stardust**: air for cymbals and hats, shimmer above 11 kHz without harshness.
- **Character** (tube ↔ tape harmonics) and **Derumble** (subsonic clean-up).
- **Save my signature**: your sound, ready in every project.
- New machined knobs with big readable labels, a backlit moving-coil **TONE meter** with real ballistics, tooltips on every control, double-click resets.
- **Automation**: grouped lanes in your DAW, every move glides (no clicks), type *+3 dB* or *50 %* in the host.
- **1.3.2 — engineering pass:** linear-phase oversampling with sample-exact latency (verified at 44.1/48/96/192 kHz × 2x/4x/8x), bit-identical output at any host block size, Mono and Mono→Stereo inserts (Logic), NaN/inf protection, Autopilot learns then locks and never moves during an offline bounce. Every build is validated with **auval** and **pluginval at strictness 10** (AU + VST3, macOS + Windows) before it is released.
- **1.3.4 — measured against the big names on a real mix:** phase-coherent band split (the bands always sum back to the exact input — kick and bass stay locked, no crossover phase shift), transient-aware saturation (the harmonics step aside on each hit: +0.5 to +0.65 dB more punch at the same loudness), mono masters stay perfectly mono, and Match Target keeps listening after its first guess so the whole song's integrated loudness lands on the target.
- **1.3.1 — measured Universes:** every Universe level-matched within **±0.1 LU** at every amount, program-adaptive glue (same glue on any genre or balance), 0 % = clean. A photographic sky: a real light-accumulated galaxy per Universe, a Sun with granulation, sunspots and corona, a cratered Moon.

**Assistants:** *Auto input* puts your mix in the sweet spot; *Match target* lands on −14 LUFS (or Apple −16, Loud −10, Club −7) with the true peak under the −1 dBTP ceiling.
**Measured:** with every Universe the assistant landed within ±0.25 LU of −14 LUFS and the true peak stayed below −1.6 dBTP; ~4 % of one CPU core at 4× quality; 1.6 ms latency.

## ⚡ Quick guide

<img src="docs/images/omega_es.png" width="430" align="right" alt="OMEGA in Spanish">

1. Download **OMEGA-macOS.pkg** or **OMEGA-Windows-Setup.exe** from the **[latest release](https://github.com/drophlex/OMEGA/releases/latest)**.
2. Double-click it and follow the installer (VST3 on Windows, VST3 + AU on Mac). If Windows says *protected your PC*: **More info → Run anyway**.
3. Put **OMEGA** at the end of your Master.
4. Press play (**Autopilot** sets input and loudness) → pick a **Universe** → drag the **galaxy**. Want more? **ADVANCED › PRO**.
5. **COMPARE** to decide with your ears, not with volume.

<br clear="right">

<p align="center"><img src="docs/images/omega_adv.png" width="720" alt="Advanced view"><br><i>ADVANCED: EQ, Tame, Punch, Glue, Harmonics, Width, Clip, Bass mono, reference match, quality, surround mastering.</i></p>

## ⬇ Downloads

| | |
|---|---|
| 🎹 **Plugin (Mac, Windows)** | [Latest release](https://github.com/drophlex/OMEGA/releases/latest): VST3 + AU (macOS universal) · VST3 (Windows 10/11) |
| 📗 **Manuals** | [English](manual/Omega-Manual-EN.pdf) · [English + Español](manual/Omega-Manual-EN-ES.pdf) · [Español](manual/Omega-Manual-ES.pdf) |
| 💳 **Licence** | Inside the plug-in: gold **Trial** button → **Buy** (PayPal). Key by e-mail. |

---

## Español

**El último plug-in de tu master.** Tono, pegamento multibanda, armónicos, ancho, golpe, clipper y limitador de pico real en un solo control, con una galaxia viva que muestra lo que pasa. **COMPARAR** al mismo volumen, medición **LUFS y pico real** como la de Spotify/YouTube/Apple, **asistentes** de entrada y volumen, **igualar referencia** y **master de archivos surround** (5.1 / 7.1.4 de CONSTELLATION).

- 🎹 **Descarga:** [último release](https://github.com/drophlex/OMEGA/releases/latest). Mac: clic derecho en **install-mac.command** › **Abrir**. Windows: doble clic en **install-windows.bat**.
- 📘 **Manual en español:** [PDF](manual/Omega-Manual-ES.pdf) · [inglés + español](manual/Omega-Manual-EN-ES.pdf).
- 💳 **Precio:** **15 días completos de prueba**, luego **US$49** (paquete con CONSTELLATION **US$69**), un solo pago, hasta 2 computadoras a la vez (con DESACTIVAR pasas la licencia a otra).

**Guía rápida.** OMEGA al final del Master → dale play (el **Piloto automático** deja la entrada y el volumen listos) → elige un **Universo** → arrastra la **galaxia** → **COMPARAR**.

**1.3.2:** sobremuestreo de fase lineal con latencia exacta, mismo resultado con cualquier tamaño de buffer, inserts Mono y Mono→Estéreo (Logic), protección contra NaN, el Piloto aprende y se fija (bounce idéntico). Cada versión pasa **auval** y **pluginval nivel 10** antes de publicarse.

**1.3.4:** separación de bandas de fase coherente (el kick y el bajo no se mueven), saturación que respeta el golpe de cada transiente (más punch al mismo volumen), las mezclas mono salen 100 % mono, y Match Target sigue escuchando para que el volumen integrado de toda la canción quede en el objetivo.

**1.3.1:** Universos medidos e igualados en volumen (±0.1 LU), pegamento que se adapta a cada mezcla, 0 % = limpio; galaxia, Sol y Luna fotográficos.

**Nuevo en 1.3:** **Piloto automático**, **☀ el Sol** (calidez: entre más brilla, más cálido; en cero es la luna), **Magia** (quita clics y pops), **✦ Polvo estelar** (aire para platillos), **Carácter** bulbo ↔ cinta, **Anti-retumbe**, **Guardar mi firma** (tu sonido en todos tus proyectos), perillas nuevas con letras grandes, medidor de **TONO** de aguja real, ayudas al pasar el mouse y automatización agrupada y suave.

---

<p align="center"><b>What is Dark Funk Durcal?</b> Search it on <a href="https://open.spotify.com/search/Dark%20Funk%20Durcal">Spotify</a>, <a href="https://www.youtube.com/results?search_query=Dark+Funk+Durcal">YouTube</a> and every audio platform.<br>
Design by <b>Dark Funk Durcal</b> · Created at <b>POLARIS SOUND LAB</b> · Mérida, Yucatán, México<br>
<a href="https://www.instagram.com/polaris.sound.lab/">Instagram @polaris.sound.lab</a> · <a href="https://www.youtube.com/@PolarisSoundLab">YouTube @PolarisSoundLab</a></p>

<details><summary><b>📂 Technical details · Detalles técnicos</b></summary>

* **Chain:** input → tone EQ (+10-band reference match) → dynamic Tame (≈4 kHz) → transient Punch → 3-band LR4 glue (150 Hz / 3 kHz, phase-aligned, linked, program-dependent release) → M/S width (>120 Hz) with correlation guard + bass mono → oversampled (2/4/8×) harmonics → soft clipper → look-ahead limiter (sliding-min + box smoothing, no overshoot) → output + ceiling.
* **Metering:** exact BS.1770-4 K-weighting at any sample rate, gated integrated, LRA, 4× FIR true peak.
* **Layouts:** stereo, 5.1, 7.1, 5.1.4, 7.1.2, 7.1.4 (LFE untouched, dynamics linked). Offline multichannel WAV mastering keeps the WAVE-EXTENSIBLE channel mask.
* **Tests:** `cmake -B build -DOM_BUILD_TESTS=ON && cmake --build build --target OmegaTest` — loudness accuracy (997 Hz −20 dBFS → −20.0 LUFS), assistant accuracy per Universe, ceiling, level-matched compare, CPU, surround render, licence. Validated with **pluginval** (strictness 7).
* Built with JUCE 8. Source GPL-3.0.
</details>
