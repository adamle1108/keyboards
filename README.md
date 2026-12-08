# zmk-config cho Corne (OLED 128x32)

Màn hình OLED:
- Nửa trái: hoạt hình bàn tay giơ ngón giữa (nắm tay, ngón giữa bật lên, tia sáng nhấp nháy, gập xuống, lặp lại). Cột trái thu nhỏ: kết nối và pin ở trên, tên layer ở dưới. Khi bàn phím rảnh, hoạt hình dừng lại.
- Nửa phải: kết nối, pin và chữ **duclv**.

- Sửa hình/khung hình: chỉnh `tools/gen_finger.py`; nhịp hoạt hình ở mảng `finger_steps` trong `src/status_screen.c`. Sau khi chỉnh generator, chạy `python3 tools/gen_finger.py --preview` để xem, rồi `python3 tools/gen_finger.py` để sinh lại `src/finger_img.c`.
- Đổi chữ: sửa `CONFIG_CUSTOM_OLED_NAME` trong `config/corne.conf`.
- Đổi bố cục: sửa `src/status_screen.c`.
- Keymap: `config/corne.keymap` (keymap mặc định của ZMK cho Corne, thêm tên layer Base/Lower/Raise để hiện trên màn).

## Build và nạp
1. Đẩy repo lên GitHub, vào tab **Actions** và tải artifact `firmware`.
2. Cắm nửa trái, bấm reset 2 lần, kéo `corne_left-nice_nano_v2-zmk.uf2` vào ổ `NICENANO`.
3. Làm tương tự với nửa phải và file `corne_right-nice_nano_v2-zmk.uf2`.
