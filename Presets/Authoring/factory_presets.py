"""ZYGOTE SPECTRAIR factory preset authoring.

Each preset is designed for one purpose: a category base (what that kind of source needs) plus the
changes that make the preset's goal, with its own description, intended source, objective, mode,
intensity, limitations and usage notes. Values are in each parameter's natural unit (0..1 for the
percentages, ms, Hz, dB); choices by name. Parameters a preset does not set take their defaults
when it loads. Run:  .venv/Scripts/python.exe Presets/Authoring/factory_presets.py
Every file is checked by the plug-in test suite (schema, ranges, uniqueness) and rendered on
matching synthetic material by Research/Experiments/v01_validation.py.
"""
from __future__ import annotations

import json
import re
from pathlib import Path

OUT = Path(__file__).resolve().parents[1] / "Factory"

RANGES = {
    "depth": (0, 1), "sensitivity": (0, 1), "detail": (0, 1), "selectivity": (0, 1), "attack": (0.5, 100), "release": (10, 1000),
    "maxCut": (0, 24), "lowHz": (20, 8000), "highHz": (200, 20000), "tilt": (-6, 6), "deEss": (0, 1),
    "midAir": (0, 1), "highAir": (0, 1), "density": (0, 1), "excitation": (0, 1), "ceiling": (0, 12), "dynamicEnhance": (0, 1),
    "budget": (0, 1), "character": (0, 1), "transientProtection": (0, 1), "sibilanceProtection": (0, 1), "amount": (0, 1),
    "link": (0, 1), "scAmount": (0, 1), "scHp": (20, 2000), "scLp": (1000, 20000), "mix": (0, 1), "output": (-24, 24), "drive": (-24, 24),
}
CHOICES = {
    "mode": ["Spectral Control", "Spectral Enhance", "Hybrid Intelligence", "Vocal Integrity", "Instrument", "Mix Bus", "Creative Spectral"],
    "detection": ["Soft", "Hard"], "stereoMode": ["Left/Right", "Mid/Side"], "scMode": ["Off", "Key", "Unmask"],
}
INTENSITY = ("Gentle", "Moderate", "Strong", "Extreme")

VOCAL = dict(mode="Vocal Integrity", depth=0.45, sensitivity=0.5, detail=0.55, selectivity=0.5, attack=6, release=110, maxCut=10,
             lowHz=120, highHz=16000, character=0.7, sibilanceProtection=0.75, transientProtection=0.5, budget=0.55)
INSTR = dict(mode="Instrument", depth=0.45, sensitivity=0.5, detail=0.5, selectivity=0.55, attack=8, release=130, maxCut=10,
             character=0.45, transientProtection=0.55, budget=0.6)
DRUMS = dict(mode="Instrument", depth=0.4, sensitivity=0.5, detail=0.45, selectivity=0.7, attack=12, release=90, maxCut=9,
             character=0.4, transientProtection=0.85, budget=0.6)
BUS = dict(mode="Mix Bus", depth=0.25, sensitivity=0.45, detail=0.4, selectivity=0.7, attack=15, release=200, maxCut=4,
           ceiling=2.5, character=0.6, transientProtection=0.7, budget=0.35)
HYB = "Hybrid Intelligence"
ENH = "Spectral Enhance"

SOURCES = {
    "Vocal": "lead or backing vocals (sung or spoken), close-miked",
    "Guitar": "electric or acoustic guitar tracks",
    "Keys": "piano and keyboards",
    "Orchestral": "string and brass sections or solo instruments",
    "Synth": "synthesisers and pads",
    "Bass": "bass guitar or synth bass",
    "Drums": "drum tracks and percussion",
    "Bus": "group buses and full mixes",
    "Design": "sound design material and creative processing",
    "Repair": "recordings that need corrective support before restoration tools",
}

# (category, source family, base, [(name, intensity 0..3, objective, overrides, limitation or None), ...])
CATEGORIES = [
    ("Vocal - Natural Clarity", "Vocal", VOCAL, [
        ("Clear Lead Vocal", 1, "Removes the occasional resonant edge of a lead vocal while keeping its tone", dict(), None),
        ("Gentle Vocal Polish", 0, "Very light resonance control for vocals that are already good", dict(depth=0.3, sensitivity=0.4), None),
        ("Clarity Without Thinning", 1, "Controls upper-mid build-ups but protects the body and formants", dict(character=0.85, lowHz=300), None),
        ("Steady Mic Resonance", 1, "Targets a resonance that stays at one frequency (microphone or room)", dict(selectivity=0.85, detail=0.7), "Moving resonances are left to the lower-selectivity presets"),
        ("Open Vocal", 1, "Resonance control plus a little high air for an open top end", dict(highAir=0.25, mode=HYB), None),
        ("Clarity for Dense Mixes", 2, "Firmer control of upper-mid peaks so the vocal sits in a busy arrangement", dict(depth=0.6, sensitivity=0.6, maxCut=12), None),
        ("Natural Clarity Plus Air", 1, "Coordinated control and air: lift is withheld where peaks are reduced", dict(mode=HYB, midAir=0.15, highAir=0.3, density=0.1), None),
    ]),
    ("Vocal - Harshness Control", "Vocal", VOCAL, [
        ("De-Harsh Vocal", 1, "Smooths harsh 2-6 kHz peaks of an edgy vocal", dict(depth=0.55, lowHz=1500, highHz=9000), None),
        ("Upper-Mid Tamer", 1, "Focuses on the 2-5 kHz presence region where harshness usually sits", dict(lowHz=1800, highHz=6000, tilt=1.0), None),
        ("Belting Edge Control", 2, "Fast control of peaks that appear only on loud, pushed notes", dict(depth=0.65, selectivity=0.3, attack=3, release=80), "Very fast settings can soften consonant attacks: raise Transient Protection if needed"),
        ("Bright Mic Taming", 2, "For bright condenser microphones that exaggerate the upper mids", dict(depth=0.6, sensitivity=0.6, tilt=1.5, lowHz=1000), None),
        ("Harshness Clamp", 3, "Strong, wide control of a very harsh source", dict(depth=0.85, sensitivity=0.75, maxCut=16, detail=0.35), "Can dull the vocal if overused: compare with Gain Match on"),
        ("Soft Harshness Smoother", 0, "Light smoothing that keeps the vocal's bite", dict(depth=0.3, sensitivity=0.45, lowHz=1500), None),
        ("Nasal Honk Control", 1, "Targets nasal resonances around 800 Hz - 1.5 kHz", dict(lowHz=600, highHz=2000, detail=0.6, character=0.55), None),
    ]),
    ("Vocal - Air & Presence", "Vocal", VOCAL, [
        ("Airy Vocal", 1, "Adds high air that follows the level: quiet detail lifts more than loud peaks", dict(mode=ENH, depth=0.0, highAir=0.45, midAir=0.1), None),
        ("Presence Lift", 1, "Brings the vocal forward with a dynamic lift around 5 kHz", dict(mode=ENH, depth=0.0, midAir=0.45, highAir=0.1), None),
        ("Air With Control", 1, "Air on top, resonance control below, coordinated", dict(mode=HYB, highAir=0.4, midAir=0.15, depth=0.4), None),
        ("Breathy Air", 2, "More air for intimate, breathy vocals, with sibilance protection", dict(mode=ENH, depth=0.0, highAir=0.6, sibilanceProtection=0.9, dynamicEnhance=0.85), "Lifts breaths as well as air: use with care on noisy recordings"),
        ("Harmonic Sheen", 1, "A little band-limited harmonic content above 3 kHz for sheen", dict(mode=ENH, depth=0.0, density=0.3, excitation=0.45, highAir=0.2), None),
        ("Air for Dark Recordings", 2, "Reconstructs presence and air on dull recordings", dict(mode=ENH, depth=0.0, midAir=0.35, highAir=0.55, density=0.35, ceiling=8), None),
        ("Subtle Presence", 0, "Small presence and air lift for finished vocals", dict(mode=ENH, depth=0.0, midAir=0.2, highAir=0.2, ceiling=4), None),
    ]),
    ("Vocal - De-Essing Support", "Vocal", VOCAL, [
        ("Sibilance Support", 1, "Sibilance-sensitive reduction of loud esses, with gentle resonance control", dict(deEss=0.5, depth=0.35), "Not a full de-esser: pair with a dedicated de-esser for extreme sibilance"),
        ("Soft Esses", 0, "Light reduction of sibilant peaks", dict(deEss=0.3, depth=0.25), None),
        ("Strong Sibilance Control", 2, "Firm reduction of piercing esses", dict(deEss=0.85, depth=0.4, maxCut=12), "May dull very bright, wanted fricatives"),
        ("Esses and Harshness", 2, "Sibilance and upper-mid harshness together", dict(deEss=0.6, depth=0.6, lowHz=1500, highHz=12000), None),
        ("Lisp-Safe Sibilance", 1, "Reduces only clearly sibilant frames and protects the rest", dict(deEss=0.45, depth=0.2, character=0.85), None),
        ("Bright Vocal Esses", 1, "For bright pop vocals with prominent esses", dict(deEss=0.6, depth=0.35, tilt=1.0), None),
        ("Sibilance Before Air", 1, "Controls esses so that added air does not exaggerate them", dict(mode=HYB, deEss=0.55, highAir=0.3, sibilanceProtection=0.95), None),
    ]),
    ("Vocal - Intimate", "Vocal", VOCAL, [
        ("Intimate Close Vocal", 1, "Keeps the closeness of a whispered or soft vocal while removing resonances", dict(depth=0.4, character=0.85, lowHz=180), None),
        ("Soft Close Mic", 0, "Very light control for soft, close singing", dict(depth=0.25, sensitivity=0.4, character=0.9), None),
        ("Whisper Air", 1, "Air for whispered parts without lifting noise", dict(mode=ENH, depth=0.0, highAir=0.4, dynamicEnhance=0.9), "Very noisy recordings: lower High Air"),
        ("Proximity Smoother", 1, "Controls low-mid resonances of close-miked voices", dict(lowHz=150, highHz=1200, depth=0.5, detail=0.4), None),
        ("Breath and Detail", 1, "Gentle control with a touch of detail lift", dict(mode=HYB, depth=0.35, highAir=0.25, midAir=0.1), None),
        ("Late Night Vocal", 0, "Warm, smooth and close: soft resonance control, no lift", dict(depth=0.35, sensitivity=0.4, tilt=0.5), None),
        ("Intimate Sheen", 1, "Close vocal with a faint harmonic sheen", dict(mode=HYB, depth=0.3, density=0.2, excitation=0.35, highAir=0.2), None),
    ]),
    ("Vocal - Bright Pop", "Vocal", VOCAL, [
        ("Pop Lead Polish", 1, "Controlled upper mids and lifted air for modern pop leads", dict(mode=HYB, depth=0.5, highAir=0.4, midAir=0.2, density=0.15), None),
        ("Glossy Pop Vocal", 2, "Bright and glossy with harmonics, sibilance protected", dict(mode=HYB, depth=0.5, highAir=0.55, density=0.35, sibilanceProtection=0.9), "Can sound too bright on already bright voices: the engine reduces lift automatically, still check"),
        ("Radio Ready Vocal", 2, "Firm resonance control plus presence for dense productions", dict(mode=HYB, depth=0.65, sensitivity=0.6, midAir=0.3, highAir=0.35), None),
        ("Pop Backing Vocals", 1, "Smooth, bright backing vocals that do not fight the lead", dict(mode=HYB, depth=0.55, highAir=0.3, character=0.5), None),
        ("Bright and Smooth", 1, "Air without harshness: lift on top, control in the upper mids", dict(mode=HYB, depth=0.5, lowHz=1500, highAir=0.45), None),
        ("Pop Air Max", 3, "Maximum air for a strongly stylised top end", dict(mode=HYB, depth=0.45, highAir=0.8, midAir=0.3, density=0.45, ceiling=9, budget=0.8), "Stylised: compare at matched loudness"),
        ("Pop Presence", 1, "Forward presence for pop vocals", dict(mode=HYB, depth=0.4, midAir=0.45), None),
    ]),
    ("Vocal - Dark Voice", "Vocal", VOCAL, [
        ("Dark Voice Opener", 2, "Opens a dark voice with presence and air, gentle control below", dict(mode=HYB, depth=0.3, midAir=0.4, highAir=0.45, density=0.25), None),
        ("Low Voice Clarity", 1, "Controls boomy low-mid resonances of deep voices", dict(lowHz=100, highHz=900, depth=0.5, detail=0.45), None),
        ("Baritone Definition", 1, "Definition for baritone voices without thinning", dict(mode=HYB, depth=0.4, lowHz=150, highHz=3000, midAir=0.25), None),
        ("Dull Mic Rescue", 2, "Reconstructs top end on a dull microphone or recording", dict(mode=ENH, depth=0.0, midAir=0.4, highAir=0.55, density=0.45, ceiling=9), "Cannot recover content that was never recorded: harmonics are generated from what is there"),
        ("Warm but Clear", 1, "Keeps warmth, adds clarity", dict(mode=HYB, depth=0.35, midAir=0.3, character=0.8), None),
        ("Deep Voice Smoother", 0, "Light low-mid smoothing for deep voices", dict(lowHz=100, highHz=1500, depth=0.3), None),
        ("Dark Voice Sheen", 1, "Harmonic sheen for dark timbres", dict(mode=ENH, depth=0.0, density=0.4, excitation=0.55, highAir=0.25), None),
    ]),
    ("Vocal - Spoken Word", "Vocal", VOCAL, [
        ("Spoken Word Clarity", 1, "Clear, natural speech: resonance control with character protection", dict(depth=0.45, lowHz=150, highHz=12000), None),
        ("Audiobook Smooth", 0, "Gentle, fatigue-free speech for long listening", dict(depth=0.35, sensitivity=0.45, deEss=0.25), None),
        ("Narration Presence", 1, "Presence for narration with controlled harshness", dict(mode=HYB, depth=0.45, midAir=0.3), None),
        ("Voice-Over Polish", 2, "Firm control for hot voice-over recordings", dict(depth=0.6, sensitivity=0.6, drive=3.0, deEss=0.3), None),
        ("Room Resonance Control", 2, "Targets steady room resonances in speech", dict(selectivity=0.85, detail=0.65, depth=0.6, lowHz=100, highHz=3000), "Cannot remove reverberation, only steady resonant peaks"),
        ("Speech Intelligibility", 1, "Clarity in the consonant region without harshness", dict(mode=HYB, depth=0.4, midAir=0.35, sibilanceProtection=0.9), None),
        ("Soft Spoken", 0, "Very light control for soft speech", dict(depth=0.25, sensitivity=0.4), None),
    ]),
    ("Vocal - Broadcast", "Vocal", VOCAL, [
        ("Broadcast Voice", 2, "Consistent, controlled broadcast voice with presence", dict(mode=HYB, depth=0.6, sensitivity=0.55, midAir=0.25, deEss=0.35), None),
        ("Radio Presenter", 2, "Firm upper-mid control and forward presence", dict(mode=HYB, depth=0.65, midAir=0.35, tilt=0.5), None),
        ("Broadcast Live", 1, "For live use: choose the Low Latency quality mode with this preset", dict(depth=0.5, detail=0.4), "Low Latency mode has coarse low-frequency resolution: resonance control acts mostly above 1 kHz"),
        ("News Read", 1, "Neutral, intelligible news reading", dict(depth=0.45, character=0.75, deEss=0.3), None),
        ("Sports Commentary", 2, "Controls shouted peaks of excited commentary", dict(depth=0.65, selectivity=0.3, attack=3, deEss=0.4), None),
        ("Broadcast Air", 1, "Broadcast voice with a gentle air lift", dict(mode=HYB, depth=0.5, highAir=0.3), None),
        ("Phone-In Guest Helper", 2, "Smooths harsh, band-limited caller audio", dict(depth=0.6, lowHz=300, highHz=3800, detail=0.4), "Cannot restore missing bandwidth"),
    ]),
    ("Vocal - Podcast", "Vocal", VOCAL, [
        ("Podcast Host", 1, "Natural podcast voice with controlled resonances and esses", dict(depth=0.5, deEss=0.3, lowHz=120), None),
        ("Podcast Guest Match", 1, "Smooths a guest microphone's resonances", dict(depth=0.55, selectivity=0.75, detail=0.6), None),
        ("USB Mic Fixer", 2, "Controls the harsh peaks typical of inexpensive microphones", dict(depth=0.65, sensitivity=0.6, lowHz=800, tilt=1.0), None),
        ("Podcast Presence", 1, "Presence and clarity for podcast speech", dict(mode=HYB, depth=0.45, midAir=0.3), None),
        ("Untreated Room Help", 2, "Steady resonance control for speech recorded in untreated rooms", dict(selectivity=0.85, depth=0.6, lowHz=100, highHz=4000), "Reverberation stays: only steady resonant peaks are reduced"),
        ("Podcast Soft Touch", 0, "Minimal processing for well-recorded podcasts", dict(depth=0.3, sensitivity=0.4), None),
        ("Interview Pair", 1, "Two voices on one track: linked, moderate control", dict(depth=0.5, link=1.0, character=0.75), None),
    ]),
    ("Vocal - Aggressive", "Vocal", VOCAL, [
        ("Rock Vocal Edge Control", 2, "Controls the edge of shouted rock vocals but keeps the aggression", dict(depth=0.6, selectivity=0.35, character=0.55), None),
        ("Rap Vocal Clarity", 1, "Clear, forward rap vocals with controlled harshness", dict(mode=HYB, depth=0.5, midAir=0.3, deEss=0.35), None),
        ("Metal Scream Tamer", 3, "Strong control of piercing peaks in screamed vocals", dict(depth=0.85, sensitivity=0.75, maxCut=15, selectivity=0.25, attack=2), "Screams are noise-like: only clear peaks are reduced"),
        ("Gritty but Smooth", 2, "Keeps grit, removes fizz", dict(depth=0.55, lowHz=2500, highHz=10000, character=0.5), None),
        ("Aggressive Presence", 2, "Forward, aggressive presence", dict(mode=HYB, depth=0.45, midAir=0.45, density=0.25), None),
        ("Shout Peaks", 2, "Fast control of shouted peaks", dict(depth=0.7, attack=2, release=70, selectivity=0.25), None),
        ("Punk Vocal", 1, "Loose control that keeps the rawness", dict(depth=0.4, character=0.45), None),
    ]),
    ("Vocal - Soft & Smooth", "Vocal", VOCAL, [
        ("Silky Vocal", 1, "Smooth, silky vocal tone without dullness", dict(depth=0.5, sensitivity=0.55, highAir=0.2, mode=HYB), None),
        ("Smooth Ballad", 1, "Ballad vocals: smooth peaks, protected character", dict(depth=0.45, character=0.85, release=180), None),
        ("Velvet Top", 1, "Softens the top end gently", dict(depth=0.45, lowHz=4000, highHz=16000, tilt=1.5), None),
        ("Jazz Vocal", 0, "Light, transparent control for jazz singers", dict(depth=0.3, sensitivity=0.4, character=0.9), None),
        ("Smooth and Airy", 1, "Smooth upper mids with gentle air", dict(mode=HYB, depth=0.45, highAir=0.35, midAir=0.0), None),
        ("Soft Resonance Blanket", 2, "Broad, soft resonance control", dict(depth=0.6, detail=0.25, sensitivity=0.55), "Broad settings can reduce presence: compare at matched loudness"),
        ("Lullaby", 0, "Very gentle smoothing for quiet, soft singing", dict(depth=0.25, sensitivity=0.4, release=220), None),
    ]),
    ("Vocal - High Detail", "Vocal", VOCAL, [
        ("Detail Vocal", 1, "Narrow, precise resonance control with added detail", dict(mode=HYB, depth=0.45, detail=0.85, highAir=0.3), None),
        ("Surgical Vocal Peaks", 2, "Narrow and selective: only clear, stationary peaks", dict(depth=0.7, detail=0.9, selectivity=0.85), "Moving peaks are left alone by design"),
        ("Hi-Fi Vocal", 1, "Transparent control with a clean air lift", dict(mode=HYB, depth=0.35, detail=0.75, highAir=0.35, ceiling=5), None),
        ("Studio Detail", 1, "Detail and presence for studio vocals", dict(mode=HYB, depth=0.4, midAir=0.25, highAir=0.3, detail=0.7), None),
        ("Precision Clean", 2, "High-resolution control (best with the High Quality or Ultra mode)", dict(depth=0.6, detail=0.85, selectivity=0.7), None),
        ("Detail Without Harshness", 1, "Detail lift with sibilance and harshness protection", dict(mode=HYB, depth=0.45, highAir=0.35, sibilanceProtection=0.9, lowHz=1500), None),
        ("Crystal Vocal", 2, "Bright, crystal-clear stylised top end", dict(mode=HYB, depth=0.5, highAir=0.6, density=0.3, detail=0.8), "Stylised"),
    ]),
    ("Guitar - Acoustic", "Guitar", INSTR, [
        ("Acoustic Guitar Clarity", 1, "Controls body resonances and string harshness of acoustic guitar", dict(depth=0.5, lowHz=100), None),
        ("Boomy Acoustic Fix", 2, "Targets the boomy body resonance (around 100-250 Hz)", dict(lowHz=70, highHz=400, depth=0.65, selectivity=0.75), None),
        ("Strummed Acoustic Smooth", 1, "Smooths strummed acoustic guitar without losing the attack", dict(depth=0.45, transientProtection=0.8), None),
        ("Fingerpicked Detail", 1, "Detail and air for fingerpicked guitar", dict(mode=HYB, depth=0.35, highAir=0.35, detail=0.7), None),
        ("Piezo Quack Control", 2, "Controls the harsh mid peaks of piezo pickups", dict(depth=0.7, lowHz=500, highHz=4000, sensitivity=0.65), None),
        ("Acoustic Sparkle", 1, "Air and harmonic sparkle on top", dict(mode=ENH, depth=0.0, highAir=0.45, density=0.3), None),
        ("Acoustic in the Mix", 1, "Firmer control so the acoustic fits a band mix", dict(depth=0.55, selectivity=0.5, maxCut=12), None),
    ]),
    ("Guitar - Electric", "Guitar", INSTR, [
        ("Clean Electric Smooth", 1, "Smooths clean electric guitar peaks", dict(depth=0.45), None),
        ("Single-Coil Ice Pick", 2, "Controls the harsh peaks of bright single-coil pickups", dict(depth=0.65, lowHz=1500, highHz=6000), None),
        ("Funk Guitar Bite", 1, "Keeps the bite, controls the harshness of funk guitar", dict(depth=0.45, transientProtection=0.85, selectivity=0.4), None),
        ("Jazz Guitar Warmth", 0, "Light control for warm jazz guitar", dict(depth=0.3, sensitivity=0.4, character=0.7), None),
        ("Electric Presence", 1, "Presence lift for clean electric guitar", dict(mode=HYB, depth=0.4, midAir=0.35), None),
        ("Chime Control", 1, "Controls chimey resonances without dulling", dict(depth=0.5, detail=0.7, selectivity=0.7), None),
        ("Electric Air", 1, "Air for clean electric guitars", dict(mode=ENH, depth=0.0, highAir=0.4), None),
    ]),
    ("Guitar - Distorted", "Guitar", INSTR, [
        ("Distorted Guitar Fizz Control", 2, "Removes fizz and harsh peaks of high-gain guitar", dict(depth=0.65, lowHz=2500, highHz=12000, sensitivity=0.6), None),
        ("High-Gain Smoother", 2, "Smooth, tight high-gain tone", dict(depth=0.6, selectivity=0.5, character=0.35), None),
        ("Rhythm Wall Control", 1, "Controls build-ups in double-tracked rhythm guitars", dict(depth=0.5, link=1.0, selectivity=0.6), None),
        ("Lead Guitar Smooth", 1, "Smooths a distorted lead without losing its presence", dict(depth=0.5, midAir=0.15, mode=HYB), None),
        ("Fuzz Tamer", 2, "Controls harsh fuzz resonances", dict(depth=0.65, detail=0.4, sensitivity=0.6), None),
        ("Crunch Control", 1, "Light control for crunch tones", dict(depth=0.4), None),
        ("Metal Guitar Precision", 3, "Strong, precise control for modern metal guitars", dict(depth=0.8, detail=0.75, sensitivity=0.7, maxCut=14), "Strong: compare at matched loudness"),
    ]),
    ("Guitar - Amp Resonance", "Guitar", INSTR, [
        ("Cabinet Resonance Control", 2, "Targets steady speaker-cabinet resonances", dict(selectivity=0.85, detail=0.65, depth=0.65), None),
        ("Amp Honk Fix", 2, "Controls honky mid resonances of the amp and cabinet", dict(lowHz=500, highHz=2000, depth=0.65, selectivity=0.75), None),
        ("Low Cab Boom", 1, "Controls low-frequency cabinet boom", dict(lowHz=60, highHz=300, depth=0.55, selectivity=0.8), None),
        ("Mic Placement Fixer", 2, "Smooths comb-like peaks from close cabinet miking", dict(depth=0.6, detail=0.5, selectivity=0.7), "Cannot fix phase problems between microphones"),
        ("Room Mic Resonance", 1, "Controls room resonances on guitar room microphones", dict(selectivity=0.85, depth=0.5, lowHz=80, highHz=1500), None),
        ("Speaker Breakup Smoother", 1, "Smooths harsh speaker breakup", dict(lowHz=2000, highHz=8000, depth=0.5), None),
        ("Amp Sim Smoother", 2, "Smooths the static peaks of amp simulators", dict(selectivity=0.8, depth=0.6, detail=0.7), None),
    ]),
    ("Piano", "Keys", INSTR, [
        ("Piano Clarity", 1, "Controls resonant notes and harsh hammer peaks", dict(depth=0.45, character=0.6, transientProtection=0.7), None),
        ("Upright Piano Fix", 2, "Controls the boxy resonances of upright pianos", dict(depth=0.6, lowHz=150, highHz=1500, selectivity=0.75), None),
        ("Bright Piano Smooth", 1, "Smooths a bright, edgy piano", dict(depth=0.5, lowHz=1500, tilt=1.0), None),
        ("Piano Air", 1, "Air and detail for piano", dict(mode=ENH, depth=0.0, highAir=0.35, midAir=0.1), None),
        ("Piano in the Mix", 1, "Firmer control so the piano sits in a mix", dict(depth=0.55, sensitivity=0.55), None),
        ("Electric Piano Smooth", 1, "Smooths bell-like peaks of electric pianos", dict(depth=0.5, detail=0.7, selectivity=0.6), None),
        ("Concert Grand Gentle", 0, "Very light control for well-recorded grand piano", dict(depth=0.25, sensitivity=0.4, character=0.8), None),
    ]),
    ("Strings", "Orchestral", INSTR, [
        ("String Section Smooth", 1, "Smooths harsh peaks of string sections", dict(depth=0.5, lowHz=1000, highHz=10000), None),
        ("Violin Edge Control", 2, "Controls the screech of close-miked violin", dict(depth=0.65, lowHz=1500, highHz=7000, sensitivity=0.6), None),
        ("Cello Warmth", 1, "Controls boxy cello resonances, keeps the warmth", dict(depth=0.45, lowHz=100, highHz=800, character=0.7), None),
        ("Strings Air", 1, "Air for string sections", dict(mode=ENH, depth=0.0, highAir=0.4), None),
        ("Synth Strings Polish", 1, "Polishes static peaks of sampled or synth strings", dict(depth=0.5, selectivity=0.8, highAir=0.2, mode=HYB), None),
        ("Solo String Detail", 1, "Detail with careful control for solo strings", dict(mode=HYB, depth=0.4, detail=0.75, highAir=0.25), None),
        ("Pizzicato Clarity", 1, "Clarity with transient protection for pizzicato", dict(depth=0.45, transientProtection=0.85), None),
    ]),
    ("Brass", "Orchestral", INSTR, [
        ("Brass Section Control", 1, "Controls blaring peaks of brass sections", dict(depth=0.55, lowHz=800, highHz=6000), None),
        ("Trumpet Edge Tamer", 2, "Tames the edge of loud trumpet", dict(depth=0.65, lowHz=1500, highHz=6000, selectivity=0.4), None),
        ("Sax Smoother", 1, "Smooths honky and harsh saxophone peaks", dict(depth=0.5, lowHz=500, highHz=5000), None),
        ("Trombone Body", 1, "Controls low-mid resonances, keeps the body", dict(depth=0.45, lowHz=120, highHz=900, character=0.7), None),
        ("Brass Air", 1, "Air and presence for brass", dict(mode=HYB, depth=0.4, midAir=0.2, highAir=0.3), None),
        ("Horn Section Glue", 1, "Even, controlled horn section", dict(depth=0.5, link=1.0, selectivity=0.6), None),
        ("Muted Brass Clean", 1, "Controls nasal resonances of muted brass", dict(depth=0.5, detail=0.65, lowHz=600, highHz=4000), None),
    ]),
    ("Synth", "Synth", INSTR, [
        ("Synth Lead Smooth", 1, "Smooths resonant synth leads", dict(depth=0.5, selectivity=0.6), None),
        ("Resonant Filter Tamer", 2, "Controls the whistle of a resonant filter sweep", dict(depth=0.7, selectivity=0.2, detail=0.8, attack=3), "Very resonant sweeps are moving targets: selectivity is kept low on purpose"),
        ("Pad Polish", 1, "Polishes static peaks of pads", dict(depth=0.5, selectivity=0.85, highAir=0.25, mode=HYB), None),
        ("Supersaw Smooth", 1, "Smooths harsh supersaw stacks", dict(depth=0.55, lowHz=1500, highHz=12000), None),
        ("Synth Air", 1, "Air for synths", dict(mode=ENH, depth=0.0, highAir=0.45), None),
        ("Pluck Clarity", 1, "Clarity for synth plucks with transient protection", dict(depth=0.45, transientProtection=0.85), None),
        ("Analog Warmth Keeper", 0, "Light control that keeps analog character", dict(depth=0.3, character=0.75), None),
    ]),
    ("Bass", "Bass", INSTR, [
        ("Bass Note Evener", 1, "Controls resonant notes that jump out of a bass line", dict(depth=0.55, lowHz=40, highHz=500, selectivity=0.4, release=180), None),
        ("Bass Low-Mid Mud", 2, "Clears low-mid mud of bass guitar", dict(depth=0.6, lowHz=150, highHz=600), None),
        ("Bass Clank Control", 1, "Controls string clank and fret noise peaks", dict(depth=0.5, lowHz=1500, highHz=5000), None),
        ("Synth Bass Smooth", 1, "Smooths resonant synth bass", dict(depth=0.5, lowHz=40, highHz=2000), None),
        ("Bass Definition", 1, "Definition through harmonics above 3 kHz, controlled", dict(mode=HYB, depth=0.4, density=0.35, excitation=0.6), None),
        ("Upright Bass Body", 1, "Controls upright bass body resonances", dict(depth=0.5, lowHz=60, highHz=400, selectivity=0.75), None),
        ("Gentle Bass", 0, "Light bass resonance control", dict(depth=0.3, lowHz=40, highHz=800), None),
    ]),
    ("Drums", "Drums", DRUMS, [
        ("Drum Ring Control", 1, "Controls drum ring while keeping the attack", dict(depth=0.5, selectivity=0.8), None),
        ("Snare Ring Tamer", 2, "Targets the steady ring of a snare", dict(depth=0.65, lowHz=150, highHz=1200, selectivity=0.85), None),
        ("Tom Resonance Control", 1, "Controls long tom resonances", dict(depth=0.55, lowHz=60, highHz=600, selectivity=0.85, release=200), None),
        ("Kick Boxiness", 1, "Controls boxy kick resonances", dict(depth=0.5, lowHz=200, highHz=800), None),
        ("Drum Crack Air", 1, "Air and crack for drums, transients preserved", dict(mode=HYB, depth=0.35, highAir=0.3, midAir=0.2), None),
        ("Room Drums Smooth", 1, "Smooths resonances in drum room microphones", dict(depth=0.5, selectivity=0.85, lowHz=80, highHz=2000), None),
        ("Electronic Drums Polish", 1, "Polishes harsh electronic drum hits", dict(depth=0.5, lowHz=1500, highHz=10000), None),
    ]),
    ("Overheads", "Drums", DRUMS, [
        ("Overhead Harshness", 2, "Controls harsh overhead peaks", dict(depth=0.6, lowHz=2000, highHz=12000), None),
        ("Overhead Balance", 1, "Even, smooth overheads", dict(depth=0.45), None),
        ("Overhead Air", 1, "Air on overheads, cymbal transients protected", dict(mode=ENH, depth=0.0, highAir=0.35, transientProtection=0.9), None),
        ("Overhead Ring", 1, "Controls drum ring picked up by the overheads", dict(depth=0.5, selectivity=0.85, lowHz=100, highHz=1500), None),
        ("Bright Overheads Tame", 2, "Tames bright overhead microphones", dict(depth=0.6, tilt=1.5, lowHz=1000), None),
        ("Overheads Mid/Side Smooth", 1, "Mid/side processing of overheads", dict(depth=0.45, stereoMode="Mid/Side", link=0.6), None),
        ("Overheads Gentle", 0, "Light overhead smoothing", dict(depth=0.3, sensitivity=0.4), None),
    ]),
    ("Cymbals", "Drums", DRUMS, [
        ("Cymbal Wash Control", 1, "Controls harsh cymbal wash", dict(depth=0.5, lowHz=2000, highHz=16000), "Cymbals are noise-like: the engine reacts mainly to persistent peaks"),
        ("Hi-Hat Smoother", 1, "Smooths sizzly hi-hats", dict(depth=0.5, lowHz=2000, highHz=16000, tilt=1.0), None),
        ("Ride Bell Tamer", 2, "Targets ringing ride bells", dict(depth=0.65, selectivity=0.85, detail=0.7, lowHz=1500, highHz=6000), None),
        ("Crash Harshness", 2, "Controls harsh crash peaks", dict(depth=0.65, lowHz=2000, highHz=12000), None),
        ("Cymbal Air", 1, "Air on cymbals with level-dependent lift", dict(mode=ENH, depth=0.0, highAir=0.35, dynamicEnhance=0.9), None),
        ("Gong Ring", 1, "Controls long gong and cymbal resonances", dict(depth=0.55, selectivity=0.9, release=300), None),
        ("Cymbals Gentle", 0, "Light cymbal smoothing", dict(depth=0.3, lowHz=2000), None),
    ]),
    ("Percussion", "Drums", DRUMS, [
        ("Percussion Clarity", 1, "Clarity for hand percussion", dict(depth=0.45, transientProtection=0.85), None),
        ("Shaker Smooth", 1, "Smooths harsh shakers", dict(depth=0.45, lowHz=2000), None),
        ("Conga Ring", 1, "Controls conga and bongo ring", dict(depth=0.5, selectivity=0.85, lowHz=150, highHz=1500), None),
        ("Tambourine Tamer", 2, "Tames jangly tambourine peaks", dict(depth=0.6, lowHz=2000, highHz=14000), None),
        ("Mallet Percussion Smooth", 1, "Smooths resonant mallet instruments", dict(depth=0.5, selectivity=0.7, detail=0.7), None),
        ("Percussion Air", 1, "Air for percussion", dict(mode=ENH, depth=0.0, highAir=0.35), None),
        ("Clap Smooth", 1, "Smooths harsh claps", dict(depth=0.5, lowHz=1000, highHz=8000), None),
    ]),
    ("Drum Bus", "Drums", dict(DRUMS, mode="Mix Bus", maxCut=6, budget=0.45), [
        ("Drum Bus Polish", 1, "Gentle resonance control and air on the drum bus", dict(depth=0.35, highAir=0.25), None),
        ("Drum Bus Harshness", 1, "Controls harsh build-ups on the drum bus", dict(depth=0.45, lowHz=2000, highHz=12000), None),
        ("Drum Bus Ring Control", 1, "Controls ring on the drum bus", dict(depth=0.4, selectivity=0.85), None),
        ("Drum Bus Air", 1, "Air for the drum bus", dict(depth=0.2, highAir=0.35, midAir=0.1), None),
        ("Drum Bus Glue", 0, "Very light smoothing", dict(depth=0.25), None),
        ("Drum Bus Low-Mid", 1, "Clears low-mid build-up on drums", dict(depth=0.4, lowHz=150, highHz=600), None),
        ("Drum Bus Punch Safe", 1, "Control that never touches the transients", dict(depth=0.35, transientProtection=1.0), None),
    ]),
    ("Instrument Bus", "Bus", dict(BUS, budget=0.45, maxCut=6), [
        ("Instrument Bus Smooth", 1, "Smooths build-ups on an instrument group", dict(depth=0.35), None),
        ("Guitar Bus", 1, "Controls build-ups on a guitar bus", dict(depth=0.4, lowHz=200, highHz=8000), None),
        ("Keys Bus", 1, "Smooths a keys bus", dict(depth=0.35, character=0.7), None),
        ("Backing Vocal Bus", 1, "Smooths a backing-vocal bus", dict(depth=0.4, deEss=0.3, character=0.7), None),
        ("Strings Bus", 1, "Smooths a strings bus", dict(depth=0.35, lowHz=1000), None),
        ("Synth Bus", 1, "Smooths a synth bus", dict(depth=0.4), None),
        ("Bus Air", 1, "Air on an instrument bus", dict(depth=0.2, highAir=0.3), None),
    ]),
    ("Mix Bus", "Bus", BUS, [
        ("Mix Bus Clarity Plus", 1, "Gentle, coordinated clarity and a little air for the mix bus", dict(depth=0.25, highAir=0.25, midAir=0.05), None),
        ("Mix Bus Harshness", 1, "Controls harsh build-ups in a mix", dict(depth=0.35, lowHz=1500, highHz=10000), None),
        ("Mix Bus Air", 1, "Air for the mix with a tight ceiling", dict(depth=0.15, highAir=0.35, ceiling=2.5), None),
        ("Mix Bus Low-Mid", 1, "Clears low-mid mud in a mix", dict(depth=0.3, lowHz=150, highHz=600), None),
        ("Mix Bus Mid/Side", 1, "Side-channel smoothing for wide mixes", dict(depth=0.3, stereoMode="Mid/Side", link=0.5), None),
        ("Mix Bus Transparent", 0, "Barely there: control only clear peaks", dict(depth=0.2, sensitivity=0.35, selectivity=0.85), None),
        ("Mix Bus Polish", 1, "Clarity and air for a finished mix", dict(depth=0.25, midAir=0.1, highAir=0.2), None),
    ]),
    ("Mastering", "Bus", dict(BUS, maxCut=3, ceiling=2.0, budget=0.3), [
        ("Mastering Gentle Control", 0, "Very gentle resonance control for mastering", dict(depth=0.2, sensitivity=0.4, selectivity=0.85), None),
        ("Mastering Harsh Mix", 1, "Controls harsh peaks of a bright master", dict(depth=0.3, lowHz=2000, highHz=10000), None),
        ("Mastering Air", 1, "Subtle air for mastering", dict(depth=0.1, highAir=0.3), None),
        ("Mastering Mud", 1, "Clears low-mid mud in a master", dict(depth=0.3, lowHz=150, highHz=500), None),
        ("Mastering Mid/Side", 1, "Mid/side resonance control for mastering", dict(depth=0.25, stereoMode="Mid/Side", link=0.5), None),
        ("Mastering Transparent Polish", 0, "Polish with a strict budget", dict(depth=0.15, highAir=0.2, budget=0.2), None),
        ("Mastering Loud Master", 1, "Controls build-ups that eat headroom in loud masters", dict(depth=0.3, sensitivity=0.5), None),
    ]),
    ("Sound Design", "Design", dict(INSTR, mode="Creative Spectral", budget=1.0), [
        ("Resonance Eraser", 3, "Removes almost all resonances for a flat, unusual timbre", dict(depth=1.0, sensitivity=0.9, maxCut=24, selectivity=0.2), "Deliberately extreme"),
        ("Spectral Shimmer", 2, "Strong air and harmonics for shimmering textures", dict(highAir=0.8, density=0.7, excitation=0.8, depth=0.3, ceiling=10), "Deliberately extreme"),
        ("Hollow Voice", 3, "Strong mid-range resonance removal for a hollow effect", dict(depth=1.0, lowHz=400, highHz=4000, maxCut=20), "Deliberately extreme"),
        ("Glass Texture", 2, "Bright glassy texture from harmonics", dict(density=0.8, excitation=0.9, highAir=0.5, depth=0.4), "Deliberately extreme"),
        ("Breathing Spectrum", 2, "Slow, breathing resonance control", dict(depth=0.8, attack=60, release=900), "Deliberately extreme"),
        ("Robot Smooth", 3, "Fast, deep control for synthetic textures", dict(depth=1.0, attack=1, release=20, selectivity=0.0), "Can produce audible artefacts: by design"),
        ("Dark Matter", 2, "Removes the top resonances and adds no air", dict(depth=0.9, lowHz=2000, maxCut=18, tilt=3.0), "Deliberately extreme"),
    ]),
    ("Creative Air", "Design", dict(INSTR, mode="Creative Spectral", budget=1.0, depth=0.2), [
        ("Air Wash", 2, "A wash of high air", dict(highAir=0.9, ceiling=10), "Stylised"),
        ("Presence Push", 2, "Strong presence push", dict(midAir=0.8, ceiling=9), "Stylised"),
        ("Harmonic Halo", 2, "Halo of generated harmonics", dict(density=0.8, excitation=0.6, highAir=0.4), "Stylised"),
        ("Exciter Drive", 3, "Driven harmonics for a hyped top end", dict(density=1.0, excitation=1.0, highAir=0.3), "Can sound harsh: by design"),
        ("Silk Air", 1, "Silky creative air with strong sibilance protection", dict(highAir=0.7, sibilanceProtection=1.0, dynamicEnhance=0.9), None),
        ("Air and Smooth", 2, "Strong air with strong resonance control", dict(highAir=0.7, depth=0.7, sensitivity=0.7), None),
        ("Vintage Exciter Feel", 2, "Harmonics and air with fast dynamics", dict(density=0.6, excitation=0.7, highAir=0.4, dynamicEnhance=1.0), None),
    ]),
    ("Extreme Spectral", "Design", dict(INSTR, mode="Creative Spectral", budget=1.0), [
        ("Max Suppression", 3, "Maximum resonance suppression", dict(depth=1.0, sensitivity=1.0, maxCut=24, detail=0.5), "Deliberately extreme"),
        ("Max Enhancement", 3, "Maximum air and harmonics", dict(depth=0.0, midAir=1.0, highAir=1.0, density=1.0, excitation=1.0, ceiling=12), "Deliberately extreme"),
        ("Spectral Flatten", 3, "Flattens the spectrum's peaks", dict(depth=1.0, sensitivity=1.0, selectivity=0.0, detail=0.2, maxCut=24), "Deliberately extreme"),
        ("Narrow Notch Field", 3, "Very narrow, very deep control", dict(depth=1.0, detail=1.0, sensitivity=0.9, maxCut=24), "Deliberately extreme"),
        ("Wide Smear", 3, "Very broad, very deep control", dict(depth=1.0, detail=0.0, sensitivity=0.9, maxCut=24), "Deliberately extreme"),
        ("Hard Threshold Dynamic", 2, "Hard (level-dependent) detection, deep", dict(detection="Hard", depth=0.9, sensitivity=0.8), "Level-dependent by design"),
        ("Everything At Once", 3, "Suppression and enhancement at full strength, no budget", dict(depth=1.0, sensitivity=0.9, midAir=0.8, highAir=0.8, density=0.8), "Deliberately extreme"),
    ]),
    ("Sidechain", "Bus", dict(INSTR, mode="Instrument", budget=0.6, depth=0.3), [
        ("Vocal Unmask Music", 1, "Makes room for a vocal (sidechain) in the music bed", dict(scMode="Unmask", scAmount=0.5, scHp=150, scLp=8000), "Needs the vocal routed to the sidechain input"),
        ("Kick Unmask Bass", 1, "Makes room for the kick (sidechain) in the bass", dict(scMode="Unmask", scAmount=0.5, scHp=30, scLp=1000, lowHz=30, highHz=1000), "Needs the kick routed to the sidechain input"),
        ("Snare Unmask Overheads", 1, "Reduces overhead build-up when the snare (sidechain) hits", dict(scMode="Unmask", scAmount=0.45, scHp=150, scLp=5000), "Needs the snare routed to the sidechain input"),
        ("Voice Keyed Guitar", 1, "Resonances detected on the vocal are reduced in the guitar", dict(scMode="Key", depth=0.5, scHp=200, scLp=10000), "Needs the vocal routed to the sidechain input"),
        ("Lead Unmask Bus", 1, "Makes room for a lead instrument in a bus", dict(scMode="Unmask", scAmount=0.55, scHp=200, scLp=10000), "Needs the lead routed to the sidechain input"),
        ("Dialogue Over Music", 2, "Firm unmasking of dialogue over music", dict(scMode="Unmask", scAmount=0.8, scHp=150, scLp=6000), "Needs the dialogue routed to the sidechain input"),
        ("Gentle Unmask", 0, "Light unmasking", dict(scMode="Unmask", scAmount=0.25), "Needs a sidechain signal"),
    ]),
    ("Restoration Support", "Repair", dict(INSTR, mode="Spectral Control", budget=0.6, character=0.6), [
        ("Steady Tonal Noise Helper", 1, "Reduces steady tonal noise peaks (persistent, narrow)", dict(selectivity=1.0, detail=0.9, depth=0.7, sensitivity=0.7), "Not a hum remover: use dedicated restoration first"),
        ("Room Mode Helper", 2, "Reduces steady room modes", dict(selectivity=0.95, depth=0.7, lowHz=40, highHz=400), "Cannot remove reverberation"),
        ("Whistle Helper", 2, "Reduces steady whistles and feedback rings", dict(selectivity=0.95, detail=1.0, depth=0.85, maxCut=18), "Feedback must be prevented at the source"),
        ("Phone Audio Smoother", 1, "Smooths harsh band-limited audio", dict(lowHz=300, highHz=3800, depth=0.6), "Cannot restore missing bandwidth"),
        ("Old Recording Harshness", 1, "Controls harsh peaks of old recordings", dict(depth=0.55, lowHz=1500, highHz=8000), None),
        ("Codec Artefact Softener", 1, "Softens peaky codec artefacts", dict(depth=0.5, selectivity=0.3, lowHz=2000), "Cannot repair missing data"),
        ("Field Recording Ring", 1, "Controls resonant rings in field recordings", dict(selectivity=0.85, depth=0.55), None),
    ]),
]

REFERENCE = [
    ("Transparent Vocal", "Vocal", 0, "Reference: the lightest useful vocal control", dict(VOCAL, depth=0.3, sensitivity=0.4)),
    ("Gentle Resonance Control", "Guitar", 0, "Reference: gentle, general-purpose resonance control", dict(INSTR, depth=0.35, sensitivity=0.45)),
    ("Vocal Air", "Vocal", 1, "Reference: dynamic, protected air for vocals", dict(VOCAL, mode=ENH, depth=0.0, highAir=0.45, midAir=0.1)),
    ("Natural Presence", "Vocal", 1, "Reference: natural presence lift", dict(VOCAL, mode=HYB, depth=0.35, midAir=0.35)),
    ("De-Harsh", "Vocal", 1, "Reference: harshness control for bright sources", dict(VOCAL, depth=0.55, lowHz=1500, highHz=9000)),
    ("De-Mud", "Guitar", 1, "Reference: low-mid mud control", dict(INSTR, depth=0.55, lowHz=150, highHz=600)),
    ("High-End Polish", "Bus", 1, "Reference: polish of the top end", dict(INSTR, mode=HYB, depth=0.35, lowHz=2000, highAir=0.35)),
    ("Mix Bus Clarity", "Bus", 1, "Reference: coordinated clarity for the mix bus", dict(BUS, depth=0.25, highAir=0.2)),
    ("Gentle Exciter", "Vocal", 1, "Reference: gentle band-limited harmonics", dict(INSTR, mode=ENH, depth=0.0, density=0.3, excitation=0.4)),
    ("Aggressive Spectral Control", "Bus", 2, "Reference: strong resonance control", dict(INSTR, depth=0.85, sensitivity=0.75, maxCut=16)),
]


def notes_for(params: dict, category: str) -> str:
    n = []
    if params.get("depth", 0) > 0:
        n.append("Start from here, then set Depth by ear while comparing with Gain Match on.")
    if params.get("depth", 0) > 0 and (category == "Bass" or params.get("highHz", 18000) <= 1000):
        # Measured: a +9 dB boom at 220 Hz on a 55 Hz bass is cut by 0.05 dB in Balanced and 1.0 dB in Ultra.
        n.append("For bass and low-mid resonances use the Ultra quality mode: Balanced and High Quality cannot "
                 "separate the harmonics of low notes.")
    if params.get("depth", 0) > 0 and category in ("Drums", "Percussion", "Drum Bus"):
        n.append("Short rings that follow each hit are reduced only lightly; lower Selectivity for a faster reaction.")
    if params.get("midAir", 0) or params.get("highAir", 0) or params.get("density", 0):
        n.append("Air and harmonics are withheld where the engine reduces resonances and on sibilant frames.")
    if params.get("scMode") in ("Key", "Unmask"):
        n.append("Route the sidechain signal to the plug-in's sidechain input.")
    if params.get("mode") == "Creative Spectral":
        n.append("Creative mode ignores the spectral budget.")
    return " ".join(n) or "Adjust Depth and the air controls to taste."


def check(params: dict, name: str):
    for k, v in params.items():
        if k in RANGES:
            lo, hi = RANGES[k]
            assert lo <= v <= hi, (name, k, v)
        elif k in CHOICES:
            assert v in CHOICES[k], (name, k, v)
        else:
            raise AssertionError((name, "unknown parameter", k))


def slug(text: str) -> str:
    return re.sub(r"[^A-Za-z0-9]+", "_", text).strip("_")


def write(name, category, source_family, intensity, objective, params, limitation):
    check(params, name)
    doc = {
        "schema": "zygote-spectrair-preset", "schemaVersion": 1,
        "name": name, "category": category,
        "description": objective + ".",
        "intendedSource": SOURCES[source_family],
        "intendedResult": objective + ".",
        "intensity": INTENSITY[intensity],
        "limitations": limitation or ("Deliberately strong: compare at matched loudness." if intensity >= 3
                                      else "Settings are a starting point: every source is different."),
        "notes": notes_for(params, category),
        "author": "ZygoteCode", "version": "1.0.0",
        "parameters": params,
    }
    d = OUT / slug(category)
    d.mkdir(parents=True, exist_ok=True)
    (d / (slug(name) + ".json")).write_text(json.dumps(doc, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")


def main():
    if OUT.exists():
        for f in OUT.rglob("*.json"):
            f.unlink()
    names = set()
    count = 0
    for category, family, base, presets in CATEGORIES:
        for name, intensity, objective, over, limitation in presets:
            assert name not in names, name
            names.add(name)
            write(name, category, family, intensity, objective, dict(base, **over), limitation)
            count += 1
    for name, family, intensity, objective, params in REFERENCE:
        ref_name = f"Reference - {name}"
        assert ref_name not in names
        names.add(ref_name)
        write(ref_name, "Reference", family, intensity, objective, params, None)
        count += 1
    print(f"{count} presets in {len(CATEGORIES) + 1} categories written to {OUT}")


if __name__ == "__main__":
    main()
