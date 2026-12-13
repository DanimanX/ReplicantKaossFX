#!/usr/bin/env python3
# Generates a neon cyberpunk promo GIF for the REPLICANT acid FX collection.
import os, math
import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

W, H = 1200, 675
FPS = 12
OUT = "/tmp/replicant_gif/frames"
os.makedirs(OUT, exist_ok=True)

FONT_BIG = "/System/Library/Fonts/Helvetica.ttc"
FONT_MONO = "/System/Library/Fonts/Monaco.ttf"

# (name, color, wave-type)
EFFECTS = [
    ("ACID CHORUS",  (0,255,255),   "chorus"),
    ("DUB DELAY",    (68,136,255),  "delay"),
    ("GRANULAR",     (255,68,255),  "granular"),
    ("ACID PHASER",  (170,102,255), "phaser"),
    ("FLANGER",      (0,255,204),   "flanger"),
    ("AUTO WAH",     (255,136,0),   "autowah"),
    ("RESO SWEEP",   (255,51,85),   "resosweep"),
    ("CRUSH DELAY",  (255,221,0),   "crushdelay"),
    ("TAPE STOP",    (255,102,170), "tapestop"),
    ("RING MOD",     (68,255,136),  "ringmod"),
    ("TREMOLO",      (170,255,0),   "tremolo"),
    ("DISTORTION",   (255,85,34),   "distortion"),
    ("SPACE REVERB", (102,204,255), "reverb"),
    ("STUTTER",      (204,68,255),  "stutter"),
    ("FILTER DRIVE", (255,34,136),  "filterdrive"),
]

def make_wave(kind, phase, n=W):
    x = np.linspace(0, 1, n)
    # acid-ish base: sawtooth + sine harmonics
    saw = 2*((3*x + phase) % 1.0) - 1.0
    base = 0.6*saw + 0.4*np.sin(2*np.pi*(3*x + phase))
    y = base.copy()
    if kind == "chorus":
        y = base + 0.5*np.sin(2*np.pi*(3*x + phase*1.3) + 2*np.sin(2*np.pi*phase))
    elif kind == "delay":
        y = base.copy()
        for k, g in [(0.12,0.6),(0.24,0.4),(0.36,0.25)]:
            y += g*np.roll(base, int(k*n))
    elif kind == "granular":
        gate = (np.sin(2*np.pi*(20*x) + phase*10) > 0.2).astype(float)
        y = base*gate + 0.3*np.roll(base, int(0.05*n))*gate
    elif kind == "phaser":
        y = base*0.7 + 0.5*np.sin(2*np.pi*(6*x + phase) + np.sin(2*np.pi*(3*x+phase)))
    elif kind == "flanger":
        y = base + 0.6*np.roll(base, int((0.02+0.02*np.sin(2*np.pi*phase))*n))
    elif kind == "autowah":
        env = 0.5+0.5*np.sin(2*np.pi*(2*x) + phase*4)
        y = base*env
    elif kind == "resosweep":
        fc = 0.3+0.7*(0.5+0.5*np.sin(2*np.pi*phase))
        y = base*np.exp(-((x-fc)**2)/0.02)*2
    elif kind == "crushdelay":
        q = np.round(base*4)/4
        y = q + 0.5*np.roll(q, int(0.15*n))
    elif kind == "tapestop":
        stretch = 1.0 + 0.5*(0.5+0.5*np.sin(2*np.pi*phase))
        idx = (x*stretch*n).astype(int) % n
        y = base[idx]*0.8
    elif kind == "ringmod":
        y = base*np.sin(2*np.pi*(40*x) + phase*20)
    elif kind == "tremolo":
        y = base*(0.5+0.5*np.sin(2*np.pi*(8*x) + phase*8))
    elif kind == "distortion":
        y = np.tanh(base*4)
    elif kind == "reverb":
        y = base.copy()
        for k in range(1,6):
            y += (0.6**k)*np.roll(base, int(0.06*k*n))
        y *= 0.6
    elif kind == "stutter":
        sl = int(0.08*n)
        rep = np.tile(base[:sl], n//sl+1)[:n]
        y = rep*(np.arange(n)//sl % 2 == 0) + base*0.3
    elif kind == "filterdrive":
        y = np.tanh(base*2)*0.7 + 0.3*np.sin(2*np.pi*(9*x+phase))
    # normalize
    m = np.max(np.abs(y)) or 1.0
    return y/m

def draw_glow_line(img, pts, color, width=3, glow=10):
    layer = Image.new("RGBA", img.size, (0,0,0,0))
    d = ImageDraw.Draw(layer)
    d.line(pts, fill=color+(255,), width=width, joint="curve")
    glow_layer = layer.filter(ImageFilter.GaussianBlur(glow))
    img.alpha_composite(glow_layer)
    img.alpha_composite(glow_layer)
    img.alpha_composite(layer)

def draw_glow_text(img, text, font, color, center, glow=12):
    layer = Image.new("RGBA", img.size, (0,0,0,0))
    d = ImageDraw.Draw(layer)
    d.text(center, text, font=font, fill=color+(255,), anchor="mm")
    g = layer.filter(ImageFilter.GaussianBlur(glow))
    img.alpha_composite(g); img.alpha_composite(g)
    img.alpha_composite(layer)

def background(t):
    img = Image.new("RGBA", (W,H), (8,8,18,255))
    d = ImageDraw.Draw(img)
    # grid
    for gx in range(0, W, 60):
        d.line([(gx,0),(gx,H)], fill=(20,24,48,255), width=1)
    for gy in range(0, H, 60):
        d.line([(0,gy),(W,gy)], fill=(20,24,48,255), width=1)
    # scanlines
    for sy in range(0, H, 4):
        d.line([(0,sy),(W,sy)], fill=(0,0,0,60), width=1)
    # vignette
    vig = Image.new("L", (W,H), 0)
    dv = ImageDraw.Draw(vig)
    dv.ellipse([-W*0.3,-H*0.3,W*1.3,H*1.3], fill=255)
    vig = vig.filter(ImageFilter.GaussianBlur(120))
    black = Image.new("RGBA",(W,H),(0,0,0,255))
    img = Image.composite(img, black, vig)
    return img

def waveform_pts(y, cy, amp):
    n = len(y)
    return [(i, cy - y[i]*amp) for i in range(0, n, 4)]

font_name = ImageFont.truetype(FONT_BIG, 64)
font_sub = ImageFont.truetype(FONT_MONO, 26)
font_big = ImageFont.truetype(FONT_BIG, 96)
font_url = ImageFont.truetype(FONT_MONO, 30)

def effect_frame(idx, f, nframes):
    name, color, kind = EFFECTS[idx]
    phase = f/nframes
    img = background(phase)
    y = make_wave(kind, phase)
    pts = waveform_pts(y, H//2, 120)
    draw_glow_line(img, pts, color)
    draw_glow_text(img, name, font_name, color, (W//2, 110))
    draw_glow_text(img, "REPLICANT  ·  NTS-3 kaoss pad kit", font_sub, (200,210,255), (W//2, H-90))
    draw_glow_text(img, f"{idx+1:02d}/15", font_sub, color, (W-90, 60))
    return img

def intro_frame(f, nframes):
    img = background(f/nframes)
    t = f/nframes
    col = (0,255,255)
    draw_glow_text(img, "REPLICANT", font_big, col, (W//2, H//2-60))
    draw_glow_text(img, "15 ACID FX  ·  ONE DEV_ID", font_sub, (255,68,255), (W//2, H//2+40))
    draw_glow_text(img, "github.com/DanimanX/ReplicantKaossFX", font_url, (160,170,220), (W//2, H//2+110))
    return img

def outro_frame(f, nframes):
    img = background(f/nframes)
    draw_glow_text(img, "REPLICANT", font_big, (255,34,136), (W//2, H//2-70))
    draw_glow_text(img, "15 EFFECTS  ·  NTS-3 KAOSS PAD KIT", font_sub, (0,255,255), (W//2, H//2+30))
    draw_glow_text(img, "github.com/DanimanX/ReplicantKaossFX", font_url, (200,210,255), (W//2, H//2+100))
    return img

# render
fi = 0
N = 8
for f in range(N):
    intro_frame(f, N).convert("RGB").save(f"{OUT}/frame_{fi:04d}.png"); fi+=1
for idx in range(15):
    for f in range(N):
        effect_frame(idx, f, N).convert("RGB").save(f"{OUT}/frame_{fi:04d}.png"); fi+=1
for f in range(10):
    outro_frame(f, 10).convert("RGB").save(f"{OUT}/frame_{fi:04d}.png"); fi+=1
print("frames:", fi)