# Changes / Änderungen

## 1.1.2

- Windows, Kontrol S-Series MK3: the 4D encoder works on Theremin 53 only while Theremin 53 is on the display. Before, moving it while another plugin was shown changed the sound of Theremin 53 and brought it back to the display. The encoder is now released for the other plugin.
- The sound is unchanged.

---

- Windows, Kontrol S-Series MK3: Der 4D-Encoder wirkt nur noch auf Theremin 53, solange es auf dem Display zu sehen ist. Bisher änderte er auch dann dessen Klang und holte es zurück aufs Display, wenn gerade ein anderes Plugin gezeigt wurde. Jetzt wird er für das andere Plugin freigegeben.
- Der Klang ist unverändert.

**Windows** (VST3): `Theremin53-win64.zip` / **Mac** (VST3, Audio Unit): `Theremin53-mac.zip`

## 1.1.1

- Windows, Kontrol S-Series MK3: if another program has switched the 4D encoder away from Theremin 53, it comes back by itself as soon as it is moved.
- The sound is unchanged.

---

- Windows, Kontrol S-Series MK3: Hat ein anderes Programm den 4D-Encoder von Theremin 53 abgemeldet, kommt er von selbst zurück, sobald man ihn bewegt.
- Der Klang ist unverändert.

**Windows** (VST3): `Theremin53-win64.zip` / **Mac** (VST3, Audio Unit): `Theremin53-mac.zip`

## 1.1.0

- New on Windows: with a Native Instruments Kontrol S-Series MK3 keyboard, Theremin 53 appears on its display and is played with its knobs, 4D encoder and key lights, in any DAW that loads VST3 instruments and without extra software from us. Details are in the manual. Tested with an S49 MK3; NI does not document this connection officially.
- The sound is unchanged.

---

- Neu unter Windows: Mit einem Native Instruments Kontrol S-Series MK3 erscheint Theremin 53 auf dem Display des Keyboards und lässt sich mit Reglern, 4D-Encoder und Tastenlicht bedienen, in jeder DAW, die VST3-Instrumente lädt, und ohne Zusatzprogramm von uns. Näheres in der Anleitung. Getestet mit einem S49 MK3; NI beschreibt diese Verbindung nicht offiziell.
- Der Klang ist unverändert.

**Windows** (VST3): `Theremin53-win64.zip` / **Mac** (VST3, Audio Unit): `Theremin53-mac.zip`

## 1.0.2

- Safer: a broken value inside the plugin can no longer make it read the wrong memory, get loud or stay silent; it recovers at once. The sound of the presets is unchanged.
- Audio Unit: fixes for hosts that render in place, such as Ardour and Harrison Mixbus.
- Manual: put the theremin at the very top of the channel, before EQ and other effects.

---

- Sicherer: Ein kaputter Wert im Inneren kann das Plugin nicht mehr dazu bringen, falschen Speicher zu lesen, laut zu werden oder stumm zu bleiben. Es fängt sich sofort. Der Klang der Presets ist unverändert.
- Audio Unit: Korrekturen für Programme wie Ardour und Harrison Mixbus.
- Anleitung: Das Theremin gehört im Kanal ganz nach oben, vor EQ und andere Effekte.

**Windows** (VST3): `Theremin53-win64.zip` / **Mac** (VST3, Audio Unit): `Theremin53-mac.zip`

The Mac version is tested automatically on Intel and Apple Silicon, but not yet by us in a DAW on a Mac.
Die Mac-Version wird automatisch auf Intel und Apple Silicon geprüft, von uns aber noch nicht in einer DAW auf dem Mac.

## 1.0.1

Smaller Windows package without developer files; the sound is unchanged. / Kleineres Windows-Paket ohne Entwicklerdateien, der Klang ist unverändert.

- **Windows** (VST3): `Theremin53-win64.zip`
- **Mac** (VST3 and Audio Unit, Apple Silicon and Intel, macOS 10.15 or later): `Theremin53-mac.zip`

Installation: see `README.txt` in the ZIP file. / Installation: siehe `LIESMICH.txt` in der ZIP-Datei.

The Mac version was built and tested automatically (auval, pluginval), but not yet tried by hand on a Mac.
Die Mac-Version wurde automatisch gebaut und geprüft (auval, pluginval), aber noch nicht von Hand auf einem Mac ausprobiert.

## 1.0.0

First public version / Erste öffentliche Version

- **Windows** (VST3): `Theremin53-win64.zip`
- **Mac** (VST3 and Audio Unit, Apple Silicon and Intel, macOS 10.15 or later): `Theremin53-mac.zip`

Installation: see `README.txt` in the ZIP file. / Installation: siehe `LIESMICH.txt` in der ZIP-Datei.

The Mac version was built and tested automatically (auval, pluginval), but not yet tried by hand on a Mac.
Die Mac-Version wurde automatisch gebaut und geprüft (auval, pluginval), aber noch nicht von Hand auf einem Mac ausprobiert.
