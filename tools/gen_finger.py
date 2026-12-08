#!/usr/bin/env python3
"""Vẽ bàn tay giơ ngón giữa (pixel art) và xuất ra src/finger_img.c.

Hình được vẽ theo hướng nhìn thật của bàn phím: màn OLED gắn dọc, nên
"lên trên" của bàn tay ứng với chiều +x của màn hình (về phía đầu cắm cáp).
Chạy: python3 tools/gen_finger.py [--preview]
"""
import sys
from pathlib import Path

W, H = 32, 88  # W = chiều ngang thật (= chiều cao màn), H = chiều dọc thật
img = [[0] * W for _ in range(H)]


def fill(r0, r1, c0, c1, v=1):
    for r in range(r0, r1 + 1):
        for c in range(c0, c1 + 1):
            if 0 <= r < H and 0 <= c < W:
                img[r][c] = v


def finger(r0, r1, c0, c1):
    """Ngón tay có đầu bo tròn."""
    fill(r0 + 2, r1, c0, c1)
    fill(r0 + 1, r0 + 1, c0 + 1, c1 - 1)
    fill(r0, r0, c0 + 2, c1 - 2)


# Ngón giữa dựng thẳng
finger(0, 52, 12, 18)
fill(3, 3, 14, 16, 0)       # móng tay
fill(4, 8, 14, 14, 0)
fill(4, 8, 16, 16, 0)
fill(19, 19, 13, 17, 0)     # nếp gấp đốt ngón
fill(31, 31, 13, 17, 0)

# Ba ngón gập (nhìn thấy đốt ngón ở hai bên)
finger(36, 54, 3, 10)       # ngón trỏ
finger(37, 54, 20, 25)      # ngón áp út
finger(41, 54, 27, 30)      # ngón út

# Nắm tay
fill(52, 72, 2, 30)
fill(72, 72, 2, 3, 0)
fill(72, 72, 29, 30, 0)
fill(53, 53, 3, 10, 0)      # mép đầu các ngón gập
fill(53, 53, 20, 25, 0)
fill(53, 53, 27, 30, 0)

# Ngón cái vắt ngang (vẽ bằng đường viền tối)
fill(57, 57, 2, 19, 0)
fill(64, 64, 2, 19, 0)
fill(58, 63, 20, 20, 0)
fill(57, 57, 20, 20, 1)
fill(64, 64, 20, 20, 1)
fill(59, 62, 16, 16, 0)     # móng ngón cái

# Cổ tay và cổ áo
fill(73, 80, 8, 24)
fill(82, 87, 5, 27)


def screen_pixels():
    """Xoay sang tọa độ màn hình: x = H-1-r (đỉnh ngón ở bên phải), y = c."""
    return [[img[H - 1 - x][y] for x in range(H)] for y in range(W)]


def emit_c(path):
    rows = screen_pixels()
    w, h = H, W
    stride = (w + 7) // 8
    data = [0x00, 0x00, 0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF]  # palette: đen, trắng
    for row in rows:
        packed = [0] * stride
        for x, v in enumerate(row):
            if v:
                packed[x // 8] |= 0x80 >> (x % 8)
        data += packed
    lines = []
    for i in range(0, len(data), 16):
        lines.append("    " + ", ".join(f"0x{b:02X}" for b in data[i : i + 16]) + ",")
    path.write_text(
        "/* Tự sinh bởi tools/gen_finger.py — đừng sửa tay. */\n"
        "#include <lvgl.h>\n\n"
        f"#define FINGER_W {w}\n#define FINGER_H {h}\n\n"
        "static const uint8_t finger_map[] = {\n" + "\n".join(lines) + "\n};\n\n"
        "const lv_img_dsc_t finger_img = {\n"
        "    .header.cf = LV_IMG_CF_INDEXED_1BIT,\n"
        "    .header.always_zero = 0,\n"
        "    .header.reserved = 0,\n"
        f"    .header.w = {w},\n"
        f"    .header.h = {h},\n"
        "    .data_size = sizeof(finger_map),\n"
        "    .data = finger_map,\n"
        "};\n"
    )


if __name__ == "__main__":
    if "--preview" in sys.argv:
        print("Hướng nhìn thật (bàn phím đặt trước mặt):")
        for r in img:
            print("  " + "".join("█" if v else "·" for v in r))
        print("\nTrên màn hình (128x32, phần bàn tay):")
        for row in screen_pixels():
            print("  " + "".join("█" if v else " " for v in row))
    else:
        emit_c(Path(__file__).resolve().parent.parent / "src" / "finger_img.c")
        print("wrote src/finger_img.c")
