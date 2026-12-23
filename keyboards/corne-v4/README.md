# Corne v4 không dây (nice!nano v2, OLED 128x32)

| Thư mục | Nội dung |
|---|---|
| [`firmware/`](firmware) | Firmware ZMK: keymap và màn hình OLED |
| [`case-3d/`](case-3d) | File in 3D: case, plate, chân nghiêng, nắp MCU ([hướng dẫn in](case-3d/README.md)) |
| [`docs/`](docs) | Sơ đồ phím |

## Sơ đồ phím

![Sơ đồ phím Corne: lớp Base, Lower và Raise](docs/keymap.svg)

- **LWR + A/S/D/F/G**: chọn máy Bluetooth BT1–BT5.
- **LWR + B** (USB/BLE): chuyển qua lại giữa gõ qua cáp và gõ qua Bluetooth, dùng khi đang cắm cáp.
- **LWR + Caps** (Xoá BT): xoá ghép đôi của kênh đang chọn, tránh bấm nhầm.

## Màn hình

Màn hình OLED:
- Nửa trái, cột trái: kết nối (USB, hoặc ✓ đã nối / ✕ mất nối / bánh răng chờ ghép), biểu tượng sạc và % pin; ô **CAPS** sáng khi Caps Lock bật; tên layer (Base/Lower/Raise).
- Nửa trái, bảng Bluetooth bên phải: ô sáng = profile đang chọn; vạch dưới ô: dài = đang nối, chấm = đã ghép, trống = chưa ghép. Dòng chữ trên là nơi đang gõ vào (`Go USB`, `Go BT1`) hoặc thao tác vừa bấm (`Chon BT1`, `Xoa BT1`). Dòng dưới là trạng thái Bluetooth (`Da noi`, `Mat noi`, `Cho ghep`; khi gõ qua USB thì là `BT1 noi`, `BT1 mat`, `BT1 cho`).
- Nửa phải: kết nối với nửa trái, % pin và ô **CAPS**.

- Đổi bố cục: sửa `firmware/src/status_screen.c`.
- Keymap: `firmware/config/corne.keymap` (keymap mặc định của ZMK cho Corne, thêm tên layer Base/Lower/Raise để hiện trên màn).

## Build và nạp
1. Đẩy repo lên GitHub, vào tab **Actions** và tải artifact `corne_left`, `corne_right`. Chỉ build khi có thay đổi trong `firmware/`.
2. Cắm nửa trái, bấm reset 2 lần, kéo `corne_left-nice_nano_v2-zmk.uf2` vào ổ `NICENANO`.
3. Làm tương tự với nửa phải và file `corne_right-nice_nano_v2-zmk.uf2`.
