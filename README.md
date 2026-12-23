# zmk-config cho Corne (OLED 128x32)

Màn hình OLED:
- Nửa trái: hoạt hình bàn tay giơ ngón giữa. Cột trái: kết nối (USB/BT), biểu tượng sạc và % pin; ô **CAPS** sáng khi Caps Lock bật; tên layer (Base/Lower/Raise). Khi bàn phím rảnh, hoạt hình dừng lại.
- Bảng Bluetooth (nửa trái): hiện khi giữ LWR, khi bấm phím BT hoặc khi kết nối thay đổi. Ô sáng = profile đang chọn; vạch dưới ô: dài = đang nối, chấm = đã ghép, trống = chưa ghép. Hai dòng chữ là thao tác (`Chon BT1`, `Xoa BT1`) và trạng thái (`Da noi`, `Mat noi`, `Cho ghep`).
- Nửa phải: kết nối với nửa trái, % pin, chữ **Duc Le** và ô **CAPS**.

- Sửa hình/khung hình: chỉnh `tools/gen_finger.py`; nhịp hoạt hình ở mảng `finger_steps` trong `src/status_screen.c`. Sau khi chỉnh generator, chạy `python3 tools/gen_finger.py --preview` để xem, rồi `python3 tools/gen_finger.py` để sinh lại `src/finger_img.c`.
- Đổi tên ở nửa phải: sửa `NAME` trong `tools/gen_name.py` (thêm hình chữ vào `GLYPHS` nếu thiếu), chạy `python3 tools/gen_name.py --preview` để xem, rồi `python3 tools/gen_name.py` để sinh lại `src/name_img.c`.
- Đổi bố cục: sửa `src/status_screen.c`.
- Keymap: `config/corne.keymap` (keymap mặc định của ZMK cho Corne, thêm tên layer Base/Lower/Raise để hiện trên màn).

## Build và nạp
1. Đẩy repo lên GitHub, vào tab **Actions** và tải artifact `firmware`.
2. Cắm nửa trái, bấm reset 2 lần, kéo `corne_left-nice_nano_v2-zmk.uf2` vào ổ `NICENANO`.
3. Làm tương tự với nửa phải và file `corne_right-nice_nano_v2-zmk.uf2`.
