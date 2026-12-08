#!/usr/bin/env python3
"""Keysmith's "Designed" bank: sounds rendered for Keysmith from scratch (no recordings), CC0.

Appends (or replaces) the "Designed" samples in KeysmithBanks.bin:
    python3 build_designed.py KeysmithBanks.bin

Guitars and plucks are Karplus-Strong strings; metals are inharmonic modal banks; choirs are formant
synthesis over a small detuned ensemble; the industrial loops are built from harmonics, noise and clanks.
Each sound is mono, 32 kHz, FLAC, peak-normalised to -1 dBFS, with its root note stored.
"""
import io, struct, sys
import numpy as np
import soundfile as sf
from scipy import signal

SR = 32000
rng = np.random.default_rng(7)


def hz(note):
    return 440.0 * 2 ** ((note - 69) / 12)


def t(sec):
    return np.arange(int(sec * SR)) / SR


def env_ad(n, a, d):
    e = np.ones(n)
    na = max(1, int(a * SR))
    e[:na] = np.linspace(0, 1, na)
    e[na:] = np.exp(-np.arange(n - na) / (d * SR)) if d > 0 else 1
    return e


def fade(x, inn=0.002, out=0.05):
    ni, no = int(inn * SR), int(out * SR)
    x = x.copy()
    x[:ni] *= np.linspace(0, 1, ni)
    x[-no:] *= np.linspace(1, 0, no)
    return x


def lp(x, f, order=2):
    b, a = signal.butter(order, min(f, SR * 0.45) / (SR / 2), "low")
    return signal.lfilter(b, a, x)


def hp(x, f, order=2):
    b, a = signal.butter(order, f / (SR / 2), "high")
    return signal.lfilter(b, a, x)


def bp(x, f, q):
    b, a = signal.iirpeak(f / (SR / 2), q)
    return signal.lfilter(b, a, x)


def peak(x, f, q, db):
    # RBJ peaking EQ
    A = 10 ** (db / 40)
    w = 2 * np.pi * f / SR
    al = np.sin(w) / (2 * q)
    b = [1 + al * A, -2 * np.cos(w), 1 - al * A]
    a = [1 + al / A, -2 * np.cos(w), 1 - al / A]
    return signal.lfilter(b, a, x)


def ks(note, sec, damp=0.996, bright=0.5, pick=0.0, seed=1):
    """Karplus-Strong string: damp sets the sustain, bright the excitation's top end, pick the
    pluck position (a comb on the excitation)."""
    r = np.random.default_rng(seed)
    n = int(sec * SR)
    f = hz(note)
    L = SR / f - 0.5   # the loss filter adds half a sample
    N = int(L)
    frac = L - N
    exc = r.uniform(-1, 1, N)
    exc = lp(exc, 600 + bright * 9000, 1)
    if pick > 0:
        d = max(1, int(N * pick))
        exc = exc - np.roll(exc, d)
    buf = np.concatenate([exc, np.zeros(1)])
    out = np.zeros(n)
    line = np.zeros(N + 2)
    line[: N] = exc
    # simple loop with a fractional (linear) delay and a one-zero loss filter
    idx = 0
    prev = 0.0
    y = np.zeros(n)
    hist = np.zeros(n + N + 2)
    hist[:N] = exc
    for i in range(n):
        a = hist[i]
        b = hist[i + 1] if i + 1 < len(hist) else 0.0
        s = (1 - frac) * a + frac * b
        v = damp * 0.5 * (s + prev)
        prev = s
        hist[i + N] += v
        y[i] = a
    return y


def drive(x, amount, asym=0.0):
    return np.tanh(amount * x + asym) - np.tanh(asym)


def cab(x):
    x = hp(x, 85, 2)
    x = peak(x, 120, 0.9, 3)
    x = peak(x, 500, 0.8, -4)
    x = peak(x, 2400, 1.2, 4)
    return lp(x, 5200, 4)


def modal(freqs, amps, decays, sec, strike=0.002):
    tt = t(sec)
    y = np.zeros(len(tt))
    for f, a, d in zip(freqs, amps, decays):
        if f >= SR * 0.45:
            continue
        ph = rng.uniform(0, 2 * np.pi)
        y += a * np.sin(2 * np.pi * f * tt + ph) * np.exp(-tt / d)
    return y * np.minimum(1, tt / strike)


def formant_voice(note, sec, formants, seed, vib=5.2, breath=0.04):
    r = np.random.default_rng(seed)
    tt = t(sec)
    f0 = hz(note) * (1 + r.uniform(-0.006, 0.006))
    vibr = vib * (1 + r.uniform(-0.1, 0.1))
    depth = 0.004 * np.minimum(1, tt / 0.8)
    inst = f0 * (1 + depth * np.sin(2 * np.pi * vibr * tt + r.uniform(0, 6)) + 0.002 * lp(r.standard_normal(len(tt)), 6, 1) * 20)
    ph = np.cumsum(inst) / SR
    # a glottal-ish pulse: a saw softened
    src = 2 * (ph % 1.0) - 1
    src = lp(src, 3500, 1) + breath * r.standard_normal(len(tt))
    out = np.zeros(len(tt))
    for f, bw, g in formants:
        out += g * bp(src, f, f / bw)
    return out


def ensemble(note, sec, formants, voices=8, spread=0.25):
    y = np.zeros(int(sec * SR))
    for v in range(voices):
        det = (v - voices / 2) * spread / voices
        y += formant_voice(note + det * 0.1, sec, formants, seed=100 + v)
    return y


def norm(x, db=-1.0):
    x = x - np.mean(x)
    m = np.max(np.abs(x)) + 1e-9
    return x * (10 ** (db / 20) / m)


# ---------------------------------------------------------------------------------------------
def metal_chug():
    root = 40
    s = sum(ks(root + iv, 0.9, damp=0.975, bright=0.6, pick=0.13, seed=3 + k) for k, iv in enumerate([0, 7, 12]))
    s = hp(s, 70)
    s = drive(s * 9, 1.0, 0.08)
    s = cab(s) * env_ad(len(s), 0.001, 0.25)
    return norm(fade(s, out=0.08)), root


def power_chord():
    root = 40
    s = sum(ks(root + iv, 3.2, damp=0.9993, bright=0.65, pick=0.18, seed=11 + k) for k, iv in enumerate([0, 7, 12]))
    s = hp(s, 70)
    s = drive(s * 14, 1.0, 0.1)
    s = cab(s)
    return norm(fade(s, out=0.3)), root


def grind_bass():
    root = 28
    s = ks(root, 2.5, damp=0.998, bright=0.5, pick=0.2, seed=21)
    clean = lp(s, 600)
    d = cab(drive(hp(s, 120) * 8, 1.0, 0.05))
    return norm(fade(clean * 0.9 + d * 0.5, out=0.3)), root


def clean_guitar():
    root = 52
    s = ks(root, 3.5, damp=0.9985, bright=0.45, pick=0.22, seed=31)
    # a single-coil pickup: its resonance around 2.5 kHz, little above
    s = peak(s, 2500, 1.2, 4)
    s = lp(s, 4200, 2)
    s = peak(s, 100, 0.8, 2)
    return norm(fade(s, out=0.4)), root


def nylon_guitar():
    root = 52
    s = ks(root, 3.2, damp=0.9975, bright=0.25, pick=0.3, seed=33)
    s = peak(s, 105, 1.5, 4)
    s = peak(s, 220, 1.2, 3)
    s = lp(s, 4500, 2)
    return norm(fade(s, out=0.4)), root


def twelve_string():
    root = 52
    s = ks(root, 3.5, damp=0.9985, bright=0.75, pick=0.2, seed=35)
    s += 0.7 * ks(root + 12, 3.5, damp=0.998, bright=0.8, pick=0.15, seed=36)
    s += 0.5 * ks(root + 0.08, 3.5, damp=0.9985, bright=0.7, pick=0.25, seed=37)
    s = lp(s, 7000, 2)
    return norm(fade(s, out=0.4)), root


def dulcimer():
    root = 60
    s = ks(root, 3.0, damp=0.9995, bright=0.9, pick=0.08, seed=41) + ks(root + 0.06, 3.0, damp=0.9995, bright=0.9, pick=0.11, seed=42)
    s = peak(s, 3000, 1.0, 4)
    return norm(fade(s, out=0.4)), root


def kalimba():
    root = 72
    f = hz(root)
    y = modal([f, f * 5.95, f * 2.0 * 1.003, f * 11.5], [1, 0.25, 0.15, 0.06], [1.2, 0.12, 0.5, 0.05], 2.5)
    y += 0.05 * lp(rng.standard_normal(len(y)), 4000) * env_ad(len(y), 0.0005, 0.01)
    return norm(fade(y, out=0.3)), root


def anvil():
    root = 60
    f = hz(root)
    ratios = [1, 2.76, 5.40, 8.93, 13.34, 3.9, 7.1]
    y = modal([f * r for r in ratios], [1, 0.6, 0.45, 0.3, 0.2, 0.35, 0.25], [2.2, 1.6, 1.0, 0.6, 0.35, 1.2, 0.8], 3.5)
    y += 0.4 * hp(rng.standard_normal(len(y)), 2000) * env_ad(len(y), 0.0003, 0.015)
    return norm(fade(y, out=0.4)), root


def bowed_metal():
    root = 60
    f = hz(root)
    tt = t(4.5)
    n = len(tt)
    noise = rng.standard_normal(n) * np.minimum(1, tt / 1.2)
    y = np.zeros(n)
    for r_, g in zip([1, 2.32, 4.25, 6.63, 9.38, 1.51], [1, 0.7, 0.5, 0.35, 0.2, 0.4]):
        y += g * bp(noise, f * r_, 400)
    y *= 1 + 0.25 * np.sin(2 * np.pi * 0.7 * tt)
    return norm(fade(y, 0.3, 0.5)), root


def metal_scrape():
    root = 60
    tt = t(3.0)
    n = len(tt)
    noise = rng.standard_normal(n)
    grit = (rng.uniform(0, 1, n) < 0.02) * rng.standard_normal(n) * 4
    x = noise * 0.3 + grit
    f = hz(root) * (1 + 0.4 * np.sin(2 * np.pi * 0.35 * tt))
    y = np.zeros(n)
    # a slowly sliding resonator: processed in chunks
    hop = 256
    zi = None
    for k, r_ in enumerate([1, 2.7, 5.2]):
        out = np.zeros(n)
        for i in range(0, n, hop):
            fc = f[i] * r_
            b, a = signal.iirpeak(min(fc, SR * 0.45) / (SR / 2), 60)
            seg = x[i:i + hop]
            if k == 0 and i == 0:
                pass
            out[i:i + hop] = signal.lfilter(b, a, seg)
        y += out / (k + 1)
    y = hp(y, 200)
    return norm(fade(y, 0.05, 0.4)), root


def machine_hum():
    root = 36
    tt = t(4.0)
    f = hz(root)
    y = np.zeros(len(tt))
    for h in range(1, 24):
        y += (1 / h ** 0.8) * np.sin(2 * np.pi * f * h * tt + rng.uniform(0, 6)) * (1.4 if h % 2 else 0.6)
    rattle = hp(rng.standard_normal(len(tt)), 1500) * (0.5 + 0.5 * np.sign(np.sin(2 * np.pi * f * tt))) * 0.25
    y = drive(y * 0.5 + rattle, 1.5)
    y *= 1 + 0.15 * np.sin(2 * np.pi * 2.0 * tt)   # loops cleanly at 4 s (8 cycles)
    return norm(lp(y, 6000)), root


def piston_loop():
    root = 60
    sec = 4.0  # 120 bpm: two bars of eighths
    tt = t(sec)
    n = len(tt)
    y = np.zeros(n)
    step = int(SR * 0.25)
    for k in range(16):
        at = k * step
        hit = modal([hz(root) * r for r in (1, 2.4, 3.9, 6.1)], [1, .6, .4, .3], [.08, .05, .04, .03], 0.25)
        hit += 0.5 * hp(rng.standard_normal(len(hit)), 3000) * env_ad(len(hit), 0.0005, 0.02)
        g = 1.0 if k % 4 == 0 else 0.55 if k % 2 == 0 else 0.35
        e = min(n, at + len(hit))
        y[at:e] += g * hit[: e - at]
        # the hiss between
        hs = at + int(step * 0.5)
        he = min(n, hs + int(step * 0.4))
        y[hs:he] += 0.12 * hp(rng.standard_normal(he - hs), 4000) * np.hanning(he - hs)
    thump = np.sin(2 * np.pi * 50 * tt) * (np.exp(-((tt % 0.5) / 0.06)))
    y += 0.5 * thump
    return norm(y), root


def steam_hiss():
    root = 60
    tt = t(3.0)
    n = len(tt)
    y = hp(rng.standard_normal(n), 2500) * env_ad(n, 0.05, 0.9)
    y = peak(y, 6000, 1.0, 6)
    return norm(fade(y, 0.02, 0.3)), root


def riser():
    root = 60
    sec = 5.0
    tt = t(sec)
    n = len(tt)
    prog = tt / sec
    f = hz(root - 12) * 2 ** (prog * 3)
    ph = np.cumsum(f) / SR
    saw = sum(np.sin(2 * np.pi * ph * h) / h for h in range(1, 12)) * 0.4
    noise = hp(rng.standard_normal(n), 300)
    # noise brightening as it rises (chunked high-pass sweep)
    out = np.zeros(n)
    hop = 512
    for i in range(0, n, hop):
        fc = 300 + 9000 * prog[i] ** 2
        b, a = signal.butter(2, min(fc, SR * 0.45) / (SR / 2), "high")
        out[i:i + hop] = signal.lfilter(b, a, noise[i:i + hop])
    trem = 1 + 0.5 * np.sin(2 * np.pi * (2 + 14 * prog ** 2) * tt)
    y = (saw + 0.6 * out) * prog ** 1.6 * trem
    return norm(fade(y, 0.01, 0.02)), root


def downlifter():
    root = 60
    sec = 3.5
    tt = t(sec)
    n = len(tt)
    prog = tt / sec
    f = hz(root + 12) * 2 ** (-prog * 4)
    ph = np.cumsum(f) / SR
    y = np.sin(2 * np.pi * ph) + 0.4 * np.sin(4 * np.pi * ph)
    nz = rng.standard_normal(n)
    y += 0.6 * (lp(nz, 1000) + lp(hp(nz, 1000), 7000) * (1 - prog) ** 2)
    y *= (1 - prog) ** 1.5
    return norm(fade(y, 0.003, 0.1)), root


def impact():
    root = 36
    tt = t(3.5)
    n = len(tt)
    f = hz(root) * (1 + 1.5 * np.exp(-tt / 0.05))
    sub = np.sin(2 * np.pi * np.cumsum(f) / SR) * np.exp(-tt / 0.9)
    crack = hp(rng.standard_normal(n), 800) * np.exp(-tt / 0.04)
    ring = modal([hz(root + 24) * r for r in (1, 2.76, 5.4)], [0.3, 0.2, 0.1], [1.2, 0.8, 0.5], 3.5)
    tail = lp(rng.standard_normal(n), 900) * np.exp(-tt / 1.0) * 0.3
    y = drive(sub * 1.3, 1.2) + 0.6 * crack + ring + tail
    return norm(fade(y, 0.0005, 0.3)), root


def sub_drop():
    root = 36
    tt = t(2.5)
    f = hz(root + 12) * 2 ** (-tt / 2.5 * 1.0)
    y = np.sin(2 * np.pi * np.cumsum(f) / SR) * env_ad(len(tt), 0.003, 1.2)
    y = drive(y * 1.4, 1.0)
    return norm(fade(y, 0.002, 0.3)), root


def glitch():
    root = 60
    sec = 2.0
    n = int(sec * SR)
    y = np.zeros(n)
    at = 0
    r = np.random.default_rng(5)
    while at < n:
        ln = int(SR * r.choice([0.03, 0.06, 0.125, 0.0625]))
        f = hz(root) * r.choice([1, 2, 0.5, 1.5])
        tt = np.arange(ln) / SR
        kind = r.integers(0, 3)
        if kind == 0:
            seg = np.sign(np.sin(2 * np.pi * f * tt))
        elif kind == 1:
            seg = r.standard_normal(ln)
        else:
            seg = np.sin(2 * np.pi * f * tt * (1 + 3 * tt))
        bits = r.choice([3, 4, 6])
        seg = np.round(seg * 2 ** bits) / 2 ** bits
        seg *= np.hanning(ln) ** 0.2
        e = min(n, at + ln)
        y[at:e] = seg[: e - at] * r.uniform(0.4, 1.0)
        at += ln
    return norm(y), root


def choir(formants, root=57):
    y = ensemble(root, 4.5, formants)
    y = hp(y, 90)
    return norm(fade(y, 0.25, 0.4)), root


def choir_ah():
    return choir([(800, 80, 1.0), (1150, 90, 0.5), (2900, 120, 0.25), (3900, 130, 0.12)])


def choir_oo():
    return choir([(350, 60, 1.0), (600, 70, 0.4), (2400, 100, 0.08), (3300, 120, 0.04)])


def breath_pad():
    root = 60
    tt = t(4.5)
    n = len(tt)
    noise = rng.standard_normal(n)
    y = np.zeros(n)
    for h in range(1, 9):
        y += bp(noise, hz(root) * h, 120) / h ** 0.7
    y *= np.minimum(1, tt / 0.8) * (1 + 0.1 * np.sin(2 * np.pi * 0.3 * tt))
    return norm(fade(y, 0.3, 0.5)), root


def rust_drone():
    root = 36
    tt = t(4.0)
    n = len(tt)
    y = np.zeros(n)
    for k, d in enumerate([-0.11, 0.0, 0.07, 12.03, 7.02]):
        f = hz(root + d)
        ph = f * tt + rng.uniform(0, 1)
        y += (2 * (ph % 1) - 1) * (0.5 if d > 6 else 1.0)
    # a band-pass sweeping slowly (loops: 1 cycle per 4 s)
    out = np.zeros(n)
    hop = 512
    for i in range(0, n, hop):
        fc = 300 * 2 ** (2.5 * (0.5 + 0.5 * np.sin(2 * np.pi * tt[i] / 4.0)))
        b, a = signal.butter(2, [fc * 0.6 / (SR / 2), min(fc * 1.8, SR * 0.45) / (SR / 2)], "band")
        out[i:i + hop] = signal.lfilter(b, a, y[i:i + hop])
    crackle = (rng.uniform(0, 1, n) < 0.003) * rng.standard_normal(n) * 3
    out = drive(out * 0.8 + lp(y, 200) * 0.4, 1.3) + lp(crackle, 3000) * 0.3
    return norm(out), root


def ebow_guitar():
    root = 52
    tt = t(4.5)
    n = len(tt)
    f = hz(root) * (1 + 0.003 * np.sin(2 * np.pi * 5 * tt) * np.minimum(1, tt / 1.5))
    ph = np.cumsum(f) / SR
    y = sum(np.sin(2 * np.pi * ph * h + h) * (1 / h) * (1 if h % 2 else 0.7) for h in range(1, 20))
    y *= np.minimum(1, tt / 0.6)
    y = peak(y, 110, 1.0, 3)
    y = peak(y, 2400, 1.5, 5)
    y = drive(y * 1.5, 1.0, 0.1)
    y = cab(y)
    return norm(fade(y, 0.05, 0.5)), root


SOUNDS = [
    ("Metal Chug", metal_chug), ("Power Chord", power_chord), ("Grind Bass", grind_bass),
    ("Clean Guitar", clean_guitar), ("Nylon Guitar", nylon_guitar), ("Twelve String", twelve_string),
    ("Ebow Guitar", ebow_guitar), ("Dulcimer", dulcimer), ("Kalimba", kalimba),
    ("Anvil", anvil), ("Bowed Metal", bowed_metal), ("Metal Scrape", metal_scrape),
    ("Machine Hum", machine_hum), ("Piston Loop", piston_loop), ("Steam Hiss", steam_hiss),
    ("Rust Drone", rust_drone), ("Riser", riser), ("Downlifter", downlifter), ("Impact", impact),
    ("Sub Drop", sub_drop), ("Glitch", glitch), ("Choir Ah", choir_ah), ("Choir Oo", choir_oo),
    ("Breath Pad", breath_pad),
]


def read_bank(p):
    d = open(p, "rb").read()
    assert d[:4] == b"KSB1"
    at = 4
    count = struct.unpack_from("<I", d, at)[0]
    at += 4
    entries = []
    for _ in range(count):
        start = at
        kind = d[at]; at += 1
        l = struct.unpack_from("<H", d, at)[0]; at += 2
        cat = d[at:at + l].decode(); at += l
        l = struct.unpack_from("<H", d, at)[0]; at += 2
        at += l
        if kind == 0:
            fr, fl = struct.unpack_from("<HH", d, at); at += 4 + fr * fl * 2
        else:
            at += 1
            sz = struct.unpack_from("<I", d, at)[0]; at += 4 + sz
        entries.append((cat, d[start:at]))
    return entries


def sample_entry(cat, name, root, x):
    buf = io.BytesIO()
    sf.write(buf, x.astype(np.float32), SR, format="FLAC", subtype="PCM_16")
    flac = buf.getvalue()
    c, n = cat.encode(), name.encode()
    return struct.pack("<B", 1) + struct.pack("<H", len(c)) + c + struct.pack("<H", len(n)) + n + struct.pack("<BI", root, len(flac)) + flac


def main():
    path = sys.argv[1]
    entries = [e for e in read_bank(path) if e[0] != "Designed"]
    for name, fn in SOUNDS:
        x, root = fn()
        assert np.all(np.isfinite(x)), name
        entries.append(("Designed", sample_entry("Designed", name, root, x)))
        print(f"  {name:14s} root {root:3d}  {len(x) / SR:4.1f} s")
    out = b"KSB1" + struct.pack("<I", len(entries)) + b"".join(e[1] for e in entries)
    open(path, "wb").write(out)
    print(f"{len(entries)} entries, {len(out) / 1e6:.1f} MB")


if __name__ == "__main__":
    main()
