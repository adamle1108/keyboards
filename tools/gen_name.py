#!/usr/bin/env python3
"""Vẽ tên hiển thị ở nửa phải bằng font pixel tự thiết kế (nét dày 2 px)
và xuất ra src/name_img.c (ảnh `name_img`).

Đổi tên: sửa NAME rồi chạy  python3 tools/gen_name.py  (thêm --preview để xem).
Nếu tên có chữ chưa có trong GLYPHS, thêm hình chữ đó vào GLYPHS.
"""
import sys
from pathlib import Path

NAME = "Duc Le"

CAP_H = 12          # chiều cao chữ hoa
X_H = 9             # chiều cao chữ thường
GAP = 2             # khoảng cách giữa hai chữ
SPACE_W = 5         # độ rộng dấu cách

# '#' = điểm sáng. Chữ hoa cao CAP_H dòng, chữ thường cao X_H dòng (đặt sát đáy).
GLYPHS = {
    "D": [
        "########..",
        "#########.",
        "##.....###",
        "##......##",
        "##......##",
        "##......##",
        "##......##",
        "##......##",
        "##......##",
        "##.....###",
        "#########.",
        "########..",
    ],
    "L": ["##......"] * 10 + ["########", "########"],
    "u": [
        "##....##",
        "##....##",
        "##....##",
        "##....##",
        "##....##",
        "##....##",
        "##...###",
        "########",
        ".###..##",
    ],
    "c": [
        "..######",
        ".#######",
        "###.....",
        "##......",
        "##......",
        "##......",
        "###.....",
        ".#######",
        "..######",
    ],
    "e": [
        "..####..",
        ".######.",
        "##....##",
        "########",
        "########",
        "##......",
        "##....##",
        ".######.",
        "..####..",
    ],
}


def render(text):
    cols = []  # mỗi phần tử là một cột pixel cao CAP_H
    for i, ch in enumerate(text):
        if ch == " ":
            cols += [[0] * CAP_H for _ in range(SPACE_W)]
            continue
        if ch not in GLYPHS:
            sys.exit(f"Chưa có hình cho chữ '{ch}' trong GLYPHS")
        rows = GLYPHS[ch]
        top = CAP_H - len(rows)
        w = max(len(r) for r in rows)
        for x in range(w):
            col = [0] * CAP_H
            for y, r in enumerate(rows):
                if x < len(r) and r[x] == "#":
                    col[top + y] = 1
            cols.append(col)
        if i + 1 < len(text) and text[i + 1] != " ":
            cols += [[0] * CAP_H for _ in range(GAP)]
    return [[cols[x][y] for x in range(len(cols))] for y in range(CAP_H)]


def emit_c(path, rows):
    h, w = len(rows), len(rows[0])
    stride = (w + 7) // 8
    data = [0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xFF]  # palette: 0 = trong suốt, 1 = "đen" LVGL = điểm sáng trên OLED SSD1306
    for row in rows:
        packed = [0] * stride
        for x, v in enumerate(row):
            if v:
                packed[x // 8] |= 0x80 >> (x % 8)
        data += packed
    lines = ["    " + ", ".join(f"0x{b:02X}" for b in data[i : i + 16]) + "," for i in range(0, len(data), 16)]
    path.write_text(
        f"/* Tự sinh bởi tools/gen_name.py (tên: \"{NAME}\") — đừng sửa tay. */\n"
        "#include <lvgl.h>\n\n"
        "static const uint8_t name_img_map[] = {\n" + "\n".join(lines) + "\n};\n\n"
        "const lv_img_dsc_t name_img = {\n"
        "    .header.cf = LV_IMG_CF_INDEXED_1BIT,\n"
        "    .header.always_zero = 0,\n"
        "    .header.reserved = 0,\n"
        f"    .header.w = {w},\n"
        f"    .header.h = {h},\n"
        "    .data_size = sizeof(name_img_map),\n"
        "    .data = name_img_map,\n"
        "};\n"
    )


if __name__ == "__main__":
    rows = render(NAME)
    if "--preview" in sys.argv:
        for r in rows:
            print("  " + "".join("█" if v else "·" for v in r))
        print(f"  {len(rows[0])}x{len(rows)} px")
    elif "--json" in sys.argv:
        import json
        print(json.dumps(["".join("1" if v else "0" for v in r) for r in rows]))
    else:
        emit_c(Path(__file__).resolve().parent.parent / "src" / "name_img.c", rows)
        print("wrote src/name_img.c")
