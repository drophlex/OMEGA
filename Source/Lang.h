// OMEGA — UI strings. English by default, Spanish optional. (Source is UTF-8; MSVC builds with /utf-8.)
#pragma once
#include <juce_core/juce_core.h>
#include <atomic>

namespace om
{
inline std::atomic<int>& langFlag() { static std::atomic<int> l { 0 }; return l; }

inline juce::String tr (const char* key)
{
    struct E { const char* k; const char* en; const char* es; };
    static const E table[] = {
        { "amount", "OMEGA", "OMEGA" },
        { "dragHint", "Drag the galaxy up/down to set the amount", "Arrastra la galaxia arriba/abajo para la intensidad" },
        { "input", "INPUT", "ENTRADA" }, { "output", "OUTPUT", "SALIDA" },
        { "inGain", "Input", "Entrada" }, { "outGain", "Output", "Salida" },
        { "autoInput", "Auto input", "Entrada auto" }, { "learning", "Listening…", "Escuchando…" },
        { "sweet", "Sweet spot", "Zona ideal" }, { "low", "too low", "muy bajo" }, { "hot", "too hot", "muy alto" },
        { "target", "Target", "Objetivo" }, { "ceiling", "Ceiling", "Techo" }, { "drive", "Loudness", "Volumen" },
        { "learnLoud", "Match target", "Ajustar al objetivo" },
        { "momentary", "Momentary", "Momentáneo" }, { "short", "Short-term", "Corto plazo" }, { "integrated", "Integrated", "Integrado" },
        { "truepeak", "True peak", "Pico real" }, { "range", "Range", "Rango" }, { "dynamics", "Dynamics (PLR)", "Dinámica (PLR)" },
        { "resetMeters", "Reset", "Reiniciar" },
        { "compare", "COMPARE  (level-matched)", "COMPARAR  (mismo volumen)" }, { "delta", "Δ  ONLY OMEGA", "Δ  SOLO OMEGA" },
        { "advanced", "ADVANCED", "AVANZADO" }, { "simple", "SIMPLE", "SIMPLE" },
        { "eqLow", "Low", "Graves" }, { "eqMid", "Mid", "Medios" }, { "eqHigh", "High", "Agudos" }, { "eqAir", "Air", "Aire" },
        { "tame", "Tame", "Domar" }, { "punch", "Punch", "Golpe" }, { "glue", "Glue", "Pegamento" }, { "harmonics", "Harmonics", "Armónicos" },
        { "width", "Width", "Ancho" }, { "clip", "Clip", "Clip" }, { "bassMono", "Bass mono", "Graves mono" }, { "match", "Ref. match", "Igualar ref." },
        { "loadRef", "Load reference…", "Cargar referencia…" }, { "noRef", "No reference (drop a song here)", "Sin referencia (suelta una canción aquí)" },
        { "surround", "Master a surround file…", "Masterizar archivo surround…" }, { "rendering", "Rendering", "Procesando" },
        { "rendered", "Done: ", "Listo: " },
        { "quality", "Quality", "Calidad" },
        { "tone", "TONE COMPASS", "BRÚJULA TONAL" }, { "dark", "dark", "oscuro" }, { "bright", "bright", "brillante" }, { "balanced", "balanced", "equilibrado" },
        { "balance", "Balance it", "Equilibrar" },
        { "stream", "Streaming will turn this down by %s dB", "El streaming bajará esto %s dB" },
        { "streamOk", "Fits streaming loudness", "Volumen correcto para streaming" },
        { "chain", "SIGNAL PATH", "RECORRIDO DE LA SEÑAL" },
        { "trial", "Trial: %d days left", "Prueba: quedan %d días" }, { "buy", "Buy licence", "Comprar licencia" }, { "licensed", "Licensed", "Con licencia" },
        { "licTitle", "OMEGA licence", "Licencia de OMEGA" },
        { "licText", "Everything is unlocked for 15 days. After that OMEGA passes the audio through untouched until you activate a licence.\n\n"
                     "One licence = one person, up to 2 computers at a time (DEACTIVATE frees one), Mac and Windows, VST3 and AU, every 1.x update.\n\n"
                     "1. Press BUY (PayPal).  2. Your key appears on screen the moment you pay, for the e-mail you paid with.  3. Paste e-mail and key here and press ACTIVATE.",
                     "Todo está desbloqueado durante 15 días. Después OMEGA deja pasar el audio sin procesar hasta que actives una licencia.\n\n"
                     "Una licencia = una persona, hasta 2 computadoras a la vez (DESACTIVAR libera una), Mac y Windows, VST3 y AU, todas las actualizaciones 1.x.\n\n"
                     "1. Presiona COMPRAR (PayPal).  2. Tu llave aparece en pantalla en cuanto pagas, para el correo con el que pagaste.  3. Pega correo y llave aquí y presiona ACTIVAR." },
        { "buyOmega", "OMEGA  US$49", "OMEGA  US$49" }, { "buyBundle", "OMEGA + CONSTELLATION  US$69", "OMEGA + CONSTELLATION  US$69" },
        { "email", "E-mail", "Correo" }, { "key", "Licence key", "Llave de licencia" }, { "activate", "ACTIVATE", "ACTIVAR" },
        { "actOk", "Activated — thank you for supporting Polaris Sound Lab!", "Activada. ¡Gracias por apoyar a Polaris Sound Lab!" },
        { "actBad", "That key does not match this e-mail. Copy it again, complete.", "Esa llave no corresponde a este correo. Cópiala otra vez completa." },
        { "expired", "Trial ended — audio passes through untouched. Get a licence to keep using OMEGA.", "Terminó la prueba: el audio pasa sin procesar. Consigue una licencia para seguir usando OMEGA." },
        { "close", "Close", "Cerrar" },
        { "footer", "Design by Dark Funk Durcal · Created at Polaris Sound Lab · Mérida, Yucatán", "Diseño de Dark Funk Durcal · Creado en Polaris Sound Lab · Mérida, Yucatán" },
        // 1.3 — PRO, autopilot, signatures, tooltips
        { "autopilot", "AUTOPILOT", "PILOTO AUTOMÁTICO" },
        { "riding", "Autopilot input %s dB", "Piloto: entrada %s dB" },
        { "sculpt", "SCULPT", "ESCULPIR" }, { "pro", "PRO", "PRO" }, { "proTitle", "PRO · RESTORE & POLISH", "PRO · RESTAURAR Y PULIR" },
        { "toneWord", "TONE", "TONO" },
        { "apLearning", "Learning", "Aprendiendo" }, { "apLocked", "Locked", "Fijo" }, { "relearn", "Re-learn", "Reaprender" },
        { "sun", "Sun · warmth", "Sol · calidez" }, { "moon", "Moon", "Luna" },
        { "magic", "Magic · de-click", "Magia · quita clics" }, { "clicks", "%d fixed", "%d corregidos" },
        { "stardust", "Stardust", "Polvo estelar" }, { "character", "Character", "Carácter" }, { "derumble", "Derumble", "Anti-retumbe" },
        { "tube", "TUBE", "BULBO" }, { "tape", "TAPE", "CINTA" },
        { "saveSig", "Save my signature…", "Guardar mi firma…" }, { "mySigs", "My signatures", "Mis firmas" }, { "noSigs", "No signatures yet", "Aún no hay firmas" },
        { "sigPrompt", "Name your sound signature. It will be here in every project.", "Ponle nombre a tu firma de sonido. Estará aquí en todos tus proyectos." },
        { "save", "Save", "Guardar" },
        { "sigLine", "Your signature: Universe + amount + every control below, saved for every project", "Tu firma: Universo + intensidad + cada control, guardada para todos tus proyectos" },
        { "tt_inGain", "Input level into OMEGA. With AUTOPILOT on this is only a fine offset. Double-click resets.", "Nivel de entrada a OMEGA. Con PILOTO AUTOMÁTICO solo es un ajuste fino. Doble clic reinicia." },
        { "tt_outGain", "Final output trim after the limiter. Double-click resets.", "Ajuste final de salida después del limitador. Doble clic reinicia." },
        { "tt_ceiling", "Highest true peak OMEGA will ever let out. −1 dBTP is safe for every streaming service.", "El pico real más alto que OMEGA dejará salir. −1 dBTP es seguro para todo streaming." },
        { "tt_drive", "How loud the master is pushed into the limiter. MATCH TARGET sets it for you.", "Cuánto se empuja el master al limitador. AJUSTAR AL OBJETIVO lo pone por ti." },
        { "tt_eqLow", "Low shelf at 90 Hz, on top of the Universe's own curve.", "Graves (90 Hz), sobre la curva del Universo." },
        { "tt_eqMid", "Broad mid bell at 1.1 kHz: body (+) or less boxiness (−).", "Medios amplios a 1.1 kHz: cuerpo (+) o menos encajonado (−)." },
        { "tt_eqHigh", "High shelf at 5.5 kHz.", "Agudos desde 5.5 kHz." },
        { "tt_eqAir", "Air shelf at 14 kHz.", "Aire desde 14 kHz." },
        { "tt_tame", "Removes harshness (2.5–7 kHz) only in the moments it appears.", "Quita lo áspero (2.5–7 kHz) solo en el momento en que aparece." },
        { "tt_punch", "Transient shaper: more (+) or less (−) attack on drums.", "Moldea transitorios: más (+) o menos (−) ataque en la batería." },
        { "tt_glue", "3-band glue compression: how much the mix holds together.", "Compresión de 3 bandas: cuánto se \"pega\" la mezcla." },
        { "tt_clip", "Soft clipper before the limiter: denser, louder, still clean.", "Clipper suave antes del limitador: más denso y fuerte, aún limpio." },
        { "tt_harmonics", "Analog harmonics: richness and presence. Pick tube or tape colour in PRO.", "Armónicos analógicos: riqueza y presencia. Elige bulbo o cinta en PRO." },
        { "tt_width", "Stereo width above 120 Hz, with a phase guard so it never breaks in mono.", "Ancho estéreo arriba de 120 Hz, con protección de fase: nunca se rompe en mono." },
        { "tt_bassMono", "Makes everything below this frequency mono (tight bass, vinyl-safe).", "Pone en mono todo lo que está abajo de esta frecuencia (graves firmes, apto para vinil)." },
        { "tt_match", "Moves your tone towards the loaded reference song.", "Acerca tu tono al de la canción de referencia." },
        { "tt_stardust", "Stardust: air for cymbals and hats. Adds shimmer above 11 kHz without harshness.", "Polvo estelar: aire para platillos y hi-hats. Agrega brillo arriba de 11 kHz sin aspereza." },
        { "tt_character", "Harmonic colour: TUBE (even, round, warm) ↔ TAPE (odd, dense, soft top).", "Color de armónicos: BULBO (pares, redondo, cálido) ↔ CINTA (impares, denso, agudos suaves)." },
        { "tt_derumble", "Cleans sub-sonic rumble below this frequency (vinyl, mic stands, DC). Off below 10 Hz.", "Limpia el retumbe subsónico (vinil, pedestales, DC). Apagado abajo de 10 Hz." },
        { "tt_sun", "The Sun: warmth. Drag up: brighter sun = warmer sound (low-mid bloom, softer top, tube harmonics). At zero it's the moon: off. Double-click = moon.",
                    "El Sol: calidez. Arrastra arriba: sol más brillante = sonido más cálido (cuerpo, agudos suaves, armónicos de bulbo). En cero es la luna: apagado. Doble clic = luna." },
        { "tt_magic", "Magic: finds clicks and pops and repairs only those few milliseconds. Every spark is one fixed. Drag up = more sensitive.",
                      "Magia: encuentra clics y pops y repara solo esos milisegundos. Cada chispa es uno corregido. Arrastra arriba = más sensible." },
        { "tt_autoIn", "Play the loudest part: OMEGA sets the input in its sweet spot. With AUTOPILOT on: learn again from now.", "Reproduce la parte más fuerte: OMEGA deja la entrada en su zona ideal. Con PILOTO AUTOMÁTICO: vuelve a aprender desde ahora." },
        { "tt_autopilot", "AUTOPILOT listens to ~20 s of your song, puts it in OMEGA's sweet spot and learns the Target, then LOCKS so every playback and bounce is identical. Just pick a Universe and drag the galaxy.",
                          "El PILOTO AUTOMÁTICO escucha ~20 s de tu canción, la deja en la zona ideal de OMEGA y aprende el Objetivo; luego se FIJA para que cada reproducción y cada bounce sean idénticos. Solo elige un Universo y arrastra la galaxia." },
        { "tt_learnLoud", "Play the loudest part: OMEGA sets Loudness to land on the Target with the true peak under the ceiling.", "Reproduce la parte más fuerte: OMEGA ajusta el Volumen para llegar al Objetivo con el pico real bajo el techo." },
        { "tt_balance", "One click: corrects the tone towards a balanced master.", "Un clic: corrige el tono hacia un master equilibrado." },
        { "tt_compare", "Hear your mix without OMEGA at the same loudness: an honest A/B.", "Escucha tu mezcla sin OMEGA al mismo volumen: un A/B honesto." },
        { "tt_delta", "Hear only what OMEGA adds.", "Escucha solo lo que agrega OMEGA." },
        { "tt_adv", "Open SCULPT (every stage) and PRO (Sun, Magic, Stardust, your signatures).", "Abre ESCULPIR (cada etapa) y PRO (Sol, Magia, Polvo estelar, tus firmas)." },
        { "tt_pro", "PRO: restoration and polish, and your own sound signatures.", "PRO: restauración, pulido y tus propias firmas de sonido." },
        { "tt_loadRef", "Load a song you love (or drop it on OMEGA) to compare and match its tone.", "Carga una canción que te guste (o suéltala en OMEGA) para comparar e igualar su tono." },
        { "tt_surround", "Master a 5.1 / 7.1 / 7.1.4 file (e.g. from CONSTELLATION) with these exact settings.", "Masteriza un archivo 5.1 / 7.1 / 7.1.4 (por ejemplo de CONSTELLATION) con estos mismos ajustes." },
        { "tt_target", "Where the master should land: Streaming −14 for Spotify, YouTube and DistroKid.", "A dónde debe llegar el master: Streaming −14 para Spotify, YouTube y DistroKid." },
        { "tt_quality", "Oversampling of the harmonics, clipper and limiter. 4x is the sweet spot.", "Sobremuestreo de armónicos, clipper y limitador. 4x es lo ideal." },
        { "tt_saveSig", "Save the current sound as your own signature, ready in every project.", "Guarda el sonido actual como tu firma, lista en cada proyecto." },
        { "tt_sigs", "Recall one of your saved signatures.", "Recupera una de tus firmas guardadas." },
        { "tt_ab", "Two independent settings to compare. Click the other letter to switch.", "Dos ajustes independientes para comparar. Clic en la otra letra para cambiar." },
        { "tt_galaxy", "Drag up/down: OMEGA amount. Shift = fine. Double-click = 50 %. Wheel works too.", "Arrastra arriba/abajo: intensidad de OMEGA. Shift = fino. Doble clic = 50 %. También con la rueda." },
        { "tt_compass", "TONE meter: how bright or dark your master is against a balanced master. Green lamp = balanced.", "Medidor de TONO: qué tan brillante u oscuro está tu master frente a uno equilibrado. Luz verde = equilibrado." },
        { "lang", "ES", "EN" }, { "undo", "Undo", "Deshacer" }, { "redo", "Redo", "Rehacer" },
        { "help",
          "OMEGA — the last plug-in on your master\n\n"
          "1. Put OMEGA at the end of the Master chain (with CONSTELLATION, keep its SKY right after OMEGA so its meters see the final master).\n"
          "2. AUTOPILOT (on by default) keeps the input in the sweet spot and learns the Target the first time you press play.\n"
          "   Nothing to set up: pick a Universe, drag the galaxy, done. (Autopilot off? Press AUTO INPUT on the loudest part.)\n"
          "3. Choose a UNIVERSE (character) and drag the galaxy up/down to set the amount.\n"
          "4. Choose a TARGET (Streaming −14 is right for Spotify/YouTube/DistroKid) and press MATCH TARGET while the loudest part plays.\n"
          "5. Press COMPARE: you hear your mix without OMEGA at the same loudness — honest A/B, no 'louder = better' trick.\n"
          "   Δ ONLY OMEGA lets you hear exactly what OMEGA adds.\n"
          "6. The SIGNAL PATH shows every stage working in real time: nothing is hidden.\n"
          "7. ADVANCED: EQ, Tame (removes harshness only when it appears), Punch, Glue, Harmonics, Width (with a correlation guard),\n"
          "   Bass mono, Clip, reference match, quality (oversampling) and surround-file mastering.\n"
          "8. PRO: the SUN (warmth: off = moon, brighter = warmer), MAGIC (removes clicks & pops), STARDUST (air for cymbals),\n"
          "   CHARACTER (tube ↔ tape harmonics), DERUMBLE, and SAVE MY SIGNATURE: your own sound, ready in every project.\n"
          "Every control: double-click resets, hover explains, everything is automatable in your DAW (grouped by section).\n\n"
          "Click anywhere to close.",
          "OMEGA — el último plug-in de tu master\n\n"
          "1. Pon OMEGA al final de la cadena del Master (con CONSTELLATION, deja su CIELO justo después de OMEGA para que sus medidores vean el master final).\n"
          "2. El PILOTO AUTOMÁTICO (encendido de fábrica) mantiene la entrada en la zona ideal y aprende el Objetivo la primera vez que reproduces.\n"
          "   Nada que configurar: elige un Universo, arrastra la galaxia y listo. (¿Piloto apagado? Presiona ENTRADA AUTO en la parte más fuerte.)\n"
          "3. Elige un UNIVERSO (carácter) y arrastra la galaxia arriba/abajo para la intensidad.\n"
          "4. Elige un OBJETIVO (Streaming −14 es el correcto para Spotify/YouTube/DistroKid) y presiona AJUSTAR AL OBJETIVO en la parte más fuerte.\n"
          "5. Presiona COMPARAR: escuchas tu mezcla sin OMEGA al mismo volumen; un A/B honesto, sin el truco de 'más fuerte = mejor'.\n"
          "   Δ SOLO OMEGA te deja escuchar exactamente lo que agrega OMEGA.\n"
          "6. El RECORRIDO DE LA SEÑAL muestra cada etapa trabajando en tiempo real: nada está escondido.\n"
          "7. AVANZADO: EQ, Domar (quita lo áspero solo cuando aparece), Golpe, Pegamento, Armónicos, Ancho (con protección de fase),\n"
          "   Graves mono, Clip, igualar referencia, calidad (sobremuestreo) y master de archivos surround.\n"
          "8. PRO: el SOL (calidez: apagado = luna, más brillante = más cálido), MAGIA (quita clics y pops), POLVO ESTELAR (aire para platillos),\n"
          "   CARÁCTER (armónicos de bulbo ↔ cinta), ANTI-RETUMBE y GUARDAR MI FIRMA: tu propio sonido, listo en cada proyecto.\n"
          "Cada control: doble clic reinicia, al pasar el mouse se explica, y todo se automatiza en tu DAW (agrupado por sección).\n\n"
          "Haz clic en cualquier parte para cerrar." },
    };
    const bool es = langFlag().load() == 1;
    for (auto& e : table)
        if (std::strcmp (e.k, key) == 0) return juce::String::fromUTF8 (es ? e.es : e.en);
    return key;
}
} // namespace om
