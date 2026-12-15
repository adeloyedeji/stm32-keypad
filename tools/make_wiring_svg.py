"""Generate docs/wiring.svg: NUCLEO-F401RE + 20x4 I2C LCD + 4x4 keypad."""
import sys

W, H = 1240, 1120
out = []
a = out.append
FONT = "font-family='Helvetica,Arial,sans-serif'"
MONO = "font-family='Menlo,Consolas,monospace'"
C = {"5v": "#d62728", "3v3": "#ff7f0e", "gnd": "#222222", "sda": "#1f77b4", "scl": "#e6b800",
     "osda": "#2ca02c", "oscl": "#9467bd",
     "row": "#17becf", "col": "#e377c2"}

a(f"<svg xmlns='http://www.w3.org/2000/svg' width='{W}' height='{H}' viewBox='0 0 {W} {H}'>")
a("<rect width='100%' height='100%' fill='#ffffff'/>")
a(f"<text x='30' y='40' {FONT} font-size='24' font-weight='bold' fill='#111'>NUCLEO-F401RE keypad lock: breadboard wiring (20x4 LCD + OLED + keypad)</text>")
a(f"<text x='30' y='64' {FONT} font-size='14' fill='#555'>16 jumper wires in total. Colours are only a suggestion; every wire is labelled at both ends. Power the Nucleo from USB.</text>")

# ---------------- Nucleo ----------------
nx, ny, nw = 30, 100, 300
pins = [
    ("CN6", "+5V", "",     "5v",  "+5V rail"),
    ("CN6", "GND", "",     "gnd", "GND rail"),
    ("CN6", "3V3", "",     "3v3", "OLED VCC (3.3 V only)"),
    ("CN5", "D14", "PB9",  "sda", "LCD SDA"),
    ("CN5", "D15", "PB8",  "scl", "LCD SCL"),
    ("CN9", "D7",  "PA8",  "oscl", "OLED SCL"),
    ("CN9", "D5",  "PB4",  "osda", "OLED SDA"),
    ("CN5", "D9",  "PC7",  "row", "Keypad 1  R1"),
    ("CN5", "D10", "PB6",  "row", "Keypad 2  R2"),
    ("CN5", "D11", "PA7",  "row", "Keypad 3  R3"),
    ("CN5", "D12", "PA6",  "row", "Keypad 4  R4"),
    ("CN8", "A0",  "PA0",  "col", "Keypad 5  C1"),
    ("CN8", "A1",  "PA1",  "col", "Keypad 6  C2"),
    ("CN8", "A2",  "PA4",  "col", "Keypad 7  C3"),
    ("CN8", "A3",  "PB0",  "col", "Keypad 8  C4"),
]
step = 44
nh = 110 + step * len(pins)
a(f"<rect x='{nx}' y='{ny}' width='{nw}' height='{nh}' rx='14' fill='#f4f6fb' stroke='#3b4a6b' stroke-width='2'/>")
a(f"<text x='{nx+20}' y='{ny+32}' {FONT} font-size='18' font-weight='bold' fill='#3b4a6b'>NUCLEO-F401RE</text>")
a(f"<text x='{nx+20}' y='{ny+52}' {FONT} font-size='12' fill='#667'>header  /  Arduino pin  /  STM32 pin</text>")
px = nx + nw
for i, (hdr, ard, stm, col, dest) in enumerate(pins):
    y = ny + 84 + i * step
    if i in (3, 5, 7, 11):
        a(f"<line x1='{nx+10}' x2='{nx+nw-10}' y1='{y-22}' y2='{y-22}' stroke='#d0d6e2'/>")
    a(f"<text x='{nx+20}' y='{y+5}' {MONO} font-size='14' fill='#667'>{hdr}</text>")
    a(f"<text x='{nx+80}' y='{y+5}' {MONO} font-size='16' font-weight='bold' fill='#111'>{ard}</text>")
    a(f"<text x='{nx+150}' y='{y+5}' {MONO} font-size='15' fill='#3b4a6b'>{stm}</text>")
    a(f"<line x1='{px}' x2='{px+70}' y1='{y}' y2='{y}' stroke='{C[col]}' stroke-width='5' stroke-linecap='round'/>")
    a(f"<circle cx='{px}' cy='{y}' r='6' fill='#c9a227' stroke='#7a5f00'/>")
    a(f"<text x='{px+80}' y='{y+5}' {FONT} font-size='15' fill='{C[col]}' font-weight='bold'>&#8594; {dest}</text>")
a(f"<text x='{nx+20}' y='{ny+nh-32}' {FONT} font-size='12' fill='#667'>D14/D15 are the top two pins of CN5</text>")
a(f"<text x='{nx+20}' y='{ny+nh-14}' {FONT} font-size='12' fill='#667'>(labelled SDA/SCL on the board).</text>")

# ---------------- 20x4 LCD with backpack ----------------
lx, ly, lw, lh = 600, 100, 610, 230
a(f"<rect x='{lx}' y='{ly}' width='{lw}' height='{lh}' rx='10' fill='#2f8f3a' stroke='#1d5e25' stroke-width='2'/>")
a(f"<rect x='{lx+40}' y='{ly+22}' width='{lw-140}' height='150' rx='4' fill='#3355cc' stroke='#1a2a66' stroke-width='3'/>")
for r, t in enumerate(["=== HW DETECTION ===", "MCU  F401RE 512KB  v", "LCD 0x27  OLED 0x3Cv", "KPD  press a key..."]):
    t = t.replace("v", "&#10003;") if t.endswith("v") else t
    a(f"<text x='{lx+55}' y='{ly+55+r*34}' {MONO} font-size='19' fill='#e8f0ff' xml:space='preserve'>{t}</text>")
a(f"<text x='{lx+40}' y='{ly+lh-18}' {FONT} font-size='14' fill='#fff' font-weight='bold'>2004A LCD 20x4 + I2C backpack (PCF8574)</text>")
# backpack header on the right edge
bx = lx + lw - 70
a(f"<rect x='{bx}' y='{ly+40}' width='56' height='150' rx='4' fill='#111' stroke='#000'/>")
a(f"<text x='{bx+28}' y='{ly+32}' {FONT} font-size='12' text-anchor='middle' fill='#fff'>backpack</text>")
bp = [("GND", "gnd", "GND rail"), ("VCC", "5v", "+5V rail"), ("SDA", "sda", "D14 (PB9)"), ("SCL", "scl", "D15 (PB8)")]
for i, (n, col, dest) in enumerate(bp):
    y = ly + 64 + i * 34
    a(f"<circle cx='{bx+44}' cy='{y}' r='6' fill='#c9a227' stroke='#7a5f00'/>")
    a(f"<text x='{bx+8}' y='{y+5}' {MONO} font-size='13' fill='#fff' font-weight='bold'>{n}</text>")
    a(f"<line x1='{bx+44}' x2='{bx+44}' y1='{y}' y2='{y}' stroke='{C[col]}'/>")
# labels for backpack pins below the LCD
for i, (n, col, dest) in enumerate(bp):
    y = ly + lh + 30 + i * 26
    a(f"<rect x='{lx+300}' y='{y-12}' width='14' height='14' fill='{C[col]}'/>")
    a(f"<text x='{lx+322}' y='{y}' {FONT} font-size='15' fill='{C[col]}' font-weight='bold'>{n} &#8594; {dest}</text>")
a(f"<text x='{lx}' y='{ly+lh+30}' {FONT} font-size='14' fill='#111' font-weight='bold'>LCD backpack, 4 wires:</text>")
a(f"<text x='{lx}' y='{ly+lh+52}' {FONT} font-size='13' fill='#555'>Match the names printed</text>")
a(f"<text x='{lx}' y='{ly+lh+70}' {FONT} font-size='13' fill='#555'>next to the backpack pins.</text>")
a(f"<text x='{lx}' y='{ly+lh+96}' {FONT} font-size='13' fill='#555'>Contrast: blue pot on the backpack.</text>")
a(f"<text x='{lx}' y='{ly+lh+114}' {FONT} font-size='13' fill='#555'>Keep the LED jumper fitted (backlight).</text>")

# ---------------- OLED ----------------
ox, oy = 900, 520
a(f"<rect x='{ox}' y='{oy}' width='150' height='140' rx='8' fill='#1d3f8f' stroke='#0d2050'/>")
a(f"<rect x='{ox+30}' y='{oy+30}' width='110' height='84' fill='#05070d'/>")
for r, t in enumerate(["SYSTEM UPTIME", "01:23:45", "OPEN 00:00:07"]):
    fs = 18 if r == 1 else 9
    a(f"<text x='{ox+85}' y='{oy+52+r*26}' {MONO} font-size='{fs}' text-anchor='middle' fill='#9fd8ff'>{t}</text>")
op = [("GND", "gnd", "GND rail"), ("VCC", "3v3", "3V3 (CN6 pin 4)"), ("SCL", "oscl", "D7 (PA8)"), ("SDA", "osda", "D5 (PB4)")]
for i, (n, col, dest) in enumerate(op):
    y = oy + 36 + i * 22
    a(f"<circle cx='{ox+12}' cy='{y}' r='5' fill='#c9a227' stroke='#7a5f00'/>")
    a(f"<line x1='{ox+12}' x2='{ox-40}' y1='{y}' y2='{y}' stroke='{C[col]}' stroke-width='5' stroke-linecap='round'/>")
    a(f"<text x='{ox-48}' y='{y+5}' {FONT} font-size='14' text-anchor='end' fill='{C[col]}' font-weight='bold'>{dest} &#8592; {n}</text>")
a(f"<text x='{ox-160}' y='{oy-12}' {FONT} font-size='14' fill='#111' font-weight='bold'>0.96in OLED 128x64 (SSD1306), own I2C bus</text>")
a(f"<text x='{ox+75}' y='{oy+160}' {FONT} font-size='12' text-anchor='middle' fill='#555'>off until the correct PIN</text>")

# ---------------- Keypad ----------------
kx0, ky0, kw, kh = 900, 800, 300, 230
a(f"<rect x='{kx0}' y='{ky0}' width='{kw}' height='{kh}' rx='14' fill='#222' stroke='#000'/>")
keys = ["123A", "456B", "789C", "*0#D"]
for r, row in enumerate(keys):
    for c, ch in enumerate(row):
        red = ch in "ABCD*#"
        x = kx0 + 30 + c * 64
        y = ky0 + 22 + r * 50
        a(f"<rect x='{x}' y='{y}' width='50' height='40' rx='6' fill='{'#d43c3c' if red else '#2d4fd6'}'/>")
        a(f"<text x='{x+25}' y='{y+27}' {FONT} font-size='20' text-anchor='middle' fill='#fff' font-weight='bold'>{ch}</text>")
rx = kx0 - 10
names = ["R1", "R2", "R3", "R4", "C1", "C2", "C3", "C4"]
dests = ["D9", "D10", "D11", "D12", "A0", "A1", "A2", "A3"]
rstep = 26
ry0 = ky0 + 22
a(f"<rect x='{rx-40}' y='{ry0-14}' width='40' height='{rstep*8+6}' fill='#e8e4d8' stroke='#aaa'/>")
for i in range(8):
    y = ry0 + i * rstep
    col = "row" if i < 4 else "col"
    a(f"<line x1='{rx-40}' x2='{rx-150}' y1='{y}' y2='{y}' stroke='{C[col]}' stroke-width='5' stroke-linecap='round'/>")
    a(f"<circle cx='{rx-40}' cy='{y}' r='5' fill='#c9a227' stroke='#7a5f00'/>")
    a(f"<text x='{rx-20}' y='{y+5}' {MONO} font-size='12' text-anchor='middle' fill='#111' font-weight='bold'>{i+1}</text>")
    a(f"<text x='{rx-160}' y='{y+5}' {FONT} font-size='14' text-anchor='end' fill='{C[col]}' font-weight='bold'>{dests[i]} &#8592; {names[i]}</text>")
a(f"<text x='{kx0-60}' y='{ky0-34}' {FONT} font-size='14' fill='#111' font-weight='bold'>4x4 membrane keypad</text>")
a(f"<text x='{kx0-60}' y='{ky0-16}' {FONT} font-size='13' fill='#555'>Ribbon pin 1 = leftmost, keys facing you</text>")

a(f"<text x='30' y='{H-72}' {FONT} font-size='13' fill='#333'><tspan font-weight='bold'>Power rails:</tspan> Nucleo +5V (CN6 pin 5) to the red rail, GND (CN6 pin 6) to the blue rail. The LCD backpack runs on 5 V (PB8/PB9 are 5 V tolerant).</text>")
a(f"<text x='30' y='{H-50}' {FONT} font-size='13' fill='#333'><tspan font-weight='bold'>OLED:</tspan> VCC to 3V3 (CN6 pin 4), not 5 V, and NOT on the LCD's SDA/SCL wires: it has its own bus on D7/D5 so its 3.3 V chip never sees the LCD's 5 V pull-ups.</text>")
a(f"<text x='30' y='{H-28}' {FONT} font-size='13' fill='#333'><tspan font-weight='bold'>Keypad:</tspan> no power or resistors needed; the firmware enables the STM32's internal pull-ups.</text>")
a("</svg>")
open(sys.argv[1], "w").write("\n".join(out))
