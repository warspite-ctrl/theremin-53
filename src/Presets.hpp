// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Vintage63 and contributors
// Theremin 53 - factory presets. The hands (Pitch, Volume) are never touched by a preset.
#pragma once
#include "Params.hpp"

enum T53Group : uint8_t { gClassic, gSciFi, gVocal, gAmbient, gHorror, gDark, gExperiment, kNumGroups };
static constexpr const char* kGroupNames[2][kNumGroups] = {
    { "Classic", "Sci-fi", "Vocal", "Ambient", "Horror and crime", "Dark", "Experiment" },
    { "Klassisch", "Sci-Fi", "Vocal", "Ambient", "Horror und Krimi", "Düster", "Experiment" } };

struct T53Preset {
    const char* name;
    T53Group group;
    const char* de; const char* en; // one line shown in the preset list
    // low, range, glide, snap, key, scale, vibRate, vibDepth, attack, release, cutoff, peak, output,
    // wave, voice, sub, drive, noise, drift, beat, drone,
    // delTime, delFb, delMix, revSize, revTone, revMix, filterOn, delayOn, sync, reverbOn, midiVol
    float v[kParamInCount - 2];
};

static constexpr T53Preset kPresets[] = {
 { "Concert Hall 1930", gClassic, "Ausgewogener, singender Theremin-Ton im Saal", "Balanced, singing theremin tone in a hall",
   { 48,3,120,0,0,0, 5.6f,32,70,220, 6500,.10f, 0.1f, .33f,.45f,0,.08f, .03f,.08f,0,0, 380,.25f,.08f, 2.9f,.45f,.30f, 1,1,0,1,0 } },
 { "Musical Saw", gClassic, "Fast reiner Ton, klingt lange nach", "Almost pure tone with a long fade",
   { 60,2,90,0,0,0, 5.2f,46,130,900, 7500,.05f, -0.5f, .04f,.0f,0,.02f, .10f,.10f,0,0, 380,.2f,.05f, 2.2f,.62f,.28f, 1,0,0,1,0 } },
 { "Radio Play", gClassic, "Schmal und rauschig wie aus dem Röhrenradio", "Narrow and hissy, as from a valve radio",
   { 48,3,110,0,0,0, 6.0f,40,50,180, 2600,.32f, 1.3f, .42f,.60f,0,.30f, .22f,.16f,0,0, 120,.2f,.10f, 1.1f,.35f,.18f, 1,1,0,1,0 } },

 { "Surf Lead", gClassic, "Für Surf-Rock: klar, wendig, mit nassem Federhall-Charakter", "For surf rock: clear, agile, with a wet spring-like reverb",
   { 52,3,75,0,4,7, 6.0f,30,12,240, 5600,.20f, 0.9f, .45f,.18f,0,.24f, .02f,.05f,0,0, 128,.16f,.20f, 2.1f,.78f,.42f, 1,1,0,1,0 } },

 { "Flying Saucer", gSciFi, "Hoch und wabernd, der typische Ufo-Ton", "High and wobbling, the typical saucer tone",
   { 60,3,190,0,0,0, 7.2f,95,40,350, 9000,.12f, 0.6f, .10f,.10f,0,.10f, .05f,.12f,0,0, 290,.45f,.24f, 3.6f,.60f,.34f, 1,1,0,1,0 } },
 { "Martian Lead", gSciFi, "Hell und durchsetzungsfähig, für Melodien", "Bright and cutting, made for melodies",
   { 48,3,70,0,0,0, 6.2f,36,8,160, 3400,.62f, 3.7f, .92f,.0f,.18f,.34f, .02f,.06f,0,0, 310,.38f,.22f, 1.8f,.70f,.20f, 1,1,0,1,0 } },
 { "Ray Gun", gSciFi, "Rasend schnelles Vibrato, für Schüsse und Sirenen", "Frantic vibrato for zaps and sirens",
   { 48,5,18,0,0,0, 12.f,200,2,240, 5200,.70f, 2.6f, .72f,.0f,0,.42f, .04f,.0f,.12f,0, 95,.62f,.34f, 1.3f,.75f,.16f, 1,1,0,1,0 } },
 { "Space Station", gSciFi, "Metallisches Funksignal mit weiten Echos", "Metallic radio signal with wide echoes",
   { 48,3,45,.8f,2,6, 3.0f,8,12,700, 6800,.42f, 1.8f, .22f,.0f,0,.12f, .06f,.05f,.85f,0, 450,.60f,.38f, 5.5f,.72f,.34f, 1,1,0,1,0 } },

 { "Warm Soprano", gVocal, "Weiche Frauenstimme auf Ah, öffnet sich bei lautem Spiel", "Soft female voice on ah, opens up when played louder",
   { 57,2,150,0,0,0, 5.4f,42,110,320, 5200,.06f, -2.1f, .46f,.92f,0,.10f, .07f,.07f,0,0, 380,.2f,.06f, 3.2f,.50f,.32f, 1,1,0,1,0 } },
 { "Baritone Hum", gVocal, "Tiefe, gesummte Männerstimme", "Low, humming male voice",
   { 36,2,170,0,0,0, 4.7f,30,150,380, 1300,.10f, 5.6f, .58f,1.f,.12f,.14f, .06f,.09f,0,0, 380,.2f,.05f, 2.4f,.34f,.26f, 1,1,0,1,0 } },

 { "Cathedral Pad", gAmbient, "Breite Fläche, schwillt langsam an", "Broad pad that swells in slowly",
   { 48,3,480,0,0,0, 3.6f,16,1600,4200, 2600,.08f, -3.1f, .52f,.45f,.30f,.05f, .04f,.10f,0,.12f, 720,.52f,.30f, 12.5f,.46f,.72f, 1,1,0,1,0 } },
 { "Glass Bowl", gAmbient, "Klar und glockig, mit langem Schimmer", "Clear and bell-like with a long shimmer",
   { 72,3,14,0,0,0, 2.6f,8,6,3200, 14000,.05f, -5.4f, .02f,.0f,0,.0f, .02f,.06f,.30f,0, 610,.62f,.36f, 11.f,.92f,.66f, 1,1,0,1,0 } },
 { "Arctic Wind", gAmbient, "Luftig und kalt, mehr Wind als Ton", "Airy and cold, more wind than tone",
   { 48,3,900,0,9,2, 1.1f,38,1300,3600, 3800,.30f, 0.2f, .06f,.25f,0,.04f, .84f,.42f,0,.06f, 980,.50f,.26f, 9.5f,.62f,.60f, 1,1,0,1,0 } },

 { "Haunted Manor", gHorror, "Zitternder Geisterton im langen Flur", "Trembling ghost tone in a long hallway",
   { 57,3,330,0,9,3, 6.8f,78,240,900, 3600,.22f, -0.4f, .16f,.35f,0,.08f, .14f,.34f,0,0, 430,.50f,.24f, 7.0f,.40f,.52f, 1,1,0,1,0 } },
 { "Noir Detective", gHorror, "Rauchig und tief, nachts am Tatort", "Smoky and low, at the scene by night",
   { 41,2,240,0,2,3, 4.4f,34,90,420, 1050,.24f, 2.3f, .50f,.55f,.22f,.32f, .16f,.12f,0,0, 290,.30f,.12f, 1.9f,.22f,.28f, 1,1,0,1,0 } },
 { "Knife Edge", gHorror, "Schrill, schief und nervös, für den Schockmoment", "Shrill, off-key and nervous, for the shock",
   { 60,3,25,0,4,4, 10.5f,62,4,500, 8200,.50f, 4.4f, .80f,.10f,0,.48f, .12f,.62f,.42f,.12f, 140,.45f,.18f, 4.6f,.70f,.36f, 1,1,0,1,0 } },

 { "Spooky Surf", gHorror, "Surf-Rock um Mitternacht: jammernd, mit Slapback", "Surf rock at midnight: wailing, with slapback",
   { 57,3,210,0,4,7, 6.8f,74,60,480, 4400,.26f, 0.5f, .22f,.20f,0,.16f, .05f,.14f,0,0, 165,.30f,.28f, 3.3f,.66f,.48f, 1,1,0,1,0 } },

 { "Doom Siren", gDark, "Schwer und verzerrt, mit Ton darunter", "Heavy and distorted with a drone beneath",
   { 36,3,260,0,4,2, 4.6f,28,60,500, 2900,.28f, -0.8f, .62f,.20f,.65f,.62f, .05f,.14f,0,.20f, 480,.35f,.14f, 5.0f,.30f,.26f, 1,1,0,1,0 } },
 { "Chainsaw", gDark, "Volle Verzerrung, für Riffs", "Full overdrive, made for riffs",
   { 36,3,60,0,4,4, 6.4f,24,10,120, 9500,.10f, -1.9f, .74f,.22f,.35f,.95f, .10f,.18f,0,0, 260,.25f,.08f, 1.4f,.40f,.12f, 1,1,0,1,0 } },
 { "Swamp Creature", gDark, "Tief, gurgelnd und träge", "Low, gurgling and sluggish",
   { 28,2,320,0,4,2, 3.2f,60,90,600, 900,.55f, 0.2f, .70f,.85f,.80f,.45f, .16f,.35f,0,.15f, 520,.40f,.16f, 4.2f,.18f,.24f, 1,1,0,1,0 } },
 { "Crypt Choir", gDark, "Dunkler Männerchor im Gewölbe", "Dark male choir in a vault",
   { 36,3,220,.6f,4,3, 4.8f,26,420,1800, 1900,.12f, -0.9f, .50f,1.f,.35f,.18f, .12f,.12f,0,.30f, 640,.40f,.16f, 9.5f,.22f,.48f, 1,1,0,1,0 } },

 { "Shortwave", gExperiment, "Pfeifen und Rauschen zwischen zwei Sendern", "Whistles and hiss between two stations",
   { 48,4,140,0,0,0, 5.0f,14,30,260, 3200,.30f, 1.2f, .30f,.0f,0,.25f, .45f,.35f,.70f,0, 330,.50f,.24f, 2.4f,.55f,.22f, 1,1,0,1,0 } },
 { "Broken Lab", gExperiment, "Defektes Gerät, unberechenbar", "Faulty device, unpredictable",
   { 36,5,30,0,0,6, 9.5f,130,5,400, 7000,.45f, 4.7f, .85f,.30f,.20f,.55f, .30f,.90f,.45f,0, 170,.68f,.32f, 3.2f,.60f,.26f, 1,1,0,1,0 } },
 { "Substation", gExperiment, "Brummender Trafo, sehr langsam", "Humming transformer, very slow",
   { 28,3,400,0,7,2, 2.2f,10,700,2600, 1300,.40f, -2.1f, .55f,.15f,.50f,.50f, .28f,.25f,.30f,.80f, 750,.55f,.24f, 7.5f,.25f,.36f, 1,1,0,1,0 } },
 { "Deep Sea", gExperiment, "Tiefe, treibende Fläche", "Deep, drifting pad",
   { 36,4,700,0,2,5, 1.4f,34,1100,3800, 1500,.35f, -0.3f, .16f,.55f,.25f,.06f, .16f,.30f,.12f,.35f, 900,.66f,.34f, 12.f,.30f,.58f, 1,1,0,1,0 } },
};
static constexpr uint32_t kNumPresets = sizeof(kPresets) / sizeof(kPresets[0]);
