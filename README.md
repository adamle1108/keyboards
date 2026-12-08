# zmk-config cho Corne (OLED 128x32)

Màn hình OLED:
- Nửa trái: kết nối, pin, layer và chữ **duclv** ở giữa dòng trên.
- Nửa phải: hình bàn tay giơ ngón giữa, kết nối và pin thu nhỏ ở mép trái.

- Sửa hình bàn tay: chỉnh `tools/gen_finger.py`, chạy `python3 tools/gen_finger.py --preview` để xem, rồi `python3 tools/gen_finger.py` để sinh lại `src/finger_img.c`.
- Đổi chữ: sửa `CONFIG_CUSTOM_OLED_NAME` trong `config/corne.conf`.
- Đổi bố cục: sửa `src/status_screen.c`.
- Keymap: chưa có `config/corne.keymap`, nên dùng keymap mặc định của ZMK cho Corne.

## Build và nạp
1. Đẩy repo lên GitHub, vào tab **Actions** và tải artifact `firmware`.
2. Cắm nửa trái, bấm reset 2 lần, kéo `corne_left-nice_nano_v2-zmk.uf2` vào ổ `NICENANO`.
3. Làm tương tự với nửa phải và file `corne_right-nice_nano_v2-zmk.uf2`.
