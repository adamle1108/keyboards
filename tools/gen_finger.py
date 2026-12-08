#!/usr/bin/env python3
"""Vẽ các khung hình bàn tay giơ ngón giữa (pixel art) và xuất ra src/finger_img.c.

Màn OLED gắn dọc trên bàn phím, nên "lên trên" của bàn tay ứng với chiều +x
của màn hình (về phía đầu cắm cáp).

Khung hình:
  finger_fist  - nắm tay, ngón giữa gập
  finger_half  - ngón giữa đang giơ lên
  finger_full  - ngón giữa giơ thẳng
  finger_flash - giơ thẳng kèm tia sáng quanh đầu ngón

Chạy: python3 tools/gen_finger.py [--preview]
"""
import sys
from pathlib import Path

W, H = 32, 76  # W = chiều ngang thật (= chiều cao màn), H = chiều dọc thật (cắt ở cổ tay)


def draw(middle_top, flash=False):
    img = [[0] * W for _ in range(H)]

    def fill(r0, r1, c0, c1, v=1):
        for r in range(r0, r1 + 1):
            for c in range(c0, c1 + 1):
                if 0 <= r < H and 0 <= c < W:
                    img[r][c] = v

    def finger(r0, r1, c0, c1):
        fill(r0 + 2, r1, c0, c1)
        fill(r0 + 1, r0 + 1, c0 + 1, c1 - 1)
        fill(r0, r0, c0 + 2, c1 - 2)

    # Ngón giữa
    finger(middle_top, 52, 12, 18)
    if middle_top <= 20:
        t = middle_top
        fill(t + 3, t + 3, 14, 16, 0)  # móng tay
        fill(t + 4, t + 8, 14, 14, 0)
        fill(t + 4, t + 8, 16, 16, 0)
    if middle_top <= 10:
        fill(19, 19, 13, 17, 0)        # nếp gấp đốt ngón
    if middle_top <= 25:
        fill(31, 31, 13, 17, 0)

    # Ba ngón gập
    finger(36, 54, 3, 10)
    finger(37, 54, 20, 25)
    finger(41, 54, 27, 30)

    # Nắm tay
    fill(52, 72, 2, 30)
    fill(72, 72, 2, 3, 0)
    fill(72, 72, 29, 30, 0)
    fill(53, 53, 3, 10, 0)
    fill(53, 53, 20, 25, 0)
    fill(53, 53, 27, 30, 0)
    if middle_top >= 30:
        fill(53, 53, 12, 18, 0)        # ngón giữa cũng gập như các ngón khác

    # Ngón cái vắt ngang
    fill(57, 57, 2, 19, 0)
    fill(64, 64, 2, 19, 0)
    fill(58, 63, 20, 20, 0)
    fill(57, 57, 20, 20, 1)
    fill(64, 64, 20, 20, 1)
    fill(59, 62, 16, 16, 0)

    # Cổ tay và cổ áo
    fill(73, 80, 8, 24)
    fill(82, 87, 5, 27)

    if flash:
        # Tia sáng chéo hai bên đầu ngón và một tia thẳng phía trên
        for i in range(4):
            fill(1 + i, 1 + i, 6 + i, 6 + i)
            fill(1 + i, 1 + i, 25 - i, 25 - i)
        fill(10, 10, 4, 8)
        fill(10, 10, 23, 27)
        for i in range(3):
            fill(14 + i, 14 + i, 8 - i, 8 - i)
            fill(14 + i, 14 + i, 23 + i, 23 + i)
    return img


FRAMES = {
    "finger_fist": draw(36),
    "finger_half": draw(18),
    "finger_full": draw(0),
    "finger_flash": draw(0, flash=True),
}


def screen_pixels(img):
    """Xoay sang tọa độ màn hình: x = H-1-r (đỉnh ngón ở bên phải), y = c."""
    return [[img[H - 1 - x][y] for x in range(H)] for y in range(W)]


def emit_c(path):
    w, h = H, W
    stride = (w + 7) // 8
    out = [
        "/* Tự sinh bởi tools/gen_finger.py — đừng sửa tay. */",
        "#include <lvgl.h>",
        "",
    ]
    for name, img in FRAMES.items():
        data = [0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xFF]  # palette: 0 = trong suốt, 1 = "đen" LVGL = điểm sáng trên OLED SSD1306
        for row in screen_pixels(img):
            packed = [0] * stride
            for x, v in enumerate(row):
                if v:
                    packed[x // 8] |= 0x80 >> (x % 8)
            data += packed
        out.append(f"static const uint8_t {name}_map[] = {{")
        for i in range(0, len(data), 16):
            out.append("    " + ", ".join(f"0x{b:02X}" for b in data[i : i + 16]) + ",")
        out += [
            "};",
            "",
            f"const lv_img_dsc_t {name} = {{",
            "    .header.cf = LV_IMG_CF_INDEXED_1BIT,",
            "    .header.always_zero = 0,",
            "    .header.reserved = 0,",
            f"    .header.w = {w},",
            f"    .header.h = {h},",
            f"    .data_size = sizeof({name}_map),",
            f"    .data = {name}_map,",
            "};",
            "",
        ]
    path.write_text("\n".join(out))


if __name__ == "__main__":
    if "--preview" in sys.argv:
        for name, img in FRAMES.items():
            print(name)
            for r in img[:56]:
                print("  " + "".join("█" if v else "·" for v in r))
    elif "--json" in sys.argv:
        import json
        print(json.dumps({n: ["".join("1" if v else "0" for v in row) for row in screen_pixels(i)]
                          for n, i in FRAMES.items()}))
    else:
        emit_c(Path(__file__).resolve().parent.parent / "src" / "finger_img.c")
        print("wrote src/finger_img.c")
