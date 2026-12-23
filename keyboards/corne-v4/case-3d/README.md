# Corne v4 Choc – không dây, pin 550 mAh: file in 3D

Case, plate và nắp MCU dựa trên file gốc từ repo [Hieupham0012/File-case3D-Firmware-Keyboard](https://github.com/Hieupham0012/File-case3D-Firmware-Keyboard) (thư mục "corne v4 pin 550mh wireless"). Bản này làm thành và đáy dày hơn, thêm 4 tai cấy ốc đồng M4 cho chân chỉnh nghiêng, plate cắt khít với case, có thêm bản cho nửa phải và khắc chữ "Duc Le" ở thành trước.

## Thứ tự in
1. **1_In_thu_truoc/Test_lo_oc_dong.stl**: in trước tiên. Ấn thử ốc đồng M4×5×6 vào từng lỗ (Ø5,1 đến 5,7, đánh dấu từ 1 đến 7 chấm). Case đang dùng lỗ Ø5,5, tức lỗ 5 chấm. Nếu lỗ khít nhất trên miếng thử là lỗ khác thì báo để dựng lại case.
2. **2_Case/**: in 1 case trái và 1 case phải, cả hai đã khắc chìm chữ "Duc Le" ở thành trước.
   - Bật support (kiểu tree, chỉ mọc từ bàn in) để đỡ mặt dưới 4 tai chân.
3. **3_Plate/**: mỗi bên chọn **1 cỡ**. Khe 0.4 mm lắp khít hơn, khe 0.6 mm dễ lắp hơn.
4. **4_Chan_nghieng/**: in 8 vòng ren và 8 chụp chân (4 cái mỗi nửa), nhựa PETG.
5. **5_Nap_MCU/**: chọn **1 loại** nắp hợp với màn hình bạn dùng (có nice!view, có OLED, hoặc không màn). Bên trái in file trong `TRAI`, bên phải in file cùng tên trong `PHAI` (bản lật gương).

## Ốc vít
| Vị trí | Mỗi nửa | Cả bàn phím |
|---|---|---|
| Ốc đồng M4×5×6 (cấy nhiệt vào 4 tai) | 4 | 8 |
| Trụ M2 5 mm (nối case và plate) | 4 | 8 |
| Vít M2×3 (mặt dưới case) / M2×4 (mặt trên plate) | 4 / 4 | 8 / 8 |
| Trụ M2 8 mm (nắp MCU) | 2 | 4 |
| Vít M2×8 (qua nắp) + vít M2×3 hoặc M2×4 (dưới mạch) | 2 + 2 | 4 + 4 |
| Vít M4 cho chân, góc nghiêng 10°: 2 chân trái M4×16, chân trên phải M4×35, chân cạnh chéo M4×40 | 4 | 8 |
| Vít M4 cho chân, góc nghiêng 15°: chân trên phải và chân cạnh chéo đều M4×50 (đầu vít ở chân trên phải lòi lên 1,3 mm) | | |

Dụng cụ: lục giác 3 mm, mỏ hàn để cấy ốc đồng.
Chi tiết kỹ thuật xem trong thư mục Tai_lieu.
