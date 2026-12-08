# zmk-config cho Corne (OLED 128x32)

Màn hình OLED hiển thị trạng thái mặc định của ZMK, cộng thêm chữ **duclv**: nửa trái ở giữa dòng trên, nửa phải chữ to ở giữa màn.

- Đổi chữ: sửa `CONFIG_CUSTOM_OLED_NAME` trong `config/corne.conf`.
- Đổi bố cục: sửa `src/status_screen.c`.
- Keymap: chưa có `config/corne.keymap`, nên dùng keymap mặc định của ZMK cho Corne.

## Build và nạp
1. Đẩy repo lên GitHub, vào tab **Actions** và tải artifact `firmware`.
2. Cắm nửa trái, bấm reset 2 lần, kéo `corne_left-nice_nano_v2-zmk.uf2` vào ổ `NICENANO`.
3. Làm tương tự với nửa phải và file `corne_right-nice_nano_v2-zmk.uf2`.
