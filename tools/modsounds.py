#!/usr/bin/env python3
"""
modsounds.py - the sound schemes and startup sounds of the "modern" ApexOS versions (all original):

  theme8()  / startup8()    ApexOS 2012 and Touch, in the manner of Windows 8: cool, airy and minimal.
                            Soft synth tones that bloom in with a breath of air, a light shimmer, a wide
                            clean room; quiet for minimize/maximize.
  theme10() / startup10()   ApexOS 15, in the manner of Windows 10: warmer and rounder. Glassy mallet
                            tones (a kalimba-like body with a bell overtone), short, close and mellow.

  python3 modsounds.py OUTDIR    writes both families as WAVs to listen to
"""
import math, os, sys
import numpy as np


def _m():
    import mkschemes
    return mkschemes


# ---------------------------------------------------------------- instruments
def airtone(f, dur=1.0, attack=0.02, decay=0.4):
    """a soft synth tone: sine with a touch of triangle, a gentle bloom, and a faint octave shimmer"""
    M = _m()
    t = M.T(dur)
    ph = 2 * math.pi * f * t
    s = np.sin(ph) + 0.12 * np.sin(3 * ph) * np.exp(-t / (decay * 0.4)) + 0.10 * np.sin(2 * ph + 0.3)
    if f * 4 < M.RATE / 2.2: s += 0.05 * np.sin(4 * ph) * (0.5 + 0.5 * np.sin(2 * math.pi * 5 * t))
    return s * np.exp(-t / decay) * (1 - np.exp(-t / attack))


def mallet(f, dur=0.9, decay=0.3):
    """a warm glassy mallet: a kalimba-like body with a soft bell overtone and a quick woody knock"""
    M = _m()
    t = M.T(dur)
    ph = 2 * math.pi * f * t
    s = np.sin(ph) * np.exp(-t / decay)
    s += 0.30 * np.sin(2 * ph) * np.exp(-t / (decay * 0.45))
    if f * 5.4 < M.RATE / 2.2: s += 0.10 * np.sin(5.4 * ph) * np.exp(-t / (decay * 0.12))
    s += 0.12 * np.sin(2 * math.pi * f * 0.5 * t) * np.exp(-t / 0.03)            # the knock
    return s * (1 - np.exp(-t / 0.002))


def _stereo(parts, dur, rate):
    """parts: (time, signal, pan) -> L, R"""
    n = int(rate * dur)
    L = np.zeros(n); R = np.zeros(n)
    for at, sig, pan in parts:
        i = int(at * rate)
        if i >= n: continue
        k = min(len(sig), n - i)
        L[i:i + k] += sig[:k] * (1 - pan) * 0.5
        R[i:i + k] += sig[:k] * (1 + pan) * 0.5
    return L, R


def _finish(path, L, R, dur, rate, tailfade, room, write_wav):
    M = _m()
    L = M.reverb(L, room[0], room[1], room[2])[:len(L)]
    R = M.reverb(R, room[0], room[1] * 1.07, room[2])[:len(R)]
    t = np.arange(len(L)) / rate
    fade = np.clip((dur - t) / tailfade, 0, 1) * np.clip(t / 0.01, 0, 1)
    L *= fade; R *= fade
    peak = max(np.abs(L).max(), np.abs(R).max())
    write_wav(path, np.stack([L, R], 1) / peak * 0.72, rate)


# ---------------------------------------------------------------- startup sounds
def startup8(path, write_wav, rate=44100):
    """ApexOS 2012 / Touch: a breath of air rises, a cool A add9 blooms out of it, and a few
    crystal points fall through the top; it hangs and thins away. About four seconds."""
    M = _m()
    dur = 4.2
    N = M.N
    parts = [(0.0, M.whoosh(1.6, 400, 6000, 81, 1.2) * 0.30, -0.3),
             (0.25, M.whoosh(1.4, 600, 7000, 82, 1.2) * 0.22, 0.4)]
    for f, at, g, pan in ((N('A2'), 0.30, 0.55, 0.0), (N('E3'), 0.38, 0.40, -0.4), (N('B3'), 0.46, 0.34, 0.4),
                          (N('C#4'), 0.70, 0.28, -0.55), (N('E4'), 0.78, 0.26, 0.55)):
        parts.append((at, M.pad([f], 3.6, 0.7, 1.8, 0.08) * g * 2.2, pan))
    for k, (n, pan) in enumerate((('E6', -0.5), ('C#6', 0.45), ('B5', -0.2), ('A5', 0.3), ('E5', 0.0))):
        parts.append((0.85 + k * 0.19, airtone(N(n), 2.4, 0.004, 0.9) * (0.30 - k * 0.025), pan))
    parts.append((1.80, airtone(N('A6'), 2.2, 0.006, 1.0) * 0.12, 0.6))
    parts.append((0.30, M.sine(N('A1'), 3.4, 1.4, 0.4) * 0.30, 0.0))
    L, R = _stereo(parts, dur, rate)
    _finish(path, L, R, dur, rate, 1.6, (0.45, 1.5, 7000), write_wav)


def startup10(path, write_wav, rate=44100):
    """ApexOS 15: a warm, short bloom - a mellow Db major pad opens under four glassy mallet
    notes stepping up (Ab Db F Ab), a soft high answer, and it settles. About three seconds."""
    M = _m()
    dur = 3.2
    N = M.N
    parts = [(0.0, M.pad([N('Db3'), N('Ab3'), N('F4')], 3.0, 0.45, 1.5, 0.0) * 1.3, 0.0),
             (0.05, M.whoosh(0.9, 500, 3000, 91, 1.4) * 0.14, 0.2)]
    for k, (n, pan) in enumerate((('Ab4', -0.45), ('Db5', -0.15), ('F5', 0.15), ('Ab5', 0.45))):
        parts.append((0.12 + k * 0.15, mallet(N(n), 2.0, 0.55) * 0.42, pan))
    parts.append((0.80, mallet(N('Eb6'), 1.8, 0.6) * 0.20, -0.3))
    parts.append((0.95, mallet(N('Db6'), 2.0, 0.7) * 0.24, 0.3))
    parts.append((0.0, M.sine(N('Db2'), 2.6, 1.0, 0.25) * 0.30, 0.0))
    L, R = _stereo(parts, dur, rate)
    _finish(path, L, R, dur, rate, 1.2, (0.35, 1.1, 5500), write_wav)


# ---------------------------------------------------------------- the schemes
def theme8():
    M = _m()
    N, mix, R = M.N, M.mix, M.reverb
    g = airtone
    room = lambda s, m=0.40: R(s, m, 1.5, 7000)
    def air(dur, f0, f1, seed, k=0.22): return M.whoosh(dur, f0, f1, seed, 1.4) * k
    o = {}
    o['LOGON'] = room(mix([(0, M.pad([N('A3'), N('E4'), N('B4')], 1.8, 0.35, 1.0, 0.06) * 0.9), (0, air(0.7, 700, 5000, 61))] +
                          [(0.10 + i * 0.12, g(N(n), 1.4, 0.006, 0.55) * 0.45) for i, n in enumerate(['E5', 'A5', 'B5', 'E6'])]))
    o['LOGOFF'] = room(mix([(i * 0.14, g(N(n), 1.2, 0.006, 0.5) * 0.45) for i, n in enumerate(['E6', 'B5', 'E5'])] +
                           [(0, air(0.6, 4000, 800, 62, 0.15))]))
    o['SHUTDOWN'] = room(mix([(0, M.pad([N('A3'), N('E4'), N('C#5')], 2.2, 0.3, 1.4, 0.05) * 0.8), (0, air(1.0, 5000, 500, 63))] +
                             [(0.08 + i * 0.17, g(N(n), 1.6, 0.006, 0.7) * 0.45) for i, n in enumerate(['A6', 'E6', 'C#6', 'A5'])]))
    o['CRITICAL'] = room(mix([(0, g(N('D5'), 0.7, 0.004, 0.22) * 0.8), (0.11, g(N('G#4'), 0.8, 0.004, 0.25) * 0.8),
                              (0, M.sine(N('D3'), 0.4, 0.12) * 0.3)]), 0.25)
    o['EXCLAIM'] = room(mix([(0, g(N('E6'), 0.7, 0.004, 0.25) * 0.7), (0.06, g(N('B5'), 0.7, 0.004, 0.25) * 0.5)]), 0.3)
    o['ASTERISK'] = room(mix([(0, g(N('A5'), 0.8, 0.006, 0.3) * 0.6), (0.08, g(N('E6'), 0.8, 0.006, 0.3) * 0.45)]), 0.3)
    o['QUESTION'] = room(mix([(0, g(N('E5'), 0.7, 0.006, 0.25) * 0.55), (0.09, g(N('A5'), 0.7, 0.006, 0.25) * 0.55),
                              (0.18, g(N('B5'), 0.8, 0.006, 0.3) * 0.55)]), 0.3)
    o['DING'] = room(g(N('B5'), 0.7, 0.004, 0.24), 0.3)
    # the notification: a soft rising pair over a breath, like a card sliding in from the side
    o['NOTIFY'] = room(mix([(0, air(0.35, 1500, 6000, 64, 0.25)), (0.04, g(N('C#6'), 0.8, 0.008, 0.3) * 0.5),
                            (0.13, g(N('F#6'), 0.9, 0.008, 0.35) * 0.4)]))
    o['RECYCLE'] = room(mix([(0, M.crumple(0.35, 65, (2000, 6000)) * 0.5), (0.28, g(N('A5'), 0.4, 0.004, 0.1) * 0.35)]), 0.2)
    o['NAVIGATE'] = mix([(0, M.tick(3200, 0.018, 0.003) * 0.35), (0, g(N('A6'), 0.12, 0.002, 0.02) * 0.25)], 0.02)
    o['MENU'] = M.tick(2600, 0.02, 0.003) * 0.25
    o['OPEN'] = room(g(N('E6'), 0.25, 0.003, 0.06) * 0.35, 0.15)
    o['CLOSE'] = room(g(N('A5'), 0.25, 0.003, 0.06) * 0.35, 0.15)
    return o                                # (quiet for minimize, maximize and restore, as Windows 8 was)


def theme10():
    M = _m()
    N, mix, R = M.N, M.mix, M.reverb
    g = mallet
    room = lambda s, m=0.32: R(s, m, 1.1, 5500)
    o = {}
    o['LOGON'] = room(mix([(0, M.pad([N('Db4'), N('Ab4'), N('F5')], 1.6, 0.3, 0.9) * 0.6)] +
                          [(0.06 + i * 0.12, g(N(n), 1.2, 0.4) * 0.5) for i, n in enumerate(['Ab4', 'Db5', 'F5', 'Ab5'])]))
    o['LOGOFF'] = room(mix([(i * 0.13, g(N(n), 1.0, 0.35) * 0.5) for i, n in enumerate(['Ab5', 'F5', 'Db5'])]))
    o['SHUTDOWN'] = room(mix([(0, M.pad([N('Db4'), N('Ab4'), N('Eb5')], 2.0, 0.25, 1.2) * 0.55)] +
                             [(0.05 + i * 0.16, g(N(n), 1.4, 0.5) * 0.5) for i, n in enumerate(['Db6', 'Ab5', 'F5', 'Db5'])]))
    o['CRITICAL'] = room(mix([(0, g(N('E5'), 0.6, 0.2) * 0.85), (0.10, g(N('Bb4'), 0.7, 0.22) * 0.85),
                              (0, M.sine(N('E3'), 0.35, 0.1) * 0.3)]), 0.22)
    o['EXCLAIM'] = room(mix([(0, g(N('F5'), 0.6, 0.22) * 0.75), (0.0, g(N('C5'), 0.6, 0.22) * 0.35)]), 0.25)
    o['ASTERISK'] = room(mix([(0, g(N('Ab5'), 0.6, 0.22) * 0.6), (0.08, g(N('Eb5'), 0.7, 0.25) * 0.55)]), 0.25)
    o['QUESTION'] = room(mix([(0, g(N('Db5'), 0.6, 0.2) * 0.55), (0.09, g(N('Eb5'), 0.6, 0.2) * 0.55),
                              (0.18, g(N('Ab5'), 0.7, 0.25) * 0.55)]), 0.25)
    o['DING'] = room(g(N('Ab5'), 0.6, 0.22) * 0.8, 0.25)
    # the notification: two soft mallet notes falling a fourth, then a quiet high touch
    o['NOTIFY'] = room(mix([(0, g(N('Eb6'), 0.7, 0.25) * 0.5), (0.10, g(N('Bb5'), 0.8, 0.3) * 0.55),
                            (0.22, g(N('F6'), 0.6, 0.2) * 0.18)]))
    o['RECYCLE'] = room(mix([(0, M.crumple(0.32, 66, (1500, 4500)) * 0.5), (0.26, g(N('Db5'), 0.35, 0.1) * 0.35)]), 0.2)
    o['NAVIGATE'] = mix([(0, M.tick(1900, 0.025, 0.004) * 0.45), (0, g(N('Db6'), 0.08, 0.015) * 0.2)], 0.02)
    o['MENU'] = M.tick(1500, 0.025, 0.004) * 0.35
    o['OPEN'] = room(g(N('Ab5'), 0.25, 0.06) * 0.35, 0.12)
    o['CLOSE'] = room(g(N('Db5'), 0.25, 0.06) * 0.35, 0.12)
    return o


if __name__ == '__main__':
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import mkschemes, mkassets
    out = sys.argv[1]
    os.makedirs(out, exist_ok=True)
    startup8(os.path.join(out, 'STARTUP8.WAV'), mkassets.write_wav)
    startup10(os.path.join(out, 'STARTUP10.WAV'), mkassets.write_wav)
    for name, fn in (('8', theme8), ('10', theme10)):
        for ev, sig in fn().items():
            mkschemes.write_wav(os.path.join(out, '%s_%s.WAV' % (name, ev)), sig)
