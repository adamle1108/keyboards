# Bàn phím

Firmware, sơ đồ phím và file in 3D của các bàn phím, mỗi bàn phím một thư mục trong `keyboards/`.

| Bàn phím | Firmware | File in 3D |
|---|---|---|
| [Corne v4 không dây](keyboards/corne-v4) | [ZMK](keyboards/corne-v4/firmware) | [Case, plate, chân, nắp MCU](keyboards/corne-v4/case-3d) |

## Thêm bàn phím mới
1. Tạo `keyboards/<tên>/` với `firmware/`, `case-3d/`, `docs/` và `README.md` theo mẫu của `corne-v4`.
2. Thêm các dòng build của bàn phím đó vào `matrix` trong `.github/workflows/build.yml`.
