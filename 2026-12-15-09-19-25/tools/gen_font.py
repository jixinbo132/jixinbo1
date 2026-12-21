# -*- coding: utf-8 -*-
"""
生成 ILI9341 液晶屏用的字库 C 文件。
输出:
  Project/Inc/font.h   字库声明 + 汉字索引宏
  Project/BSP/font.c   字模数据
字模格式: 逐行扫描, 高位在前(MSB first), 每个字 宽/8 字节每行。
"""
import os
from PIL import Image, ImageDraw, ImageFont

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FONT_PATH = r"C:\Windows\Fonts\simhei.ttf"      # 黑体
OUT_H = os.path.join(ROOT, "Project", "Inc", "font.h")
OUT_C = os.path.join(ROOT, "Project", "BSP", "font.c")

# 界面用到的汉字: (汉字, C宏名)
HZ = [
    ("温", "HZ_WEN"),   ("湿", "HZ_SHI"),   ("度", "HZ_DU"),
    ("实", "HZ_SHI_SHI"),("时", "HZ_SHI_JIAN"),("监", "HZ_JIAN"),
    ("测", "HZ_CE"),    ("当", "HZ_DANG"),  ("前", "HZ_QIAN"),
    ("数", "HZ_SHU"),   ("据", "HZ_JU"),    ("统", "HZ_TONG"),
    ("计", "HZ_JI"),    ("最", "HZ_ZUI"),   ("高", "HZ_GAO"),
    ("低", "HZ_DI"),    ("采", "HZ_CAI"),   ("样", "HZ_YANG"),
    ("次", "HZ_CI"),    ("运", "HZ_YUN"),   ("行", "HZ_XING"),
    ("间", "HZ_JIAN_G"),("正", "HZ_ZHENG"), ("常", "HZ_CHANG"),
    ("异", "HZ_YI"),    ("按", "HZ_AN"),    ("键", "HZ_JIAN_KEY"),
    ("切", "HZ_QIE"),   ("换", "HZ_HUAN"),  ("分", "HZ_FEN"),
    ("屏", "HZ_PING"),  ("平", "HZ_PING_AVG"),("均", "HZ_JUN"),
    ("历", "HZ_LI"),    ("史", "HZ_SHI_HIS"),("传", "HZ_CHUAN"),
    ("感", "HZ_GAN"),   ("器", "HZ_QI"),    ("故", "HZ_GU"),
    ("障", "HZ_ZHANG"), ("提", "HZ_TI"),    ("示", "HZ_SHI_TIP"),
    ("请", "HZ_QING"),  ("等", "HZ_DENG"),  ("待", "HZ_DAI"),
    ("读", "HZ_READ"),  ("取", "HZ_QU"),    ("成", "HZ_CHENG"),
    ("功", "HZ_GONG"),  ("失", "HZ_SHI_FAIL"),("败", "HZ_BAI"),
    ("值", "HZ_ZHI"),   ("状", "HZ_ZHUANG"),("态", "HZ_TAI"),
    ("面", "HZ_MIAN"),  ("报", "HZ_BAO"),   ("警", "HZ_JING"),
    ("上", "HZ_SHANG"), ("下", "HZ_XIA"),   ("返", "HZ_FAN"),
    ("回", "HZ_HUI"),   ("秒", "HZ_MIAO"),  ("累", "HZ_LEI"),
    ("定", "HZ_DING"),  ("周", "HZ_ZHOU"),  ("期", "HZ_QI_PERIOD"),
]

# 生成的 ASCII 8x16: 0x20~0x7E
# 大字数字 16x32: 0-9 . - C % 空格
BIG_CHARS = "0123456789.-C% "


def render_center(ch, font, W, H):
    img = Image.new("L", (W, H), 0)
    d = ImageDraw.Draw(img)
    bbox = d.textbbox((0, 0), ch, font=font)
    tw, th = bbox[2] - bbox[0], bbox[3] - bbox[1]
    x = (W - tw) // 2 - bbox[0]
    y = (H - th) // 2 - bbox[1]
    d.text((x, y), ch, font=font, fill=255)
    px = img.load()
    out = []
    for yy in range(H):
        for bx in range(0, W, 8):
            b = 0
            for k in range(8):
                xx = bx + k
                if xx < W and px[xx, yy] >= 128:
                    b |= (1 << (7 - k))
            out.append(b)
    return out


def fmt_array(name, data, per_line=16):
    lines = ["const unsigned char %s[] = {" % name]
    cur = "    "
    for i, v in enumerate(data):
        cur += "0x%02X," % v
        if (i + 1) % per_line == 0:
            lines.append(cur)
            cur = "    "
        else:
            cur += " "
    if cur.strip():
        lines.append(cur.rstrip())
    lines.append("};")
    return "\n".join(lines)


def main():
    f16 = ImageFont.truetype(FONT_PATH, 16)
    f32 = ImageFont.truetype(FONT_PATH, 32)

    # 汉字 16x16
    hz_data = []
    for ch, _ in HZ:
        hz_data.extend(render_center(ch, f16, 16, 16))

    # ASCII 8x16
    ascii_data = []
    for code in range(0x20, 0x7F):
        ascii_data.extend(render_center(chr(code), f16, 8, 16))

    # 大字 16x32
    big_data = []
    for ch in BIG_CHARS:
        big_data.extend(render_center(ch, f32, 16, 32))

    # ---- font.h ----
    h = ["#ifndef __FONT_H", "#define __FONT_H",
         "", "/* 本文件由 tools/gen_font.py 自动生成, 请勿手动修改 */",
         "", "#ifdef __cplusplus", 'extern "C" {', "#endif", "",
         "/* 16x16 汉字点阵, 每行2字节, 共32字节/字 */",
         "extern const unsigned char hz_16x16[];",
         "/* 8x16 ASCII 点阵, 0x20~0x7E, 16字节/字 */",
         "extern const unsigned char ascii_8x16[];",
         "/* 16x32 大数字点阵, 对应字串 \"0123456789.-C% \" */",
         "extern const unsigned char big_16x32[];",
         "", "/* 汉字索引宏 */"]
    for idx, (ch, macro) in enumerate(HZ):
        h.append("#define %-16s %d  /* %s */" % (macro, idx, ch))
    h += ["", "/* 大字索引: 用 BIG_IDX(c) 取大字在 big_16x32 中的序号 */",
          "#define BIG_IDX(c)  ((c)>='0'&&(c)<='9') ? ((c)-'0') : \\",
          "                 ((c)=='.')?10 : ((c)=='-')?11 : ((c)=='C')?12 : \\",
          "                 ((c)=='%')?13 : 14",
          "", "#ifdef __cplusplus", "}", "#endif", "", "#endif"]
    with open(OUT_H, "w", encoding="utf-8") as fp:
        fp.write("\n".join(h) + "\n")

    # ---- font.c ----
    c = ["/* 本文件由 tools/gen_font.py 自动生成, 请勿手动修改 */",
         '#include "font.h"', "", fmt_array("hz_16x16", hz_data, 16), "",
         fmt_array("ascii_8x16", ascii_data, 16), "",
         fmt_array("big_16x32", big_data, 16), ""]
    with open(OUT_C, "w", encoding="utf-8") as fp:
        fp.write("\n".join(c) + "\n")

    print("汉字数:", len(HZ), " 汉字字模字节:", len(hz_data))
    print("ASCII 字模字节:", len(ascii_data))
    print("大字字模字节:", len(big_data))
    print("输出:", OUT_H)
    print("输出:", OUT_C)


if __name__ == "__main__":
    main()
