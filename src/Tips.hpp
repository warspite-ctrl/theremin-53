// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Vintage63 and contributors
// Theremin 53 - one-line hints shown when the mouse rests on a control
#pragma once
#include "Params.hpp"
struct T53Tip { const char* de; const char* en; };
static constexpr T53Tip kTips[kParamInCount] = {
    { "", "" }, { "", "" },
    { "Tiefster Ton am linken Rand der Spielfläche", "Lowest note, at the left edge of the chart" },
    { "Wie viele Oktaven die Spielfläche umfasst", "How many octaves the chart covers" },
    { "Wie lange der Ton von einer Note zur nächsten gleitet", "How long the tone slides from one note to the next" },
    { "Zieht schiefe Töne zur nächsten Note der Tonleiter", "Pulls the pitch towards the nearest note of the scale" },
    { "Grundton für Snap und Drone", "Key for Snap and Drone" },
    { "Tonleiter für Snap", "Scale for Snap" },
    { "Tempo des Vibratos", "Speed of the vibrato" },
    { "Stärke des Vibratos", "Depth of the vibrato" },
    { "Wie schnell der Ton anschwillt", "How fast the tone swells in" },
    { "Wie lange der Ton ausklingt", "How long the tone fades out" },
    { "Dreht die Höhen ab, der Klang wird dumpfer", "Takes away treble" },
    { "Betont die Frequenz, bei der das Filter einsetzt", "Emphasises the cutoff frequency" },
    { "Gesamtlautstärke", "Overall loudness" },
    { "Wellenform: von rein über Röhre und Säge bis zum schmalen Puls", "Waveform: pure, tube, saw, narrow pulse" },
    { "Singender Klangkörper, öffnet sich bei lautem Spiel", "Singing body, opens up when played louder" },
    { "Zusätzlicher Ton eine Oktave tiefer", "Adds a tone one octave below" },
    { "Röhrenverzerrung, von warm bis brutal", "Tube overdrive, from warm to brutal" },
    { "Rauschen, Netzbrummen und Knistern", "Hiss, hum and crackle" },
    { "Der Ton wandert und rutscht wie bei einem alten Gerät", "The pitch wanders and slips like in a worn device" },
    { "Zweiter Sender, der gegenläufig mitpfeift", "A second transmitter whistling the other way" },
    { "Tiefer Dauerton unter dem Spiel", "Low drone beneath the playing" },
    { "Abstand der Echos, mit Sync im Takt des Songs", "Echo time, in song tempo with Sync" },
    { "Wie oft sich das Echo wiederholt", "How often the echo repeats" },
    { "Anteil des Echos", "Amount of echo" },
    { "Länge des Halls", "Length of the reverb" },
    { "Dunkler oder heller Hall", "Darker or brighter reverb" },
    { "Anteil des Halls", "Amount of reverb" },
    { "Filter an oder aus", "Filter on or off" }, { "Delay an oder aus", "Delay on or off" },
    { "Echos im Takt des Songs", "Echoes in song tempo" }, { "Hall an oder aus", "Reverb on or off" },
    { "Oben: Bei MIDI-Noten bestimmt die Volume-Kurve die Lautstärke. Unten: der Tastenanschlag", "Up: the Volume curve sets the loudness of MIDI notes. Down: key velocity does" },
};
static constexpr T53Tip kChartTip = { "Drücken und ziehen: links/rechts Tonhöhe, hoch/runter Lautstärke. Mit Umschalt loslassen hält den Ton", "Press and drag: left/right pitch, up/down volume. Release with Shift to hold the tone" };
