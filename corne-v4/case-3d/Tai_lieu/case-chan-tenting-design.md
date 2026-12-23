# Chân vít chỉnh nghiêng cho case "Case v4 pin 550mah" — thiết kế ngắn

**Mục đích:** nâng/nghiêng bàn phím cho công thái học (chủ yếu tenting: nâng mép phía mạch), gõ không bập bênh.
Thay cho phương án chân cao su chống trượt (đã bỏ).

**Cách làm đã chọn:** thêm 4 tai quanh viền case, mỗi tai cấy một ốc đồng nhiệt M4; chân là vít M4 vặn qua tai.
Đã cân nhắc: hốc nhét đai ốc M4 (không cần mỏ hàn, nhưng người dùng muốn giống ảnh mẫu), ren in thẳng vào nhựa (mòn, yếu với chân dài).

**Vị trí tai** (toạ độ file case, mm; tâm lỗ cách thành ngoài 6 mm). Chọn để mọi tâm phím nằm trong vùng chân đỡ ≥ 6,5 mm (vị trí giống ảnh mẫu chỉ còn 0,5 mm):

| Tai | Tâm (x, y) |
|---|---|
| Trái trên | (−75,7; 34,0) |
| Trái dưới | (−75,7; −14,0) |
| Trên phải | (40,0; 50,5) |
| Mũi dưới | (65,0; −46,2) |

**Hình dạng tai (quyết định của Claude, người dùng có thể sửa):**
- Trụ tròn Ø12 mm nối liền vào thành case bằng phần cổ trơn, cao bằng cả case (0 → 14 mm) cho chắc và nặng tay; góc bo theo kiểu viền case.
- Lỗ cấy ốc đồng từ **mặt dưới** tai lên: Ø5,3 mm sâu 7 mm (cho ốc đồng M4, Ø ngoài 5,6 mm, dài 6 mm). Phía trên là lỗ thông Ø4,4 mm. Vít vặn từ dưới lên nên lực tì ép ốc đồng vào tai (không kéo bật ra), và khoảng vít ăn được rộng 8 mm nên cỡ vít bán sẵn luôn vừa.
- Đổi được thông số lỗ nếu ốc đồng người dùng mua có kích thước khác.

**Chân (theo ảnh mẫu; 2 phần in PETG):**
- Vít lục giác M4 (nên dùng loại thép mạ đen) vặn **từ dưới lên** vào ốc đồng, mũ vít ở dưới cùng; thân vít lộ ra dưới tai.
- *Vòng ren* (`Vong_ren_x4.stl`, in 4): vành Ø13 × 1,5 mm + thân ren ngoài Ø10 bước 1,5 dài 4 mm; lỗ Ø3,5 để tự cắt ren vào thân vít. Lắp vòng ren lên vít trước, vặn xuống cho tì sát mũ vít, rồi mới vặn vít vào tai.
- *Chụp chân* (`Chup_chan_x4.stl`, in 4, dùng chung): trụ Ø13 × 10,5 mm, ren trong khớp vòng ren (khe hở 0,2 mm bán kính), miệng ren hẹp nhất Ø8,8 để mũ vít Ø7 lọt qua, lòng Ø7,6 sâu 4,7 chứa mũ vít, đáy 1,5 mm có hốc Ø6,5 × 0,6 để dán cao su nếu muốn. In đáy úp xuống bàn in.
- Chỉnh độ cao: vặn chụp ra, dùng lục giác 3 mm vặn vít, lắp chụp lại.
- Độ dài chân (mặt dưới tai → mặt bàn) = khe (mặt dưới tai → vành vòng ren) + 12 mm. Trục nghiêng là đường nối 2 chân trái.

| Góc nghiêng | 2 chân trái | Trên phải (cách trục 116 mm) | Mũi dưới (cách trục 141 mm) |
|---|---|---|---|
| 0° | vít M4×16, khe 0 (chân 12) | M4×16, khe 0 | M4×16, khe 0 |
| 10° | M4×16, khe 0 | M4×35, khe 20,4 (chân 32,4) | M4×40, khe 24,8 (chân 36,8) |
| 15° | M4×16, khe 0 | M4×45, khe 31,0 (chân 43,0) | M4×55, khe 37,7 (chân 49,7) |

Dải dài vít dùng được = khe + 11,5 … khe + 19,5 mm (ăn đủ 6 mm ốc đồng, không thò lên mặt trên tai).

Kiểm tra trên máy: lắp ảo vòng ren vào chụp, vặn theo đường xoắn 3 vòng không va chạm; phóng to vòng ren 0,25 mm thì va chạm ở mọi góc (ren ăn khớp); mũ vít Ø7 × 4 nằm trong chụp không chạm và lọt qua miệng ren.

**Không thay đổi:** kích thước khoang trong, khoang pin, 4 cột vít plate, plate.

**Kiểm tra trước khi giao:** file kín (watertight); tai không đâm vào khoang trong/khoang pin; thành nhựa quanh ốc đồng ≥ 3 mm; ảnh xem trước case mới.
