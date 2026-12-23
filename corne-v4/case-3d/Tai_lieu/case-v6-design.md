# Case v6 — giữ nguyên bên trong, dày hơn, bo tròn, tai như ảnh mẫu

File: `out/Case_v6_giu_ben_trong.stl` (dựng bằng `scripts/make_case_v2.py`, kiểm tra bằng `scripts/check_case_v2.py`).
Chân (vòng ren + chụp) dùng `out/chan/`.

## Nguyên tắc
**Toàn bộ phần bên trong giữ đúng như `Case v4 pin 550mah.stl`** để mạch lắp y như cũ: khoang, khoang pin, 4 lỗ ốc nối mạch, 2 khe hở (cổng phía trên, công tắc cạnh phải). Kiểm tra: phần bên trong so với file gốc chỉ lệch 0,02 mm³ (sai số lưới).

## Thay đổi (chỉ phía ngoài)
- **Thành 2,5 mm** (cũ 1,75), dày ra phía ngoài. Case ~160 × 107 mm tính cả tai, cao 14,8 mm.
- **Đáy 4,5 mm** dưới khoang chính (cũ 3,7), dày xuống phía dưới; dưới khoang pin 1,3 mm (cũ 0,5).
- **Hốc đầu vít** ở đáy (Ø4,78) kéo dài xuống thêm 0,8 mm (sâu 3,24 mm tính từ đáy mới) → đầu vít vẫn nằm đúng chỗ cũ so với bên trong, **dùng lại đúng vít và trụ ốc như case cũ**. Lỗ Ø2,47 xuyên tới mặt đáy khoang, trụ ốc dựng trên mặt đáy như cũ.
- **Bo tròn R1,5** cạnh trên/dưới vỏ ngoài và tai; chỗ tai nối thân bo R2.
- **4 tai như ảnh mẫu**, cao 12 mm từ mặt trên (đáy tai cách bàn 2,8 mm), ốc đồng M4 cấy từ mặt dưới. Lỗ: miệng vát 0,5 × 45° (dẫn ốc vào thẳng) → Ø5,5 sâu 9 (vừa ốc đồng dài 4–8 mm) → vát nón 45° (không có bậc chìa ra, slicer không chèn support vào lòng lỗ) → lỗ thông Ø4,4 lên mặt trên.
  Cỡ lỗ Ø5,5 là mặc định cho ốc đồng đã mua: M4×5×6 (dài 5, Ø ngoài 6) của shop Tiến Nam. Chọn cỡ khít thật bằng miếng in thử `out/Test_lo_oc_dong.stl` (7 lỗ Ø5,1–5,7, đánh dấu 1–7 chấm), rồi dựng lại case với `INSERT_D=<cỡ> python scripts/make_case_v2.py ...`.
  Khi in case: mặt dưới tai là phần chìa ra không có gì đỡ → bật support (tree, chỉ từ bàn in). Tâm lỗ: (−76,4; 28,0), (−76,4; −10,0), (40,0; 51,3), (71,5; −33,3) — tai thứ 4 áp vào cạnh chéo cạnh phím ngón cái ngoài cùng như ảnh.

## Rủi ro bập bênh (người dùng cần biết)
Với 4 tai ở vị trí ảnh mẫu, đường nối tai trái dưới → tai cạnh chéo đi **phía trên** cụm phím ngón cái: tâm phím ngón cái giữa nằm ngoài vùng chân đỡ 1,6 mm, phím ngón cái trong 0,5 mm; tổng mặt keycap nằm ngoài vùng đỡ ~790 mm². Khi chân được nâng (tenting), ấn mạnh phím ngón cái có thể làm case chúi. Cách khắc phục đề xuất: thêm tai thứ 5 ở mũi nhọn phía dưới (chân ngắn như chân trái).

## Chân
Độ dài chân = khe (mặt dưới tai → vành vòng ren) + 11 mm. Vòng ren có lỗ trơn Ø4,4 (dùng được cả vít ren lửng ISO 4762, loại dài ≥30 mm chỉ có ren 20 mm ở đầu); mũ vít bị kẹp giữa đáy chụp và đáy vòng ren, lực đỡ đi thẳng từ đáy chụp vào mũ vít. Trục nghiêng: đường nối 2 tai trái.

| Góc | 2 chân trái | Trên phải (cách trục 116,4) | Cạnh chéo (cách trục 148,0) |
|---|---|---|---|
| 0° | M4×16, khe 0 | M4×16, khe 0 | M4×16, khe 0 |
| 10° | M4×16, khe 0 | M4×35, khe 20,5 | M4×40, khe 26,1 |
| 15° | M4×16, khe 0 | M4×45, khe 31,2 (M4×50 lòi 1,3 mm khỏi mặt tai) | M4×50, khe 39,6 (ăn 4,9/5 mm ốc đồng) |

Dải dài vít dùng được = khe + 11,5 … khe + 17,5 mm.

## Đã kiểm tra trên máy (2026-12-10)
Plate 0,4 / 0,6 mm: không chạm case v6, khe tới thành 0,38 / 0,58, 4 lỗ plate lệch tâm lỗ case ≤0,015 mm. Thành nhựa quanh lỗ ốc đồng 3,28 mm. Chân: ren vòng–chụp ăn khớp, vặn 3 vòng không kẹt, mũ vít Ø7×4 lọt chụp, kẹp chặt 0,04 mm.

Kín, 1 khối; bên trong trùng file gốc; đáy 4,5 / 1,3; thành trung vị 2,50; 2 khe hở thông ra ngoài; bo tròn cạnh trên/dưới; 4 lỗ tai đúng Ø và tâm, đáy tai không chạm bàn; 4 hốc đầu vít Ø4,78 mở từ đáy, lỗ Ø2,47 thông lên mặt đáy khoang.

## Ốc nối case – mạch – plate và nắp MCU (đã chốt 2026-12-10)
- Case ↔ plate (4 lỗ mỗi nửa, giữ nguyên như case gốc): trụ đồng M2 cái–cái 5 mm (đúng cỡ tài liệu Corne Chocolate v4), vít dưới M2×3 vặn từ đáy, vít trên M2×4 vặn từ mặt plate. Trụ 5 mm làm plate cao hơn bản gốc 0,72 mm; đã kiểm tra không chạm case, mặt plate thấp hơn miệng case 4,0 mm.
- Nắp che MCU (file cover của repo gốc, 2 lỗ mỗi nửa): trụ đồng M2 cái–cái 8 mm dựng trên mạch (chủ shop gốc xác nhận), vít M2×8 xuyên nắp dày 4 mm, vít M2×3/M2×4 bắt trụ từ mặt dưới mạch. Nếu dùng vít trên M2×10 thì vít dưới phải là M2×3. Đặt pin tránh 2 mũ vít dưới mạch.
- Cả bàn phím: 8 trụ 5 mm, 4 trụ 8 mm, 8 vít M2×3, 8 vít M2×4 (+4 cho nắp), 4 vít M2×8.

## Đối chiếu ốc đã mua (2026-12-10)
Ốc đồng M4×5×6 (Tiến Nam, Hà Nội); vít M4 lục giác chìm inox 304 mũ Ø7,22×4 (lọt lòng chụp Ø7,6, miệng ren chụp ≥Ø8,8; kẹp mũ 0,04 mm): M4×16, ×35, ×40, ×50. Phần vít vào tai = dài vít − 5,5 (vòng ren) − khe; tai cao 12, ốc đồng ăn hết 5 mm ở mọi chân 10°. M2 (CN Technology): trụ 5/7/8 mm, vít M2×3, M2×4, M2×8, đai ốc M2.
