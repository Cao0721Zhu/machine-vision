# -*- coding: utf-8 -*-
"""生成第十一周作业测试图：一张普通图和一张曝光不足（暗部藏字）的图。"""
from PIL import Image, ImageDraw, ImageFont

W, H = 640, 480

def get_font(size):
    for p in [r"C:\Windows\Fonts\arial.ttf", r"C:\Windows\Fonts\segoeui.ttf"]:
        try:
            return ImageFont.truetype(p, size)
        except Exception:
            pass
    return ImageFont.load_default()

# ---- 图1：普通测试图（渐变 + 几何图形），用于练习1/2 ----
img1 = Image.new("RGB", (W, H))
d1 = ImageDraw.Draw(img1)
for y in range(H):
    g = int(255 * y / H)
    d1.line([(0, y), (W, y)], fill=(g, g, g))
d1.rectangle([40, 40, 240, 200], fill=(220, 40, 40))
d1.ellipse([380, 40, 580, 200], fill=(40, 90, 220))
d1.polygon([(320, 260), (220, 420), (420, 420)], fill=(40, 200, 90))
d1.text((30, 440), "Gamma / Histogram test image", fill=(255, 255, 0), font=get_font(20))
img1.save(r"G:\Desktop\WorkBuddy\2026-11-11-15-33-56\week11-homework\test_normal.jpg", quality=92)
print("saved test_normal.jpg")

# ---- 图2：曝光不足，暗部藏字，用于练习3 ----
img2 = Image.new("RGB", (W, H), (28, 28, 28))
d2 = ImageDraw.Draw(img2)
# 背景有一些极暗的纹理
for x in range(0, W, 20):
    d2.line([(x, 0), (x, H)], fill=(34, 34, 34))
# 隐藏文字：比背景稍亮一点点，正常肉眼几乎看不清
d2.text((70, 180), "HIDDEN MESSAGE", fill=(46, 46, 46), font=get_font(48))
d2.text((150, 260), "gamma < 1 reveals me", fill=(44, 44, 44), font=get_font(22))
img2.save(r"G:\Desktop\WorkBuddy\2026-11-11-15-33-56\week11-homework\test_hidden.jpg", quality=92)
print("saved test_hidden.jpg")
