# Phân tích các tính năng hiện tại

## Ma trận hỗ trợ

“Đã triển khai” dưới đây nghĩa là có đường xử lý trong mã nguồn, chưa có kết quả kiểm thử trên bo mạch trong lần phân tích này.

| Tính năng | Mức hỗ trợ theo mã hiện tại | Căn cứ chính |
| --- | --- | --- |
| Nhiệt độ và độ ẩm DHT11 | Đọc định kỳ, timeout, checksum, kiểm tra miền giá trị | `app_dht.c`, `dht11_drv.c` |
| Phát hiện gas qua AO | Trung bình 8 mẫu ADC, ngưỡng và hysteresis | `app_gas.c`, `mq2_drv.c` |
| Cảnh báo nóng | Bật khi nhiệt độ > 40 °C; tắt khi ≤ 40 °C | `app_control.c`, `app_config.h` |
| Còi tổng hợp | GPIO17 bật khi `gas || hot` | `app_control.c`, `board.h` |
| Đèn 1, đèn 2, quạt | Có lệnh và trạng thái logic; chân output chưa gán | `app_main.c`, `bsp_gpio.c`, `board.h` |
| Ba nút điều khiển | Có polling và debounce; chân input chưa gán | `app_button.c`, `board.h` |
| UART điều khiển / trạng thái | 7 lệnh văn bản, báo lỗi parser, phản hồi và thông báo thay đổi | `app_uart.c`, `uart_drv.c` |
| LCD1602 | Hiển thị trạng thái, chỉ ghi khi đổi, tự thử lại khi lỗi | `app_lcd.c`, `bsp_lcd.c`, `lcd_i2c_drv.c` |
| Đọc DO của MQ-2 | Có API BSP, chưa tích hợp vào task gas | `bsp_gas_is_alarm_active()` |
| Đọc phản hồi nguồn quạt | Có API BSP, chưa đưa vào trạng thái ứng dụng | `bsp_gpio_is_fan_powered()` |
| Lưu cấu hình, Wi-Fi, MQTT, OTA, lịch sử dữ liệu | Không thấy triển khai trong `main/` | Danh sách source và các đường xử lý application |

## Đo nhiệt độ, độ ẩm và cảnh báo nóng

Task DHT chờ 1.500 ms sau khi task bắt đầu, đọc một lần rồi nghỉ 2.000 ms. Chu kỳ thực tế còn cộng thời gian đọc và trễ lập lịch. Driver kéo đường dữ liệu xuống thấp khoảng 20 ms cộng một tick, sau đó đọc 40 bit trong critical section riêng `dht_mux`. Từng xung có timeout, bit được phân loại bằng độ dài mức cao > 40 µs.

Driver kiểm tra checksum 8 bit, độ ẩm không vượt 100%, nhiệt độ nằm trong khoảng −20…60 °C theo mã. Đây là miền kiểm tra phần mềm, không phải khẳng định dải đo hoặc độ chính xác phần cứng DHT11.

Một mẫu được coi là mới khi `sensor_valid == true` và tuổi mẫu ≤ 6.000 ms. Lần đọc lỗi đặt `sensor_valid = false` ngay, dù vẫn giữ các giá trị và timestamp tốt trước đó trong bộ nhớ. LCD/UART vì vậy báo lỗi ngay từ lần đọc thất bại, không chờ đủ 6 giây.

Task control chỉ cập nhật quyết định nhiệt từ mẫu còn mới:

| Điều kiện | Giá trị `hot` kế tiếp |
| --- | --- |
| Mẫu mới, T > 40 °C | `true` |
| Mẫu mới, T ≤ 40 °C | `false` |
| Mẫu lỗi hoặc quá hạn | Giữ `hot` trước đó |

Hai hằng `TEMP_ALARM_C` và `TEMP_ALARM_CLEAR_C` cùng bằng 40, nên cảnh báo nhiệt **chưa có vùng hysteresis**. Không có chức năng tự bật quạt khi nóng; nhiệt chỉ tham gia điều khiển còi và hiển thị cảnh báo.

## Đo gas và hysteresis

`mq2_drv_read_adc()` lấy trung bình nguyên của 8 mẫu liên tiếp, không có khoảng nghỉ chủ động giữa các mẫu. Task gas nghỉ 20 ms sau mỗi vòng; chỉ chấp nhận kết quả 0…4095. Cảnh báo lấy từ AO, không dùng chân DO.

```text
Ngưỡng bật = 3500
Ngưỡng tắt = 3500 − 3500 × 10 / 100 = 3150
ADC > 3500             → bật gas
ADC < 3150             → tắt gas
3150 ≤ ADC ≤ 3500      → giữ gas trước đó
Đọc lỗi                → giữ gas trước đó, gas_valid = false
```

Mẫu gas còn mới khi `gas_valid` đúng và tuổi mẫu ≤ 1.000 ms. Cờ freshness được dùng cho hiển thị ADC, không buộc tắt cảnh báo. Khi task gas ngừng cập nhật, ADC hiển thị `ERR` sau hạn nhưng `gas` giữ nguyên. Không có hiệu chuẩn ppm, quy trình warm-up MQ-2 hoặc cấu hình ngưỡng qua UART. Chú thích trong `app_config.h` xác định đây là ngưỡng ADC tạm cần chỉnh theo mạch thực tế.

## Điều khiển và nút nhấn

`led1`, `led2`, `fan` khởi tạo bằng `false`. UART ghi trực tiếp giá trị ON/OFF; nút nhấn đảo giá trị hiện tại. Task control lấy snapshot và áp dụng xuống BSP mỗi vòng 20 ms. Trong runtime, đây là task duy nhất ghi các output; lúc khởi tạo, `bsp_gpio_init()` cũng ghi các mức tắt ban đầu.

Mỗi nút có `raw`, `stable`, `changed_us`. Mức mới phải được quan sát ổn định ít nhất 30 ms mới thay thế `stable`; chỉ chuyển sang trạng thái nhấn mới đảo output. Nhả nút không đảo, giữ nút không lặp. Với polling 20 ms, thời điểm ghi nhận chịu lượng tử hóa và trễ lập lịch, không bảo đảm phản ứng chính xác sau 30 ms.

!!! warning "Giới hạn phần cứng hiện tại"
    Sáu chân đèn/quạt/nút đang là `GPIO_NUM_NC`. Lệnh UART vẫn đổi được trạng thái và màn hình, nhưng không chứng minh thiết bị đã bật. GPIO14 chỉ có API đọc nguồn quạt; chưa được dùng làm phản hồi ứng dụng. Khi gán chân nút, lưu ý BSP hiện tắt cả pull-up và pull-down cho các input này.

## Giao thức UART

UART0 dùng 115200 baud, 8 data bit, không parity, 1 stop bit, không điều khiển luồng. Driver RX/TX có buffer 2.048 byte mỗi chiều khi được cài mới. Không đổi mapping chân UART hiện hành. Mỗi vòng application đọc tối đa 63 byte bằng lời gọi không chờ, rồi xử lý từng ký tự.

| Lệnh | Tác động |
| --- | --- |
| `L1_ON`, `L1_OFF` | Gán trạng thái đèn 1 |
| `L2_ON`, `L2_OFF` | Gán trạng thái đèn 2 |
| `FAN_ON`, `FAN_OFF` | Gán trạng thái quạt |
| `STATUS` | Yêu cầu một bản trạng thái |

Lệnh phân biệt hoa/thường, không tự loại khoảng trắng. Kết thúc bằng CR hoặc LF; CRLF cũng dùng được vì dòng rỗng được bỏ qua. Buffer lệnh 32 byte cho tối đa 31 ký tự nội dung. Từ ký tự thứ 32, parser bỏ tiếp nội dung cho đến CR/LF và trả `ERR: Command too long`. Lệnh lạ trả `ERR: Unknown command`.

Ví dụ gửi `STATUS\r\n`; một phản hồi hợp lệ có dạng:

```text
T:28.0C H:65.0% GAS:1200 TH:3500 L1:0 L2:0 FAN:0 ALM:0 HOT:0
```

Khi DHT lỗi hoặc quá hạn, phần đầu thành `SENSOR_ERROR`; khi gas lỗi hoặc quá hạn, trường `GAS` thành `ERR`. `TH` là ngưỡng bật, `ALM` là cờ gas, `HOT` là cờ nhiệt; **`ALM` không phải giá trị tổng hợp của còi**.

Task gửi trạng thái khi có lệnh hợp lệ hoặc khi `led1`, `led2`, `fan`, `gas`, `hot`, `gas_valid` thay đổi so với snapshot vòng trước. Nhiệt độ, độ ẩm, ADC, `sensor_valid` hoặc tuổi mẫu thay đổi đơn lẻ không kích hoạt thông báo. Không có telemetry định kỳ hoặc bản tin khởi động được bảo đảm. Nhiều lệnh hợp lệ trong cùng lượt đọc thường chỉ tạo một phản hồi trạng thái cuối lượt; không có ACK riêng cho từng lệnh.

## Hiển thị LCD và phục hồi lỗi

| Vị trí | Nội dung |
| --- | --- |
| Dòng 1 | `T:28.0C G:1200`, thay phần nhiệt/gas bằng `ERR` khi dữ liệu tương ứng không còn mới |
| Dòng 2 | `L1:0 L2:0 F0 OK`, hoặc hậu tố `GAS` / `HOT` |

Khi cùng có gas và nóng, LCD ưu tiên chữ `GAS`; hai cờ vẫn tồn tại độc lập và còi vẫn bật. Độ ẩm được đo và gửi UART nhưng chưa hiển thị LCD.

Task kiểm tra khoảng mỗi 250 ms và chỉ ghi cả hai dòng khi nội dung thay đổi hoặc cần redraw. Driver đệm bằng dấu cách đến đủ 16 ký tự. Lỗi khởi tạo LCD chỉ ghi cảnh báo, không chặn việc tạo các task khác. Lỗi ghi làm BSP mất trạng thái ready; task đợi 5 giây rồi thử khởi tạo lại. Nhánh lỗi ghi còn đi qua delay cuối vòng 250 ms; do đó thời gian thử lại không luôn đúng 5.000 ms.

## Giới hạn có ý nghĩa khi sử dụng

- `led1/led2/fan` thể hiện yêu cầu phần mềm, chưa có xác nhận output thực tế; UART trả trạng thái có thể sớm hơn lần task control ghi GPIO kế tiếp.
- Còi giữ quyết định trước khi cảm biến lỗi. Nếu cảm biến chưa bao giờ đọc thành công, các cờ cảnh báo bắt đầu bằng false; lỗi cảm biến không tự bật còi báo lỗi riêng.
- Dữ liệu và cấu hình không được lưu bền; khởi động lại đưa trạng thái về zero. Các ngưỡng và chân là hằng lúc biên dịch.
- `ESP_ERROR_CHECK` ở các bước khởi tạo GPIO, UART, DHT, gas và tạo task đi vào cơ chế xử lý lỗi của ESP-IDF; chỉ LCD có vòng retry chủ động. Hành vi reset/abort cụ thể phụ thuộc cấu hình SDK chưa có trong kho.
- UART0 có thể dùng chung với log/console tùy cấu hình ESP-IDF; mã chưa tách kênh log khỏi giao thức trạng thái.

Xem [luồng dữ liệu và máy trạng thái](program-architecture.md) để đối chiếu cơ chế triển khai của các hành vi này.
