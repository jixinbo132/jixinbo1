# -*- coding: utf-8 -*-
"""
生成两份 Keil 工程（从模板 uvprojx 派生）：
  1) iSO-STM32.uvprojx          —— 原工程模式 USE_MONITOR=0 (DEMO_PHASE=4)
  2) iSO-STM32_Monitor.uvprojx  —— 新模块模式 USE_MONITOR=1 (双分屏+中文字库)

两份工程都包含全部源文件（font_cn.c / app_monitor.c），靠编译宏切换。
"""
import os, re, io

BASE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PROJDIR = os.path.join(BASE, "Project", "RVMDK（uv4）")
TPL = os.path.join(PROJDIR, "iSO-STM32.uvprojx")

with io.open(TPL, "r", encoding="utf-8") as f:
    tpl = f.read()

# 1) 在 USER 组加入两个新源文件（若尚未存在）
NEW_FILES = [
    ("font_cn.c", r"..\..\Firmware\src\font_cn.c"),
    ("app_monitor.c", r"..\..\Firmware\src\app_monitor.c"),
]
anchor = """            <File>
              <FileName>main.c</FileName>
              <FileType>1</FileType>
              <FilePath>..\\..\\Firmware\\src\\main.c</FilePath>
            </File>
"""
insert = anchor + "".join(
    """            <File>
              <FileName>%s</FileName>
              <FileType>1</FileType>
              <FilePath>%s</FilePath>
            </File>
""" % (n, p) for n, p in NEW_FILES
)
if "font_cn.c" not in tpl:
    assert anchor in tpl, "anchor main.c not found"
    tpl = tpl.replace(anchor, insert, 1)


def build(define, outname, path):
    s = tpl
    # 替换编译宏
    s = re.sub(r"(<Define>)[^<]*(</Define>)",
               lambda m: m.group(1) + define + m.group(2), s, count=1)
    # 替换输出名
    s = re.sub(r"(<OutputName>)[^<]*(</OutputName>)",
               lambda m: m.group(1) + outname + m.group(2), s, count=1)
    with io.open(path, "w", encoding="utf-8") as f:
        f.write(s)
    print("生成:", path)


# 原工程模式
build("STM32F10X_HD, USE_STDPERIPH_DRIVER, DEMO_PHASE=4, USE_TPAD=0, USE_MONITOR=0",
      "Fire_Navigator_P4", TPL)

# 新模块模式
mon = os.path.join(PROJDIR, "iSO-STM32_Monitor.uvprojx")
build("STM32F10X_HD, USE_STDPERIPH_DRIVER, DEMO_PHASE=3, USE_DHT11=1, USE_MONITOR=1",
      "TH_Monitor", mon)
