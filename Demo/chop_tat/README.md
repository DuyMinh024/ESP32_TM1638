# ESP32-S3 LED Blink 5Hz & Color Cycling (Hardware Timer)

Dự án điều khiển đèn LED RGB tích hợp và LED GPIO trên vi điều khiển **ESP32-S3** với tần số nháy chính xác **5.0 Hz** và đổi màu tuần hoàn rực rỡ.

---

## 🌟 Tính năng nổi bật
- **Tần số 5 Hz ($200\text{ ms}$)**: $100\text{ ms}$ SÁNG + $100\text{ ms}$ TẮT chuẩn xác 5 lần/giây.
- **Hardware Timer (Ticker ISR)**: Sử dụng ngắt phần cứng độc lập với CPU, đảm bảo tần số chính xác tuyệt đối, không bao giờ bị chậm hay khựng do nghẽn bộ đệm Serial/USB.
- **Đổi màu tuần hoàn**: Tự động chuyển đổi mượt mà qua 7 gam màu sắc nét: **Đỏ ➜ Xanh Lá ➜ Xanh Dương ➜ Vàng ➜ Cyan ➜ Tím ➜ Trắng**.
- **Tương thích toàn diện**: Hỗ trợ cả LED RGB WS2812 (chân GPIO 48 / GPIO 38) lẫn LED đơn GPIO thông thường.

---

## 🚀 Cấu hình và Nạp code
1. Mở file [chop_tat.ino](chop_tat.ino) bằng **Arduino IDE**.
2. Chọn Board: **`ESP32S3 Dev Module`**.
3. Cài đặt các thông số:
   - **USB CDC On Boot**: `Enabled`
   - **Upload Mode**: `UART0 / Hardware CDC`
   - **Baud Rate**: `115200`
4. Chọn đúng cổng COM và nhấn nút **Upload**.

---

## 📄 Bản quyền
Dự án được tạo và chia sẻ bởi **dtphat12a720202021-eng**.
