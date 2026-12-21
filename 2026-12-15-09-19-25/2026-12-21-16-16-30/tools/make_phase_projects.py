# -*- coding: utf-8 -*-
"""
按任务书生成 5 个阶段工程的 uvprojx（基于当前 iSO-STM32.uvprojx 模板）：
  Phase1  LCD 基础显示（英文/数字）
  Phase2  XPT2046 触摸 + back/abort 虚拟按键
  Phase3  + DHT11 温湿度
  Phase4  + 分屏显示
  Phase4_TPAD  Phase4 + 电容按键拓展（PA0）

阶段开关由编译宏 DEMO_PHASE 控制（app_config.h 用 #ifndef 包裹，编译宏优先）。
每个工程用不同 OutputName，便于产出独立 hex。
"""
import os, re, io

BASE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PROJDIR = os.path.join(BASE, "Project", "RVMDK（uv4）")
TPL = os.path.join(PROJDIR, "iSO-STM32.uvprojx")

with io.open(TPL, "r", encoding="utf-8") as f:
    tpl = f.read()

PHASES = [
    ("Phase1", "STM32F10X_HD, USE_STDPERIPH_DRIVER, DEMO_PHASE=1, USE_MONITOR=0", "Fire_P1_Basic"),
    ("Phase2", "STM32F10X_HD, USE_STDPERIPH_DRIVER, DEMO_PHASE=2, USE_MONITOR=0", "Fire_P2_Touch"),
    ("Phase3", "STM32F10X_HD, USE_STDPERIPH_DRIVER, DEMO_PHASE=3, USE_MONITOR=0", "Fire_P3_DHT11"),
    ("Phase4", "STM32F10X_HD, USE_STDPERIPH_DRIVER, DEMO_PHASE=4, USE_MONITOR=0", "Fire_P4_Split"),
    ("Phase4_TPAD", "STM32F10X_HD, USE_STDPERIPH_DRIVER, DEMO_PHASE=4, USE_TPAD=1, USE_MONITOR=0", "Fire_P4_TPAD"),
]

for name, define, outname in PHASES:
    s = tpl
    s = re.sub(r"(<Define>)[^<]*(</Define>)",
               lambda m: m.group(1) + define + m.group(2), s, count=1)
    s = re.sub(r"(<OutputName>)[^<]*(</OutputName>)",
               lambda m: m.group(1) + outname + m.group(2), s, count=1)
    path = os.path.join(PROJDIR, "Phase_%s.uvprojx" % name)
    with io.open(path, "w", encoding="utf-8") as f:
        f.write(s)
    print("生成:", os.path.basename(path), "->", outname)
