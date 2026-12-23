"""Render the Prison Manor field guide from Blender sections and UE door records.

The black linework and door markers are measured. Room fills, headings and stair
arrows are editorial annotations and have to be reviewed if the scene changes.
"""
import argparse
import json
import math
from functools import lru_cache
from pathlib import Path

import numpy as np
from PIL import Image, ImageColor, ImageDraw, ImageFont


WIDTH = 2200
AA = 2
EDGE = 110
TOP = 317
PAPER = "#FAF7EF"
ROOM = "#F1E7D6"
HALL = "#DCEAE6"
GARDEN = "#E4E9D2"
INK = "#223635"
MUTED = "#586765"
TEAL = "#135F59"
BERRY = "#872F40"
BRASS = "#94611C"
RULE = "#B9AB90"
SERIF = "times.ttf"
SANS = "arialbd.ttf"
CJK = "msyh.ttc"
BOLD = "msyhbd.ttc"

# West, south, east, north in metres. Each sheet has its own scale.
LEVELS = {
    "1F": ((-28.6, -11.7, 35.3, 52.2), "主楼与北院", "GROUND FLOOR",
           "从玄关东侧主梯上二楼。去地下一层，穿过 09 号彩窗门，沿东侧廊走到北端。"),
    "2F": ((-28.6, -8.1, 35.3, 25.2), "二楼大厅与东西两翼", "UPPER FLOOR",
           "从楼梯平台进入二楼大厅，向西过北廊到娱乐室，向东穿过图书室到东南画廊。"),
    "B1": ((-28.6, -13.2, 35.3, 41.6), "地下通道与牢房", "BASEMENT  1",
           "楼梯下方的三岔口通往三处区域。北侧的电梯上站需从一楼水精屋进入。"),
    "B2": ((11.1, 23.3, 44.1, 40.3), "地下操作室与冷冻室", "BASEMENT  2",
           "出电梯向东穿过 50 号门，进入操作室。49 号门双向上锁，沿北墙寻找通风口。"),
}

# Rectangles give the background tint, not clear dimensions. Empty areas do not
# imply access. These annotations are deliberately kept separate from the cuts.
ZONES = {
    "1F": [
        (ROOM, -23.2, 39.7, -14.4, 50.75),
        *((ROOM, x-3.1, 31.35, x+3.1, 36.6) for x in (6, 14, 22)),
        (ROOM, -26.7, 23.35, -4, 27.4), (ROOM, -26.7, 27.4, -17.15, 31.7),
        (HALL, -11.9, 23.35, -8.9, 27.4), (HALL, -26.7, 17.85, -4, 23.35),
        (ROOM, -26.7, 6.95, -17.1, 17.85), (GARDEN, -17.1, 4.75, -4, 17.85),
        (ROOM, -26.7, -2.1, -4, 4.65), (ROOM, -19.65, -6.15, -4, -2.1),
        (ROOM, -4, 8.65, 8.1, 23.35), (HALL, -4, -6.2, 8.15, 8.65),
        (HALL, -1.5, -9.3, 3.4, -6.2), (HALL, 8.15, -7.25, 13.55, 14.7),
        (HALL, 13.45, -7.25, 21.65, -2.3), (HALL, 21.65, -7.25, 24.9, -3.35),
        (ROOM, 13.55, -2.3, 21.65, 20.7), (ROOM, 21.65, -3.35, 33.1, 20.7),
    ],
    "2F": [
        (HALL, -26.7, 17.85, -4, 23.4), (ROOM, -26.7, 1.2, -17.1, 17.85),
        (HALL, -26.7, -2.1, -14.6, 1.2), (HALL, -18.55, -6.1, -14.45, -1.9),
        (ROOM, -14.45, -6.1, -6.7, 4.8), (ROOM, -4, 8.65, 8.15, 23.3),
        (HALL, -4, 6.15, 8.15, 8.65), (ROOM, 8.15, 6.15, 17.5, 19.6),
        (HALL, 11.6, -2.3, 14.1, 6.15), (HALL, 8.15, -6.1, 19.6, -2.3),
    ],
    "B1": [
        (ROOM, 12.1, 33, 15.3, 35.2), (HALL, 12.1, 35.2, 16.9, 39.35),
        (HALL, 15.3, 33, 16.9, 35.2), (ROOM, -25.45, 17.95, 9.45, 24.6),
        (HALL, -25.45, 15.6, 9.45, 17.95), (HALL, 4.5, -3.5, 8.7, 15.6),
        (HALL, -15.25, 7.5, 12.8, 10.6), (HALL, 11.1, 10.6, 13.6, 14.65),
        (HALL, -15.25, 1.3, -11.1, 7.6), (ROOM, -17.8, -6.8, -8.35, 1.3),
        (HALL, 8.7, -3.5, 32.55, 0.26), (ROOM, 12.7, 0.26, 32.55, 6.0),
        (ROOM, 12.7, -9.5, 32.55, -3.5),
    ],
    "B2": [
        (HALL, 13.75, 32.7, 16, 35.3), (HALL, 16, 31.7, 23.7, 36.3),
        (ROOM, 23.87, 30.1, 31.65, 37.9), (ROOM, 32.0, 24.6, 43.0, 37.65),
    ],
}

# Text anchors. Optional fields: pixel size, ink and English gloss.
LABELS = {
    "1F": [
        (-18.85, 42.0, "仓库", 41, INK, "STORE"),
        (6, 33.85, "地精屋"), (14, 33.85, "水精屋"), (22, 33.85, "火精屋"),
        (-21.9, 27.7, "医务室", 41, INK, "INFIRMARY"),
        (-14.4, 25.32, "杂物室", 34), (-6.55, 25.32, "女厕", 36),
        (-10.4, 29.45, "日光房", 36), (-10.4, 20.6, "中庭走廊", 38, TEAL),
        (-21.9, 12.1, "淋浴室", 41, INK, "SHOWERS"),
        (-10.45, 12.25, "中庭", 46, TEAL, "COURTYARD"),
        (-20.6, 1.28, "布草间"), (-9.1, -0.8, "接客室"),
        (2.1, 16.05, "会客厅", 44, INK, "SALON"),
        (0.55, 1.6, "玄关大厅", 43, TEAL, "FOYER"), (0.95, -7.85, "门廊", 32, TEAL),
        (10.75, 4.45, "东侧廊", 36, TEAL), (17.5, 17.75, "厨房"),
        (17.6, 6.1, "食堂", 42, INK, "DINING"),
        (16.5, -4.83, "审判庭前廊", 37, TEAL),
        (27.4, 7.5, "审判庭", 45, INK, "TRIBUNAL"),
    ],
    "2F": [
        (-15.35, 20.55, "北廊", 40, TEAL, "NORTH GALLERY"),
        (-21.95, 9.7, "娱乐室", 44, INK, "RECREATION"),
        (-22.95, -0.56, "南廊", 34, TEAL),
        (-16.48, -4.25, "平台", 32, TEAL), (-10.6, -0.95, "诺亚的画室", 37),
        (-10.5, 5.87, "阳台", 29, TEAL),
        (-10.5, 11.77, "中庭上空", 37, MUTED),
        (2.1, 16, "二楼大厅", 43, INK, "UPPER HALL"),
        (-1.0, 7.35, "楼梯平台", 32, TEAL), (1.0, 0.3, "玄关挑空", 36, MUTED),
        (12.9, 14.0, "图书室", 39, INK, "LIBRARY"),
        (13.95, -4.3, "东南画廊", 39, TEAL), (27.35, 7.5, "审判庭上空", 37, MUTED),
    ],
    "B1": [
        *((-22.65 + 5*i, 22.15, f"牢房 {i + 1}", 32) for i in range(7)),
        (-10.55, 16.69, "牢房过道", 31, TEAL), (6.65, 13.9, "北廊", 32, TEAL),
        (-6.45, 9.04, "西廊", 35, TEAL), (6.65, 9.04, "三岔口", 33, TEAL),
        (6.65, 2.98, "南廊", 32, TEAL), (-13.06, -1.71, "焚烧炉室", 40, INK, "FURNACE"),
        (22.5, -1.61, "惩罚室过道", 35, TEAL),
        *((15.2 + 4.96*i, 3.12, f"惩罚室 {i + 1}", 29) for i in range(4)),
        *((15.2 + 4.96*i, -6.54, f"惩罚室 {i + 5}", 29) for i in range(4)),
        (5.35, 35.6, "水精屋下方", 39, INK, "WATER LODGE"),
    ],
    "B2": [
        (14.8, 34, "电梯", 38, TEAL), (19.73, 34, "电梯前厅", 45, TEAL, "LANDING"),
        (27.75, 34, "操作室", 47, INK, "CONTROL ROOM"),
        (38.72, 32.24, "冷冻室", 47, INK, "COLD STORAGE"),
    ],
}

# Marks in metres, separate from the surveyed geometry.
VOID = {
    "2F": [(-17.0, 4.9, -4.2, 17.7), (-3.8, -6.0, 8.0, 6.1), (21.8, -3.2, 32.8, 20.4)],
}

# Stair direction on this sheet, labels deliberately outside the stair symbol.
STAIRS = {
    "1F": [(6.35, -1.38, 6.0, 2.4, "2F", -2.5), (12.2, 13.56, 9.6, 1.5, "B1", 8.52)],
    "2F": [(6.35, 6.0, -1.38, 2.4, "1F", -2.5)],
    "B1": [(12.2, 9.6, 13.56, 1.5, "1F", None)],
}

KEYS = {
    "1F": [(-18.79, 7.45, "绳索", -21.9, 5.82), (15.8, 35.2, "暗梯", 14, 38.7)],
    "B1": [(-13.1, -3.92, "绳索", -13.1, -8.65), (14.26, 34, "电梯至 B2", 20.7, 34),
           (16.13, 38.6, "暗梯至 1F", 20.7, 38.6)],
    "B2": [(26.82, 37.8, "通风口", 26.82, 39.33), (33.08, 37.62, "通风口", 33.08, 39.33)],
}


@lru_cache(maxsize=None)
def font(name, size):
    return ImageFont.truetype(name, round(size * AA))


def pt(x, y):
    return round(x * AA), round(y * AA)


class Sheet:
    def __init__(self, level):
        self.level = level
        self.box, self.heading, self.en, self.nav = LEVELS[level]
        west, south, east, north = self.box
        self.q = (WIDTH - EDGE*2) / (east - west)
        self.bottom = round(TOP + self.q * (north-south))
        self.height = self.bottom + 254
        self.image = Image.new("RGB", pt(WIDTH, self.height), PAPER)
        self.draw = ImageDraw.Draw(self.image)

    def xy(self, x, y):
        return EDGE + (x-self.box[0])*self.q, TOP + (self.box[3]-y)*self.q

    def line(self, a, b, color=RULE, width=1.5):
        self.draw.line((pt(*a), pt(*b)), fill=color, width=round(width * AA))

    def diamond(self, x, y, radius, color):
        self.draw.polygon([pt(x-radius, y), pt(x, y-radius), pt(x+radius, y), pt(x, y+radius)], color)

    def text(self, x, y, value, size=36, color=INK, face=BOLD, align="mm", bg=None):
        # Anchor by visible ink so Chinese and Latin scripts share a baseline.
        ft = font(face, size)
        l, t, r, b = self.draw.textbbox((0, 0), value, font=ft)
        xpos, ypos = pt(x, y)
        xpos -= round({"l": l, "m": (l+r)/2, "r": r}[align[0]])
        ypos -= round((t+b)/2)
        if bg:
            pad = AA*5
            self.draw.rectangle((xpos+l-pad, ypos+t-pad, xpos+r+pad, ypos+b+pad), fill=bg)
        self.draw.text((xpos, ypos), value, font=ft, fill=color)

    def frame(self):
        self.draw.rectangle((pt(40, 40), pt(WIDTH-40, self.height-40)), outline=RULE, width=AA*2)
        self.text(EDGE, 160, self.level, 128, BERRY, SERIF, "lm")
        self.line((342, 97), (342, 222), BRASS, 2)
        self.text(388, 117, "Prison Manor · 监牢    /    " + self.en, 28, BRASS, BOLD, "lm")
        self.text(386, 192, self.heading, 61, INK, BOLD, "lm")
        self.line((EDGE, 268), (WIDTH-EDGE, 268), BRASS, 2)
        self.diamond(EDGE, 268, 7, BRASS)
        self.diamond(WIDTH-EDGE, 268, 7, BRASS)
        # Draw a metric scale with two equal units on each independently scaled sheet.
        x = WIDTH-EDGE-175
        length = 5*self.q
        for i in (1, 2):
            self.draw.rectangle((pt(x-i*length, 169), pt(x-(i-1)*length, 186)),
                                fill=INK if i == 2 else PAPER, outline=INK, width=2*AA)
        for i, word in enumerate(("10 m", "5", "0")):
            self.text(x-i*length, 136, word, 29, INK, SERIF)
        cx = WIDTH-EDGE-51
        self.text(cx, 99, "N", 32, INK, SERIF)
        self.draw.polygon([pt(cx, 130), pt(cx-25, 216), pt(cx, 199)], INK)
        self.draw.line([pt(cx, 130), pt(cx+25, 216), pt(cx, 199)], INK, width=2*AA)

    def grid(self):
        west, south, east, north = self.box
        # Outer grid ticks in the same X/Y convention as Blender.
        for x in range(math.ceil(west/5)*5, math.ceil(east), 5):
            self.line(self.xy(x, north), self.xy(x, south), "#E9E2D6", 1)
            if x % 10 == 0:
                self.text(self.xy(x, north)[0], TOP-17, str(x), 23, MUTED, SERIF)
        for y in range(math.ceil(south/5)*5, math.ceil(north), 5):
            self.line(self.xy(west, y), self.xy(east, y), "#E9E2D6", 1)
            if y % 10 == 0:
                self.text(EDGE-32, self.xy(west, y)[1], str(y), 23, MUTED, SERIF)

    def paint(self):
        for color, left, bot, right, top in ZONES[self.level]:
            p = self.xy(left, top)
            q = self.xy(right, bot)
            self.draw.rectangle((pt(*p), pt(*q)), color)
        if self.level == "1F":
            self.draw.pieslice((pt(*self.xy(-14.62,31.78)), pt(*self.xy(-6.12,23.28))),180,360,GARDEN)
        for left, bot, right, top in VOID.get(self.level, []):
            x, y = self.xy(left, top)
            x1, y1 = self.xy(right, bot)
            for k in range(0, round(x1-x+y1-y), 16):
                self.line((max(x, x+k-y1+y), min(y1, y+k)),
                          (min(x1, x+k), max(y, y+k-x1+x)), "#D8D4C9", 1.4)

        # Save the base colours under room labels before adding linework.
        self.label_bg = {}
        self.swatches = [ImageColor.getrgb(c) for c in (ROOM, HALL, GARDEN)]
        for x, y, *_ in LABELS[self.level]:
            background = self.image.getpixel(pt(*self.xy(x, y)))
            self.label_bg[x, y] = background if background in self.swatches else PAPER

    def mesh(self, data):
        west, south, east, north = self.box
        for name in sorted(data):
            if not name.startswith(self.level + "_"):
                continue
            g = data[name]
            # Keep cross-sections only, excluding isolated trees outside the buildings.
            x = 0.5 * (g[:,0] + g[:,2])
            y = 0.5 * (g[:,1] + g[:,3])
            valid = (west<x) & (x<east) & (south<y) & (y<north)
            if self.level == "1F":
                valid &= ((y<32.7) | ((x<-13) & (x>-24) & (y<51.8)) |
                          ((x>1) & (x<26) & (y<37.7)))
            if self.level == "2F":
                valid &= (y < 23.9) & (y > -7.25)
            lines = g[valid].reshape(-1,2)
            pts = np.rint(((lines-[west,north])*[self.q,-self.q] + [EDGE,TOP])*AA).astype(np.int32)
            for coords in pts.reshape(-1,4).tolist():
                self.draw.line(coords, fill=INK, width=round(1.65*AA))

    def names(self):
        for x, y, name, *options in LABELS[self.level]:
            size, ink, english = options + [38, INK, ""][len(options):]
            xp, yp = self.xy(x,y)
            self.text(xp, yp-(19 if english else 0), name, size, ink, bg=self.label_bg[x,y])
            if english:
                self.text(xp, yp+26, english, 22, ink, SANS, bg=self.label_bg[x,y])

    def stairs(self):
        for x, y0, y1, w, label, label_y in STAIRS.get(self.level, []):
            x0, y0 = self.xy(x,y0)
            _, y1 = self.xy(x,y1)
            dx = (w/2)*self.q
            sign = 1 if y1>y0 else -1
            self.draw.rectangle((pt(x0-dx,min(y0,y1)),pt(x0+dx,max(y0,y1))),HALL,TEAL,2*AA)
            for y in np.linspace(y0,y1,int(abs(y1-y0)/13)):
                self.line((x0-dx,y),(x0+dx,y),TEAL,1.2)
            self.line((x0,y0+sign*6),(x0,y1-sign*9),HALL,12)
            self.line((x0,y0+sign*6),(x0,y1-sign*9),TEAL,4)
            self.draw.polygon([pt(x0,y1-sign*3),pt(x0-10,y1-sign*23),pt(x0+10,y1-sign*23)],TEAL)
            if label_y is None:
                leader = x0 + 90
                self.line((x0, y1), (leader, y1), TEAL, 3)
                self.text(leader+40, y1, label, 30, TEAL, SANS, bg=PAPER)
            else:
                self.text(*self.xy(x,label_y),label,30,TEAL,SANS,bg=HALL)

    def mark(self, x, y, kind, label=None):
        if kind == "auto":
            self.draw.ellipse((pt(x-25,y-25),pt(x+25,y+25)),BERRY,PAPER,3*AA)
        elif kind == "open":
            self.diamond(x, y, 34, PAPER)
            self.diamond(x, y, 30, BRASS)
        else:
            self.draw.rectangle((pt(x-24,y-24),pt(x+24,y+24)),INK,PAPER,3*AA)
        if label:
            self.text(x, y, label, 25, "white", SANS)

    def doors(self, records):
        for d in records:
            kind = "open" if d["style"] == "open" else "locked" if d["motion"] == "locked" else "auto"
            self.mark(*self.xy(d["x"],d["y"]), kind, f'{d["id"]:02d}')
        for x, y, name, lx, ly in KEYS.get(self.level, []):
            a = self.xy(x, y)
            b = self.xy(lx, ly)
            self.line(a, b, PAPER, 8)
            self.line(a, b, TEAL, 3)
            self.diamond(*a, 18, PAPER)
            self.diamond(*a, 13, TEAL)
            self.text(*b, name, 32, TEAL, BOLD, bg=PAPER)

    def footer(self):
        y = self.bottom + 92
        self.line((EDGE,y-54), (WIDTH-EDGE,y-54), BRASS, 2)
        self.mark(EDGE+23,y,"auto","ID")
        self.text(EDGE+67, y, "自动门", 33, INK, CJK, "lm")
        self.mark(EDGE+308,y,"open","ID")
        self.text(EDGE+352, y, "常开", 33, INK, CJK, "lm")
        self.mark(EDGE+555,y,"locked","ID")
        self.text(EDGE+599, y, "上锁", 33, INK, CJK, "lm")
        self.diamond(EDGE+806, y, 14, TEAL)
        self.text(EDGE+843, y, "机关", 33, INK, CJK, "lm")
        self.text(WIDTH-EDGE, y, "门号对应 Paths.json   /   轴网单位为米", 31, MUTED, CJK, "rm")
        self.text(EDGE, y+70, self.nav, 35, TEAL, BOLD, "lm")

    def save(self, path):
        self.image.resize((WIDTH, self.height), Image.Resampling.LANCZOS).save(path)


def load_doors(path):
    levels = {key: [] for key in LEVELS}
    seen = set()
    for door in json.loads(path.read_text(encoding="utf-8-sig"))["doors"]:
        z = door["z"]
        level = "B2" if z < -6 else "B1" if z < 0 else "1F" if z < 3 else "2F"
        l,b,r,t = LEVELS[level][0]
        if not (l < door["x"] < r and b < door["y"] < t) or door["id"] in seen:
            raise ValueError(f'Review placement or duplicate door {door["id"]}')
        seen.add(door["id"])
        levels[level].append(door)
    return levels


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("sections", type=Path)
    parser.add_argument("paths", type=Path)
    parser.add_argument("--out", type=Path, default=Path(__file__).resolve().parents[2] / "Docs" / "Plans")
    args = parser.parse_args()
    args.out.mkdir(exist_ok=True, parents=True)
    doors = load_doors(args.paths)
    with np.load(args.sections, allow_pickle=False) as cuts:
        for key, entries in doors.items():
            if not any(name.startswith(key + "_") for name in cuts):
                raise ValueError(f"No section for {key}")
            sheet = Sheet(key)
            sheet.frame()
            sheet.grid()
            sheet.paint()
            sheet.mesh(cuts)
            sheet.stairs()
            sheet.names()
            sheet.doors(entries)
            sheet.footer()
            sheet.save(args.out / (key + ".png"))
            print(key, len(entries), "door markers")


if __name__ == "__main__":
    main()
