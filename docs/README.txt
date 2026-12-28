Theremin 53  -  Version 1.1.2
A theremin as a software instrument for Windows (VST3) and macOS (VST3, AU)
==================================================
(Deutsche Anleitung: LIESMICH.txt)

Theremin 53 is a one-voice instrument for your DAW. Play it with MIDI notes, with drawn
automation curves, or with the mouse on the chart.


INSTALLATION (WINDOWS)
----------------------
Download: https://github.com/warspite-ctrl/theremin-53/releases/latest/download/Theremin53-win64.zip

1. Unpack the ZIP file (right-click > "Extract all").
2. Copy the whole "Theremin53.vst3" folder to
       C:\Program Files\Common Files\VST3\
   (Windows asks for administrator rights.)
3. Restart your DAW, or let it rescan its plugins.
   REAPER: Options > Preferences > Plug-ins > VST > "Re-scan".
4. Look among the instruments for "Theremin 53", vendor "Vintage63".

To update, close the DAW first and replace the old folder. Your own sounds are kept.


INSTALLATION (MAC)
------------------
Runs on macOS 10.15 or later, Apple Silicon and Intel.
Download: https://github.com/warspite-ctrl/theremin-53/releases/latest/download/Theremin53-mac.zip

1. Unpack the ZIP file with a double click.
2. In the Finder choose Go > Go to Folder... and enter
       ~/Library/Audio/Plug-Ins/
   - copy "Theremin53.vst3"       into the  VST3        folder
   - copy "Theremin53.component"  into the  Components  folder (Logic, GarageBand)
3. The plugin is free and not registered ("notarised") with Apple, so macOS blocks it at first.
   Enter this once in the Terminal app and press Return:
       xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/Theremin53.vst3 ~/Library/Audio/Plug-Ins/Components/Theremin53.component
   If you copied only one of the two, ignore the error message about the other.
4. Restart your DAW. Logic checks new Audio Units when it starts.

Note: the Mac version is built and tested automatically (auval, pluginval). It has not been tried
by hand on a Mac yet. Feedback is welcome: https://github.com/warspite-ctrl/theremin-53/issues


PLAYING
-------
Place in the channel
    Theremin 53 is an instrument. Put it at the very top of the channel, before EQ, compressor, gate and
    other effects. The sound is made in the plugin, so whatever sits above it cannot process it.

With MIDI notes
    Put the plugin on a MIDI track as an instrument and play. Only one note sounds at a time.
    When two notes overlap, the tone slides from one to the other; "Glide" sets how long that takes.
    Pitch bend: 2 semitones up and down
    Modulation wheel (CC 1): more vibrato
    Expression (CC 11) or breath controller (CC 2): loudness

With automation
    The parameters "Pitch" and "Volume" are the two hands of the theremin player. Show an automation
    lane for each and draw curves. Pitch runs from the lowest to the highest note of the chart,
    Volume is the loudness. While Volume is 0 the theremin is silent.

With the mouse
    Press and drag on the pale chart: left/right is pitch, up/down is loudness. Releasing the button
    ends the tone; release with Shift to hold it. Your DAW can record the movements as automation.

MIDI and hand together
    The "MIDI volume" switch at the top. Lever down: key velocity sets the loudness. Lever up: the
    Volume curve does. This way you play exact notes by MIDI and still swell them by hand.


THE CONTROLS
------------
Drag up/down to turn a knob, Shift + drag for fine steps, or use the mouse wheel. Double-click
returns to the default. Rest the mouse on a control for a short explanation, in English or German
depending on your system language. Drag the corner of the window to resize it.

HAND
    Low note   Lowest note, at the left edge of the chart
    Range      How many octaves the chart covers (1 to 6)
    Glide      How long the tone slides from one note to the next
    Snap       Pulls the pitch towards the nearest note of the scale. Fully left: free, as on the original
    The two windows beside it: key and scale for Snap. "Misirlou" is the double harmonic scale
    of the surf classic.

VIBRATO
    Rate       Speed of the vibrato
    Depth      Depth of the vibrato

ENVELOPE
    Attack     How fast the tone swells in
    Release    How long the tone fades out

FILTER (with switch)
    Cutoff     Takes away treble
    Peak       Emphasises the cutoff frequency

OUT
    Output     Overall loudness

TONE
    Wave       Waveform: pure, tube, saw, narrow pulse
    Voice      Singing body, opens up when played louder
    Sub        Adds a tone one octave below
    Drive      Tube overdrive, from warm to brutal

LABORATORY (for experiments)
    Noise      Hiss, hum and crackle
    Drift      The pitch wanders and slips like in a worn device
    Beat       A second transmitter whistling the other way
    Drone      Low drone beneath the playing, on the chosen key

DELAY (with switch)
    Time       Echo time, in song tempo when "Sync" is on
    Repeats    How often the echo repeats
    Mix        Amount of echo

REVERB (with switch)
    Size       Length of the reverb
    Tone       Darker or brighter reverb
    Mix        Amount of reverb

Every knob and switch can be automated in the DAW.


KONTROL S-SERIES MK3 (WINDOWS ONLY)
-----------------------------------
With a Native Instruments Kontrol S49, S61 or S88 MK3 connected, Theremin 53 appears on its
display by itself as soon as it is loaded in the DAW, even while the plugin window is closed. It
needs the software that Native Instruments supplies with the keyboard.

    Knobs          Five pages with the controls of the plugin. The first knob chooses the preset
    4D encoder     Left/right: previous/next preset. Up/down: Low note one octave higher/lower.
                   Turn: Output. Press: back to the preset as it was saved
    Key lights     Root note red, the other notes of the chosen scale green

Several Theremin 53: the keyboard belongs to the one whose window was clicked last. While the
transport stands still it also changes to the one being played. With several DAWs open, the first
one keeps it until no Theremin 53 is loaded there any more.

Recording automation: the DAW treats the knobs like movements of the mouse. REAPER only records
them while the plugin window is open.

The 4D encoder does not respond: the DAW is using the keyboard's second MIDI port itself, for
example for a control surface called "Kontrol". Switch that off there.

No sound when you play: choose "KONTROL S49 MK3" as the MIDI input of the track in the DAW (the
same for S61 and S88), not "MIDIIN2" or "MIDIIN3". Samplitude sometimes sets new tracks to
"MIDIIN3".

Switching it off: put an empty file "no-keyboard.txt" into the folder
%APPDATA%\Vintage63\Theremin 53 . If there are problems, put an empty file "keyboard.log" there and
the plugin writes down what it does with the keyboard.

The control is part of the plugin itself and not limited to certain DAWs. It is meant for every DAW
on Windows that loads VST3 instruments. So far it has been tried with an S49 MK3 in REAPER, Ableton
Live and Samplitude. Reports about others are welcome.

The connection to the display is not officially documented by Native Instruments, and an update of
theirs may disturb it. The sound is never affected.
Theremin 53 is not connected with Native Instruments.


PRESETS
-------
Click the name at the top to open the list, or step through with the arrows. A preset changes the
sound but never Pitch and Volume, so running automation stays intact.

Classic
    Concert Hall 1930   Balanced, singing theremin tone in a hall
    Musical Saw         Almost pure tone with a long fade
    Radio Play          Narrow and hissy, as from a valve radio
    Surf Lead           For surf rock: clear, agile, with a wet spring-like reverb
Sci-fi
    Flying Saucer       High and wobbling, the typical saucer tone
    Martian Lead        Bright and cutting, made for melodies
    Ray Gun             Frantic vibrato for zaps and sirens
    Space Station       Metallic radio signal with wide echoes
Vocal
    Warm Soprano        Soft female voice on ah, opens up when played louder
    Baritone Hum        Low, humming male voice
Ambient
    Cathedral Pad       Broad pad that swells in slowly
    Glass Bowl          Clear and bell-like with a long shimmer
    Arctic Wind         Airy and cold, more wind than tone
Horror and crime
    Haunted Manor       Trembling ghost tone in a long hallway
    Noir Detective      Smoky and low, at the scene by night
    Knife Edge          Shrill, off-key and nervous, for the shock
    Spooky Surf         Surf rock at midnight: wailing, with slapback
Dark
    Doom Siren          Heavy and distorted with a drone beneath
    Chainsaw            Full overdrive, made for riffs
    Swamp Creature      Low, gurgling and sluggish
    Crypt Choir         Dark male choir in a vault
Experiment
    Shortwave           Whistles and hiss between two stations
    Broken Lab          Faulty device, unpredictable
    Substation          Humming transformer, very slow
    Deep Sea            Deep, drifting pad

SAVING YOUR OWN SOUNDS
----------------------
Click "Save", type a name, press Enter. The sound then appears in the list under "My sounds". With
more than four of them, scroll that list with the mouse wheel. Saving under an existing name
replaces the old sound.

REAPER: if your typing does not reach the plugin, open the "+" menu at the top right of the FX window
and turn on "Send all keyboard input to plug-in".

Every sound is a small text file. Copy it to back it up or share it, delete it to remove the sound:
    Windows: %APPDATA%\Vintage63\Theremin 53\Sounds\
    Mac:     ~/Library/Application Support/Vintage63/Theremin 53/Sounds/

Your DAW also stores all settings with the project.


TIPS FOR SURF ROCK
------------------
- "Surf Lead" for melodies, "Spooky Surf" for the eerie tunes.
- Turn up Snap a little and choose the key of the song and the "Misirlou" scale: even freely drawn
  curves then stay in key.
- If the guitar already has plenty of spring reverb, turn down Mix under Reverb.


REQUIREMENTS
------------
Windows: 64-bit Windows 10 or 11 and a program that loads VST3 instruments.
Mac: macOS 10.15 or later and a program that loads VST3 or Audio Units.
The plugin has been tried on Windows in REAPER 7.


LICENCE
-------
Copyright (C) 2026 Vintage63 and contributors

Theremin 53 is free software under the GNU General Public License, version 3 or later
(GPL-3.0-or-later). Anyone may use it, also for commercial music, share it and change it. If you
pass on a changed version, you must publish its source code under the same licence. There is no
warranty. The full text is in LICENSE.txt.

Source code: https://github.com/warspite-ctrl/theremin-53
Third-party parts and their licences: THIRD-PARTY-LICENSES.txt
