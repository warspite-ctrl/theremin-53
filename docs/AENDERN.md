# Theremin 53 selbst verändern

Der Quellcode steht unter der **GPL-3.0**. Du darfst ihn ändern, weitergeben und deine eigene Version veröffentlichen.
Bedingung: Wer eine veränderte Version weitergibt, muss deren Quellcode ebenfalls unter der GPL-3.0 offenlegen und den
Lizenzhinweis drinlassen.

## Ohne eigene Werkzeuge: GitHub baut für dich

1. Auf der Projektseite oben rechts auf **Fork** klicken. Damit hast du eine eigene Kopie.
2. In deiner Kopie unter **Actions** einmal bestätigen, dass die Abläufe laufen dürfen.
3. Etwas ändern, zum Beispiel einen Wert in `src/Presets.hpp` (Stift-Symbol), und speichern (**Commit changes**).
4. Unter **Actions** läuft jetzt „Build“. Danach liegen dort unten beim fertigen Lauf unter **Artifacts** die Pakete für
   Windows und Mac zum Herunterladen.

Wie man das Plugin auf dem eigenen Rechner baut, steht in der [README](../README.md#building).

## Mit einer KI verändern

Eine KI mit Zugriff auf die Dateien (zum Beispiel Claude Code, Cursor, Copilot) kann das Projekt direkt bearbeiten. Gib ihr
am Anfang diese Hinweise mit:

> Das ist ein DPF-Audio-Plugin (C++17, NanoVG-Oberfläche). Die Klangerzeugung steht in `src/ThereminDSP.hpp`, die Parameter
> und Tonleitern in `src/Params.hpp`, die Presets in `src/Presets.hpp`, die Verbindung zur DAW in `src/Theremin53Plugin.cpp`,
> das Fenster in `src/Theremin53UI.cpp`, die Hinweistexte (Deutsch und Englisch) in `src/Tips.hpp`.
> `src/UiAssets.hpp` und `src/UiLayout.hpp` sind erzeugt: nicht von Hand ändern, sondern `design/layout.py` oder
> `design/render.py` und danach `design/gen_assets.py` laufen lassen. Bauen wie in der README beschrieben. Nach Änderungen am
> Klang `t53-check` laufen lassen.

Beispiele für Aufträge:

- „Füge in der Gruppe Vocal ein Preset ‚Beach Ghost‘ hinzu: weibliche Stimme mit nassem Hall.“
- „Mach das Vibrato bei Surf Lead etwas langsamer.“
- „Gib dem Delay ab Werk etwas weniger Wiederholungen.“

**Wichtig:** Die Reihenfolge der vorhandenen Parameter nicht ändern, sonst laden alte Projekte falsche Werte. Die Preset-Liste
im Fenster zeigt höchstens vier Presets pro Gruppe; Platz ist noch bei Vocal und Ambient.

Willst du deine Version als eigenes Plugin verteilen, ändere in `src/DistrhoPluginInfo.h` den Namen,
`DISTRHO_PLUGIN_BRAND_ID` und `DISTRHO_PLUGIN_UNIQUE_ID`. Dann kommt sie dem Original in der DAW nicht in die Quere.

## Neue Grafiken rendern

Die Oberfläche ist mit Blender aus Python-Skripten gerendert. Gebraucht werden die Python-Pakete `bpy` (Blender 5.x),
`pillow` und `fonttools`. Die Positionen aller Bedienelemente stehen an einer Stelle: `design/layout.py`.

```sh
for t in case hot; do python design/render.py render/$t.png $t; done
for t in knobs toggles; do python design/render.py render/$t.png $t; done
python design/gen_assets.py
```

## Neue Version veröffentlichen

Versionsnummer in `src/DistrhoPluginInfo.h` und in der ersten Zeile von `docs/LIESMICH.txt` und `docs/README.txt` erhöhen, in
`CHANGELOG.md` oben einen Abschnitt ergänzen und hochladen. Bestehen alle Prüfungen, veröffentlicht GitHub die neue Version von
selbst. Die Download-Links bleiben gleich.
