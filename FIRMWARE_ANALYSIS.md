# Phân tích firmware Smart Home ESP32

Ngày rà soát: **09/12/2026**. Phạm vi: mã nguồn hiện có trong `main/`, bao gồm các chỉnh sửa chưa commit. Tài liệu tổng hợp kiến trúc, chức năng, luồng dữ liệu, máy trạng thái, đồng bộ và giới hạn của firmware. Đây là phân tích tĩnh, chưa phải báo cáo kiểm thử trên phần cứng.

## Mục lục

1. [Tổng quan firmware và cấu hình phần cứng](#tong-quan)
2. [Các tính năng hiện tại đã hỗ trợ](#tinh-nang)
3. [Kiến trúc chương trình, data flow và các máy trạng thái](#kien-truc)
4. [FreeRTOS trong dự án](#freertos)
5. [Race condition và cách khắc phục](#race-condition)
6. [Các kịch bản kiểm chứng đề xuất](#kiem-chung)

Sơ đồ dùng cú pháp Mermaid. Trình xem Markdown có hỗ trợ Mermaid sẽ hiển thị hình; trình xem khác vẫn đọc được phần mô tả, bảng và mã sơ đồ. Những đề xuất cải tiến được ghi riêng, không được coi là hành vi firmware đã triển khai.

<a id="tong-quan"></a>

## 1. Tổng quan firmware và cấu hình phần cứng

### Phạm vi và nền tảng thực tế

Tài liệu phân tích mã C và header trong `main/` tại thời điểm 09/12/2026, bao gồm các thay đổi đang có trong thư mục làm việc. Đây là phân tích tĩnh; chưa xác nhận hành vi bằng cách nạp và chạy trên bo mạch. Tệp ghi chú `main/tom_tat_cuoc_tro_chuyen.m` không được dùng làm căn cứ cho hành vi firmware.

> **Nền tảng là ESP32**
>
> Dù yêu cầu ban đầu nhắc STM32, mã hiện tại dùng ESP-IDF, FreeRTOS, `esp_timer`, `esp_adc` và API `driver/*`. `main/CMakeLists.txt` khai báo `REQUIRED_IDF_TARGETS esp32` và tên dự án `esp32_smart_home`. Không thấy STM32 HAL, CMSIS hoặc cấu hình STM32 trong phạm vi mã được phân tích.

Ứng dụng nhà thông minh đọc DHT11 và MQ-2, nhận lệnh UART hoặc nút nhấn, duy trì trạng thái dùng chung, phát còi cảnh báo và hiển thị LCD1602. Sáu task FreeRTOS chia trách nhiệm theo chức năng. Chưa có Wi-Fi, MQTT, cloud hoặc ứng dụng điện thoại trong mã hiện tại.

### Sơ đồ hệ thống

```mermaid
flowchart LR
    DHT["DHT11 · GPIO4"] --> DT["Task DHT"]
    MQ["MQ-2 AO · GPIO36"] --> GT["Task gas"]
    PC["Máy tính / thiết bị UART"] <--> UT["Task UART"]
    BTN["3 nút nhấn · chưa gán chân"] --> BT["Task button"]
    DT --> S["app_state_t + khóa state_mux"]
    GT --> S
    UT <--> S
    BT --> S
    S --> CT["Task control"]
    CT --> S
    S --> LT["Task LCD"]
    LT --> LCD["LCD1602 I2C · 0x27"]
    CT --> BZ["Còi · GPIO17"]
    CT --> OUT["Đèn 1 / đèn 2 / quạt · chưa gán chân"]
```

Các khối chưa gán chân vẫn có task và trạng thái phần mềm, nhưng BSP bỏ qua thao tác xuất hoặc trả về nút không nhấn. Trạng thái `fan` là yêu cầu điều khiển, chưa phải phản hồi quạt thực sự chạy.

### Các lớp phần mềm

```mermaid
flowchart TB
    APP["Application · app_main / dht / gas / button / control / uart / lcd"]
    BSP["BSP · ánh xạ chân, mức tác động, API theo bo mạch"]
    COMP["Component drivers · DHT11 / MQ-2 / LCD I2C / UART"]
    GPIO["Device driver · gpio_drv"]
    SDK["ESP-IDF · GPIO / ADC oneshot / I2C / UART / timer / FreeRTOS"]
    HW["Phần cứng ESP32 và ngoại vi"]
    APP --> BSP
    BSP --> COMP
    BSP --> GPIO
    COMP --> GPIO
    COMP --> SDK
    GPIO --> SDK
    APP --> SDK
    SDK --> HW
```

| Lớp / vị trí | Trách nhiệm | Điểm cần đọc |
| --- | --- | --- |
| `main/app/` | Task, luật cảnh báo, parser UART, giao diện LCD, trạng thái dùng chung | `app_main.c`, `app_main.h`, `app_config.h` |
| `main/bsp/` | Đóng gói ngoại vi theo bo mạch, cấu hình chân và mức tác động | `board.h`, `bsp_*.c` |
| `main/driver/component/` | Giao thức DHT11, trung bình ADC MQ-2, LCD 4 bit qua I2C, UART | `dht11_drv.c`, `mq2_drv.c`, `lcd_i2c_drv.c`, `uart_drv.c` |
| `main/driver/device/` | Lớp bọc mỏng cho GPIO ESP-IDF | `gpio_drv.c` |
| `main/CMakeLists.txt` | Đăng ký 17 tệp C, include path, phụ thuộc `driver esp_timer esp_adc` | `idf_component_register()` |

Đây là cách phân lớp theo trách nhiệm, không phải hệ điều hành tự viết hoặc kiến trúc sự kiện bằng message queue. Application vẫn gọi trực tiếp FreeRTOS và ESP-IDF. Các task trao đổi qua vùng nhớ chung có khóa.

### Cấu hình phần cứng hiện tại

Nguồn: `main/bsp/board.h`, đối chiếu với `bsp_gpio.c`, `bsp_gas.c` và các driver.

| Ngoại vi | Cấu hình | Vai trò thực tế |
| --- | --- | --- |
| DHT11 DATA | GPIO4 | Đọc nhiệt độ, độ ẩm bằng xung thời gian; open-drain, có pull-up nội |
| MQ-2 AO | GPIO36 | ADC unit 1, 12 bit, attenuation `ADC_ATTEN_DB_12`; trung bình 8 mẫu |
| MQ-2 DO | GPIO39, active-low | Có khởi tạo input và API đọc, nhưng application chưa dùng để quyết định cảnh báo |
| LCD1602 I2C | I2C0; SDA GPIO32; SCL GPIO33; địa chỉ `0x27`; 100 kHz | Hiển thị 2 dòng × 16 ký tự |
| Còi | GPIO17, active-high | Mức 1 bật khi có cảnh báo gas hoặc nhiệt; mức 0 tắt |
| Đọc nguồn quạt | GPIO14, active-high | Đã cấu hình input; API `bsp_gpio_is_fan_powered()` chưa được application gọi |
| Đèn 1, đèn 2, điều khiển quạt | `GPIO_NUM_NC` | Chỉ cập nhật trạng thái logic; không ghi ra chân vật lý |
| Nút đèn 1, nút đèn 2, nút quạt | `GPIO_NUM_NC`, quy ước active-low | BSP luôn báo không nhấn khi chưa gán chân |
| UART | UART0, 115200, 8N1, không flow control | Giữ nguyên chân UART đang cấu hình qua `UART_PIN_NO_CHANGE` |

Các chú thích về chia áp và linh kiện trên bo mạch trong `board.h` không thay thế việc kiểm tra sơ đồ và đo phần cứng. Mã hiện tại không chuyển ADC MQ-2 thành ppm hoặc điện áp đã hiệu chuẩn.

### Điểm vào và cách tổ chức build firmware

`app_main()` là điểm vào ứng dụng. Nó khởi tạo trạng thái, khởi tạo toàn bộ ngoại vi, sau đó tạo các task. Chi tiết thứ tự và lịch task nằm ở [kiến trúc chương trình](#kien-truc).

`main/CMakeLists.txt` có hai nhánh: đăng ký component khi có `idf_component_register`, hoặc gọi project ESP-IDF khi được dùng làm thư mục project. Kho hiện tại không có `sdkconfig` hay manifest chốt phiên bản ESP-IDF; không thể kết luận firmware đã build thành công chỉ từ cấu trúc này. Bộ tài liệu không thay đổi firmware hoặc tạo bản port STM32.

### Dùng bộ tài liệu MkDocs

Chạy từ thư mục gốc repository:

```powershell
python -m venv .venv-docs
.\.venv-docs\Scripts\python.exe -m pip install -r requirements-docs.txt
.\.venv-docs\Scripts\python.exe -m mkdocs serve
```

Mở `http://127.0.0.1:8000`. Để kiểm tra và xuất website tĩnh:

```powershell
.\.venv-docs\Scripts\python.exe -m mkdocs build --strict
```

Kết quả nằm trong `site/`, đã được loại khỏi Git. Mermaid được cấu hình qua Material và SuperFences; trình duyệt cần tải được thư viện Mermaid mà theme sử dụng để hiện sơ đồ. Build HTML thành công không đồng nghĩa đã kiểm tra hình vẽ trong trình duyệt.

Đọc tiếp [tính năng hiện tại](#tinh-nang) để phân biệt chức năng đã có logic, phần đã nối phần cứng và các giới hạn đang tồn tại.

<a id="tinh-nang"></a>

## 2. Các tính năng hiện tại đã hỗ trợ

### Ma trận hỗ trợ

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

### Đo nhiệt độ, độ ẩm và cảnh báo nóng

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

### Đo gas và hysteresis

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

### Điều khiển và nút nhấn

`led1`, `led2`, `fan` khởi tạo bằng `false`. UART ghi trực tiếp giá trị ON/OFF; nút nhấn đảo giá trị hiện tại. Task control lấy snapshot và áp dụng xuống BSP mỗi vòng 20 ms. Trong runtime, đây là task duy nhất ghi các output; lúc khởi tạo, `bsp_gpio_init()` cũng ghi các mức tắt ban đầu.

Mỗi nút có `raw`, `stable`, `changed_us`. Mức mới phải được quan sát ổn định ít nhất 30 ms mới thay thế `stable`; chỉ chuyển sang trạng thái nhấn mới đảo output. Nhả nút không đảo, giữ nút không lặp. Với polling 20 ms, thời điểm ghi nhận chịu lượng tử hóa và trễ lập lịch, không bảo đảm phản ứng chính xác sau 30 ms.

> **Giới hạn phần cứng hiện tại**
>
> Sáu chân đèn/quạt/nút đang là `GPIO_NUM_NC`. Lệnh UART vẫn đổi được trạng thái và màn hình, nhưng không chứng minh thiết bị đã bật. GPIO14 chỉ có API đọc nguồn quạt; chưa được dùng làm phản hồi ứng dụng. Khi gán chân nút, lưu ý BSP hiện tắt cả pull-up và pull-down cho các input này.

### Giao thức UART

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

### Hiển thị LCD và phục hồi lỗi

| Vị trí | Nội dung |
| --- | --- |
| Dòng 1 | `T:28.0C G:1200`, thay phần nhiệt/gas bằng `ERR` khi dữ liệu tương ứng không còn mới |
| Dòng 2 | `L1:0 L2:0 F0 OK`, hoặc hậu tố `GAS` / `HOT` |

Khi cùng có gas và nóng, LCD ưu tiên chữ `GAS`; hai cờ vẫn tồn tại độc lập và còi vẫn bật. Độ ẩm được đo và gửi UART nhưng chưa hiển thị LCD.

Task kiểm tra khoảng mỗi 250 ms và chỉ ghi cả hai dòng khi nội dung thay đổi hoặc cần redraw. Driver đệm bằng dấu cách đến đủ 16 ký tự. Lỗi khởi tạo LCD chỉ ghi cảnh báo, không chặn việc tạo các task khác. Lỗi ghi làm BSP mất trạng thái ready; task đợi 5 giây rồi thử khởi tạo lại. Nhánh lỗi ghi còn đi qua delay cuối vòng 250 ms; do đó thời gian thử lại không luôn đúng 5.000 ms.

### Giới hạn có ý nghĩa khi sử dụng

- `led1/led2/fan` thể hiện yêu cầu phần mềm, chưa có xác nhận output thực tế; UART trả trạng thái có thể sớm hơn lần task control ghi GPIO kế tiếp.
- Còi giữ quyết định trước khi cảm biến lỗi. Nếu cảm biến chưa bao giờ đọc thành công, các cờ cảnh báo bắt đầu bằng false; lỗi cảm biến không tự bật còi báo lỗi riêng.
- Dữ liệu và cấu hình không được lưu bền; khởi động lại đưa trạng thái về zero. Các ngưỡng và chân là hằng lúc biên dịch.
- `ESP_ERROR_CHECK` ở các bước khởi tạo GPIO, UART, DHT, gas và tạo task đi vào cơ chế xử lý lỗi của ESP-IDF; chỉ LCD có vòng retry chủ động. Hành vi reset/abort cụ thể phụ thuộc cấu hình SDK chưa có trong kho.
- UART0 có thể dùng chung với log/console tùy cấu hình ESP-IDF; mã chưa tách kênh log khỏi giao thức trạng thái.

Xem [luồng dữ liệu và máy trạng thái](#kien-truc) để đối chiếu cơ chế triển khai của các hành vi này.

<a id="kien-truc"></a>

## 3. Kiến trúc chương trình, data flow và các máy trạng thái

### Mô hình thực thi

Ứng dụng gồm sáu vòng lặp task, một cấu trúc trạng thái dùng chung và các driver đồng bộ. Không thấy queue, event group, software timer hay callback ngắt GPIO do application đăng ký. Các máy trạng thái bên dưới là mô hình rút ra từ điều kiện và biến trong mã; firmware không khai báo một FSM toàn cục dạng `enum`.

#### Trình tự khởi động

```mermaid
flowchart TD
    START["ESP-IDF gọi app_main"] --> S["app_state_init: xóa state về 0"]
    S --> IO["app_control_init: GPIO output, nút, input nguồn quạt"]
    IO --> BT["app_button_init: xóa trạng thái debounce"]
    BT --> UART["app_uart_init: UART và parser"]
    UART --> DHT["app_dht_init"]
    DHT --> GAS["app_gas_init: DO và ADC AO"]
    GAS --> LCD["app_lcd_init: lỗi thì log và tiếp tục"]
    LCD --> TASKS["Tạo lần lượt: dht, gas, button, control, uart, lcd"]
    TASKS --> RUN["Sáu task chạy theo bộ lập lịch FreeRTOS"]
```

Toàn bộ lời gọi init diễn ra trước lời gọi tạo task đầu tiên. Tuy nhiên, ngay khi được tạo, một task có thể được bộ lập lịch cho chạy; thứ tự tạo không bảo đảm thứ tự lần thực thi đầu. Các bước dùng `ESP_ERROR_CHECK` có thể dừng đường khởi động khi lỗi. LCD là ngoại lệ có xử lý lỗi trả về để tiếp tục.

#### Phân bổ task

| Task | Hàm vòng lặp / tệp trong `main/app/` | Priority | Stack truyền vào `xTaskCreate` | Khoảng nghỉ cấu hình | Vai trò |
| --- | --- | --- | --- | --- | --- |
| `dht` | `task_dht`, `app_dht.c` | 4 | 3072 | Chờ đầu 1500 ms; sau mỗi lần đọc 2000 ms | Cập nhật nhiệt, ẩm, valid và timestamp |
| `gas` | `task_gas`, `app_gas.c` | 5 | 2048 | 20 ms | Đọc ADC, hysteresis, cập nhật gas |
| `button` | `task_button`, `app_button.c` | 4 | 2048 | 20 ms | Polling, debounce, đảo yêu cầu output |
| `control` | `task_control`, `app_control.c` | 5 | 4096 | 20 ms | Tính `hot`, ghi output và còi |
| `uart` | `task_uart`, `app_uart.c` | 4 | 4096 | 20 ms | Ghép dòng lệnh, gửi trạng thái |
| `lcd` | `task_lcd`, `app_lcd.c` | 3 | 3072 | 250 ms; retry lỗi 5000 ms | Định dạng và ghi hai dòng LCD |

Các kích thước stack là đối số trong mã; theo API ESP-IDF chúng được tính bằng byte. Tổng phần stack yêu cầu là 18.432 byte, chưa gồm TCB, buffer driver, heap và stack hệ thống. Mã dùng `xTaskCreate`, không chủ động ghim task vào core. Chưa có đo stack high-water mark hoặc CPU load trong phạm vi phân tích.

Các vòng dùng `vTaskDelay`, không dùng `vTaskDelayUntil`: thời gian thực thi cộng vào chu kỳ. DHT có busy-wait trong critical section để đo xung; LCD có nhiều giao dịch I2C đồng bộ với timeout cho mỗi giao dịch. Do đó các con số cấu hình không phải bảo đảm thời gian thực đầu cuối.

### Trạng thái dùng chung và quyền ghi

Nguồn định nghĩa: `main/app/app_main.h`; nơi quản lý và khóa: `main/app/app_main.c`.

| Trường `app_state_t` | Ý nghĩa | Nơi ghi trong đường chạy hiện tại |
| --- | --- | --- |
| `temperature`, `humidity` | Mẫu DHT hợp lệ gần nhất | Task DHT qua `app_update_data()` |
| `measured_us` | Thời điểm hoàn tất lần đọc DHT thành công gần nhất | Task DHT |
| `sensor_valid` | Lần đọc DHT mới nhất có hợp lệ không | Task DHT, kể cả khi đọc lỗi |
| `gas_adc`, `gas_measured_us` | ADC trung bình và thời điểm lần đọc gas thành công gần nhất | Task gas qua `app_update_gas_data()` |
| `gas_valid` | Lần đọc gas mới nhất có hợp lệ không | Task gas, kể cả khi đọc lỗi |
| `gas` | Cảnh báo gas đã qua hysteresis | Task gas, chỉ commit cùng mẫu hợp lệ |
| `hot` | Cảnh báo nhiệt | Task control qua `app_set_heat_alarm()` |
| `led1`, `led2`, `fan` | Yêu cầu bật/tắt, không phải phản hồi phần cứng | Task UART gọi setter; task button gọi toggle |

`app_set_gas_alarm()` cũng được công khai nhưng không có nơi gọi trong luồng application hiện tại. Không có trường còi riêng: output còi được suy ra bằng `gas || hot`. Các biến parser UART, debounce nút, trạng thái LCD ready và biến `alarm` của task gas nằm ngoài `app_state_t` và thuộc module tương ứng.

#### Đồng bộ và tính nhất quán

`app_get_state()` sao chép toàn bộ state dưới `portENTER_CRITICAL(&state_mux)`. Các cập nhật dữ liệu, setter và toggle cũng giữ cùng khóa trong lúc sửa. Toggle thực hiện đọc–đảo–ghi trong một critical section nên không bị mất cập nhật do tách hai bước.

Khóa chỉ bao phủ thao tác bộ nhớ ngắn; không giữ khóa state trong lúc đọc cảm biến, ghi UART hoặc giao dịch I2C. Khóa `dht_mux` dùng đo xung là một khóa riêng.

Snapshot nhất quán tại thời điểm đọc, nhưng các mẫu DHT/gas có timestamp độc lập. Chuỗi đọc snapshot → tính toán → ghi GPIO không phải một giao dịch nguyên tử. Nút hoặc UART có thể đổi yêu cầu sau khi control đã lấy snapshot; thay đổi sẽ được áp dụng ở vòng sau. Nếu hai nguồn cùng đổi một output, thứ tự gọi setter/toggle thực tế quyết định kết quả, không có cơ chế ưu tiên nguồn lệnh.

### Data flow

```mermaid
flowchart TB
    DHT["DHT11 GPIO4"] --> DD["dht11_drv: 40 bit, timeout, checksum"]
    DD --> DA["task_dht: valid, T, H, timestamp"]
    MQ["MQ-2 AO GPIO36"] --> MD["mq2_drv: ADC 12 bit, trung bình 8 mẫu"]
    MD --> GA["task_gas: valid, ADC, hysteresis, timestamp"]
    RX["UART RX"] --> PARSE["task_uart: ghép dòng và xử lý lệnh"]
    BTN["GPIO nút"] --> DEB["task_button: debounce và cạnh nhấn"]
    DA --> STATE["app_state_t · state_mux"]
    GA --> STATE
    PARSE -->|"set led1 / led2 / fan"| STATE
    DEB -->|"toggle led1 / led2 / fan"| STATE
    STATE --> CTRL["task_control: snapshot, freshness, quyết định nhiệt"]
    CTRL -->|"set hot"| STATE
    CTRL --> OUT["BSP GPIO: L1, L2, fan, buzzer = gas OR hot"]
    STATE --> LCD["task_lcd: freshness, định dạng, so nội dung cũ"]
    LCD --> DISP["BSP LCD → I2C → LCD1602"]
    STATE --> TX["task_uart: lệnh hợp lệ hoặc cờ theo dõi thay đổi"]
    TX --> HOST["UART TX: bản tin trạng thái"]
```

#### Ví dụ chuỗi nhận lệnh bật đèn

```mermaid
sequenceDiagram
    participant H as Thiết bị UART
    participant U as Task UART
    participant S as State có khóa
    participant C as Task control
    participant G as BSP GPIO
    H->>U: L1_ON + CR/LF
    U->>S: app_set_light1(true)
    U->>S: app_get_state()
    S-->>U: Snapshot
    U-->>H: Một dòng trạng thái
    Note over U,C: Thứ tự phản hồi UART và ghi GPIO tùy lịch chạy
    C->>S: app_get_state() ở vòng kế tiếp phù hợp
    S-->>C: Snapshot led1 = true
    C->>G: bsp_gpio_set_light1(true)
    Note over G: PIN_LED1 đang NC nên bỏ qua ghi phần cứng
```

### Máy trạng thái cảnh báo gas

Nguồn: `task_gas()` và `app_update_gas_data()`. Mô hình chỉ xét hai trạng thái cờ cảnh báo; độ hợp lệ của mẫu là chiều trạng thái riêng.

```mermaid
stateDiagram-v2
    [*] --> KhongCanhBao
    KhongCanhBao --> CanhBao: Mẫu hợp lệ và ADC > 3500
    CanhBao --> KhongCanhBao: Mẫu hợp lệ và ADC < 3150
    KhongCanhBao --> KhongCanhBao: ADC <= 3500 hoặc đọc lỗi
    CanhBao --> CanhBao: ADC >= 3150 hoặc đọc lỗi
```

Ở đúng 3500, trạng thái không cảnh báo không bật; ở đúng 3150, cảnh báo đang bật không tắt. Khi đọc lỗi, `gas_valid` thành false, nhưng `gas`, ADC và timestamp tốt trước đó giữ nguyên. Biến local `alarm` của task gas cũng giữ quyết định trước đó.

### Máy trạng thái cảnh báo nhiệt và còi

```mermaid
stateDiagram-v2
    [*] --> BinhThuong
    BinhThuong --> Nong: Mẫu DHT mới và T > 40
    Nong --> BinhThuong: Mẫu DHT mới và T <= 40
    BinhThuong --> BinhThuong: Mẫu lỗi hoặc quá hạn
    Nong --> Nong: Mẫu lỗi hoặc quá hạn
```

Task control khởi đầu mỗi vòng với `hot` từ snapshot rồi chỉ thay đổi khi DHT còn mới. Còi sử dụng `hot` vừa tính và `gas` trong snapshot đó.

| `gas` | `hot` | Còi | Chữ cảnh báo LCD |
| --- | --- | --- | --- |
| 0 | 0 | Tắt | `OK` |
| 0 | 1 | Bật | `HOT` |
| 1 | 0 | Bật | `GAS` |
| 1 | 1 | Bật | `GAS` |

LCD và UART là các task đọc độc lập nên có thể quan sát trạng thái ở thời điểm khác với lần ghi còi. Không có latch yêu cầu người dùng xác nhận để tắt cảnh báo.

### Máy trạng thái chất lượng dữ liệu

Áp dụng riêng cho DHT và gas, với ngưỡng tuổi tương ứng 6.000 ms và 1.000 ms. “Quá hạn” là trạng thái được suy ra khi gọi helper freshness; không có task riêng ghi cờ stale.

```mermaid
stateDiagram-v2
    [*] --> KhongHopLe
    KhongHopLe --> ConMoi: Đọc thành công và ghi timestamp
    ConMoi --> ConMoi: Đọc thành công, làm mới timestamp
    ConMoi --> KhongHopLe: Lần đọc mới thất bại
    ConMoi --> QuaHan: Tuổi mẫu vượt giới hạn, chưa cập nhật
    QuaHan --> ConMoi: Đọc thành công
    QuaHan --> KhongHopLe: Đọc thất bại
    KhongHopLe --> KhongHopLe: Tiếp tục đọc lỗi
```

Khi không hợp lệ hoặc quá hạn, hiển thị số đo báo lỗi nhưng quyết định cảnh báo cũ được giữ. Với DHT, control kiểm tra freshness trước khi đánh giá nhiệt. Với gas, task đánh giá ngay mỗi lần đọc thành công; freshness chỉ được LCD/UART dùng để quyết định hiện số ADC.

### Máy trạng thái debounce nút

Máy dưới đây mô tả một trong ba nút; các nút có trạng thái độc lập. Bất cứ khi nào raw đổi, `changed_us` được đặt lại. Chỉ chấp nhận stable mới nếu raw giữ nguyên đủ 30 ms qua các lần polling.

```mermaid
stateDiagram-v2
    [*] --> DaNha
    DaNha --> ChoNhan: raw chuyển sang nhấn
    ChoNhan --> DaNha: raw trở lại nhả trước khi đủ thời gian
    ChoNhan --> DaNhan: raw nhấn đủ 30 ms / toggle một lần
    DaNhan --> ChoNha: raw chuyển sang nhả
    ChoNha --> DaNhan: raw trở lại nhấn trước khi đủ thời gian
    ChoNha --> DaNha: raw nhả đủ 30 ms / không toggle
```

Đây là cách diễn giải `raw/stable/changed_us`, không phải bốn biến trạng thái được khai báo trong mã. Giữ nút ở `DaNhan` không lặp hành động. Với cấu hình NC, raw luôn là không nhấn nên máy không rời trạng thái ban đầu.

### Máy trạng thái parser UART

Nguồn: `command[32]`, `used`, `overflow` trong `app_uart.c`. Buffer tích lũy qua nhiều vòng task; chưa có timeout cho dòng chưa kết thúc.

```mermaid
stateDiagram-v2
    [*] --> Rong
    Rong --> ThuThap: Nhận ký tự thường / lưu ký tự
    Rong --> Rong: CR hoặc LF / bỏ qua
    ThuThap --> ThuThap: Ký tự thường và used < 31 / lưu
    ThuThap --> Tran: Ký tự thứ 32 / overflow = true
    ThuThap --> Rong: CR hoặc LF / xử lý lệnh rồi reset
    Tran --> Tran: Ký tự thường / bỏ qua
    Tran --> Rong: CR hoặc LF / báo quá dài rồi reset
```

Lệnh hợp lệ đặt cờ `reply`; sau khi xử lý hết buffer RX của vòng hiện tại, task có thể gửi một trạng thái. Lệnh lạ gửi lỗi ngay. Trường hợp RX chứa nhiều lệnh và lỗi có thể tạo nhiều dòng lỗi cộng một dòng trạng thái.

### Máy trạng thái phục hồi LCD

Nguồn: `ready` trong `bsp_lcd.c`, `bus_installed` trong driver, `redraw` và hai dòng previous trong task.

```mermaid
stateDiagram-v2
    [*] --> ChuaSanSang
    ChuaSanSang --> SanSang: bsp_lcd_init thành công
    ChuaSanSang --> DoiThuLai: Khởi tạo thất bại / log
    SanSang --> SanSang: Nội dung không đổi / không ghi
    SanSang --> SanSang: Ghi thành công / cập nhật previous
    SanSang --> DoiThuLai: Ghi lỗi / ready = false, redraw = true
    DoiThuLai --> ChuaSanSang: Hết thời gian nghỉ retry
```

`bsp_lcd_init()` trả ngay nếu `ready` đã đúng. Bus I2C chỉ được cài một lần khi thành công; khi LCD lỗi, lần thử lại gửi chuỗi khởi tạo LCD trên bus hiện hữu, không có thuật toán phục hồi bus bị kẹt bằng xung GPIO hoặc cài lại driver bus.

### Điểm mở rộng và giới hạn kiến trúc

| Nhu cầu | Vị trí liên quan | Việc cần giải quyết |
| --- | --- | --- |
| Kích hoạt đèn/quạt/nút vật lý | `board.h`, `bsp_gpio.c` | Gán chân phù hợp, xác nhận mức tác động và điện trở kéo input |
| Phản hồi quạt thực tế | `bsp_gpio_is_fan_powered()`, `app_state_t` | Tách trạng thái yêu cầu và đo được, bổ sung task/luồng cập nhật |
| Đổi ngưỡng khi chạy | `app_config.h`, UART, state | Hiện ngưỡng là macro; cần quy định API cập nhật và đồng bộ |
| Tách giao thức khỏi log | `board.h`, `uart_drv.c`, cấu hình SDK | UART0 hiện giữ nguyên mapping, chưa dành riêng một cổng |
| Bảo đảm deadline | Task và driver DHT/LCD | Cần đo thời gian thực tế, thời gian critical section và cấu hình tick |
| Báo lỗi cảm biến riêng | Freshness helper và control | Hiện giữ cảnh báo cũ, chưa có output báo lỗi độc lập |

Các mục này là điểm mở rộng được suy ra từ mã, không phải chức năng đã triển khai. Ma trận hành vi hiện có được trình bày tại [tính năng hiện tại](#tinh-nang).

<a id="freertos"></a>

## 4. FreeRTOS trong dự án

FreeRTOS được tích hợp trong ESP-IDF; dự án không cần sao chép riêng một thư mục `Middlewares/Third_Party/FreeRTOS` như cách thường gặp khi tạo dự án STM32 bằng CubeMX. `main/CMakeLists.txt` nối dự án vào hệ thống build ESP-IDF; header FreeRTOS được lấy từ SDK.

Các application module gọi API trực tiếp:

```c
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

xTaskCreate(task_button, "button", 2048, NULL, 4, NULL);
vTaskDelay(pdMS_TO_TICKS(BUTTON_TASK_PERIOD_MS));
```

ESP-IDF đã khởi động scheduler trước khi gọi `app_main()`. Trong đường khởi động thông thường của ESP-IDF, application tạo thêm task mà không tự gọi lại `vTaskStartScheduler()`. Mã hiện tại không dùng lớp CMSIS-RTOS `osThreadNew()` hoặc `osKernelStart()`.

| Nội dung | Trong firmware hiện tại |
| --- | --- |
| Tạo task | `xTaskCreate()` |
| Nhường CPU trong các vòng polling | `vTaskDelay()` |
| Quy đổi mili giây sang tick | `pdMS_TO_TICKS()` |
| Bảo vệ shared state | `portMUX_TYPE` và `portENTER_CRITICAL` / `portEXIT_CRITICAL` |
| Queue / semaphore / event group ở application | Chưa sử dụng |
| Quản lý vòng đời task | Tạo lúc boot; vòng lặp vô hạn; không có đường xóa và tạo lại task |

Không có `sdkconfig` được cung cấp nên chưa xác định tick rate, số core được bật hoặc cấu hình scheduler cụ thể của bản firmware sẽ build.

<a id="race-condition"></a>

## 5. Race condition và cách khắc phục

### 5.1 Phân biệt lỗi truy cập dữ liệu và thứ tự xử lý

**Data race** là truy cập xung đột vào cùng vùng nhớ mà thiếu đồng bộ cần thiết, trong đó có ít nhất một thao tác ghi. **Race condition về logic** là kết quả phụ thuộc vào thứ tự xử lý các thao tác, kể cả khi từng thao tác đã được khóa đúng. Việc một task dùng snapshot cũ còn có thể chỉ tạo độ trễ cập nhật nếu hệ thống chấp nhận áp dụng ở vòng sau.

Qua các đường gọi hiện tại, chưa thấy data race trên `app_state_t`: biến `state` là `static` trong `app_main.c`, các API đọc/ghi đều giữ cùng `state_mux`. Đây là kết luận từ kiểm tra mã, không phải chứng minh bằng công cụ phát hiện race hay chạy stress test.

### 5.2 Những cơ chế đang bảo vệ đúng

```c
/* Sao chép nhất quán tại thời điểm giữ khóa. */
portENTER_CRITICAL(&state_mux);
result = state;
portEXIT_CRITICAL(&state_mux);

/* Đảo trạng thái như một thao tác đọc-sửa-ghi nguyên tử đối với các API cùng khóa. */
portENTER_CRITICAL(&state_mux);
*flag = !*flag;
portEXIT_CRITICAL(&state_mux);
```

- Không đọc từng trường của state gốc ngoài khóa; các task nhận bản sao qua `app_get_state()`.
- Nhiệt độ, độ ẩm, timestamp và valid được commit trong cùng critical section; dữ liệu gas cũng được cập nhật theo nhóm.
- Chỉ task control ghi các output trong runtime. Việc khởi tạo mức output xảy ra trước khi tạo các task.
- `buttons[]` chỉ được task button sử dụng sau init; buffer parser chỉ do task UART sử dụng; LCD ready/bus state chỉ do task LCD sử dụng sau giai đoạn init tuần tự. Vì vậy chưa cần thêm khóa cho các biến này trong đường chạy hiện tại.

Không dùng `volatile` để thay thế khóa. Không chuyển các thao tác driver hoặc lời gọi có thể chờ vào trong critical section của state.

### 5.3 UART và nút cùng điều khiển một thiết bị

Giả sử `led1 = false`, UART nhận `L1_ON` gần lúc nút đèn 1 được xác nhận nhấn:

| Thứ tự được thực thi | Giá trị cuối |
| --- | --- |
| UART set true → nút toggle | false |
| Nút toggle → UART set true | true |

Không có ghi đè do thiếu khóa, nhưng không có quy tắc ưu tiên UART hay nút. Với chân nút hiện là NC, tình huống này chưa phát sinh từ nút vật lý; cần xem xét khi gán chân thật.

**Khắc phục nếu yêu cầu thứ tự rõ ràng:** UART và nút gửi command vào queue, control nhận command và là nơi duy nhất sửa các trạng thái điều khiển. Cần định nghĩa xử lý theo thứ tự nhận hoặc ưu tiên nguồn; queue đơn thuần chỉ tuần tự hóa các command đã được gửi, không tự quyết định nguồn nào quan trọng hơn. Đồng thời quy định queue đầy thì từ chối, chờ hay báo lỗi; không được âm thầm làm mất lệnh.

### 5.4 Snapshot cũ trong task control

```text
1. Control lấy snapshot fan = false.
2. UART cập nhật shared state fan = true.
3. Control ghi output theo snapshot false.
4. Vòng control sau đọc fan = true rồi áp dụng.
```

Đây là độ trễ giữa yêu cầu và output; shared state không bị control ghi ngược về false. Thời gian chờ chịu ảnh hưởng của khoảng nghỉ 20 ms, thời gian xử lý và bộ lập lịch, nên không có bảo đảm cứng rằng luôn dưới 20 ms.

**Khắc phục nếu cần giảm độ trễ:** đánh thức control bằng queue hoặc task notification khi có lệnh. Để tránh mất thông tin lệnh, dùng queue chứa payload; notification có thể phù hợp khi chỉ cần báo “có state mới, hãy đọc lại”. Nếu cần giữ lại mọi sự kiện, không chỉ dùng một cờ báo thay đổi.

### 5.5 Trạng thái cảm biến và cảnh báo được cập nhật ở hai thời điểm

DHT ghi mẫu nhiệt mới vào state trước khi control tính lại `hot`. LCD hoặc UART có thể đọc được `temperature = 45` nhưng `hot = false` trong khoảng giữa hai bước. Snapshot vẫn nhất quán về bộ nhớ, nhưng các trường chưa chắc đại diện cho một quyết định điều khiển đã được tính từ cùng phiên bản mẫu.

**Khắc phục khi cần nhất quán giữa mẫu và cảnh báo:** tính và commit quyết định liên quan cùng mẫu trong một bước có khóa, hoặc để control xuất một snapshot kết quả riêng kèm timestamp/phiên bản mẫu đã xử lý. Cần giữ quy tắc một nơi sở hữu quyết định `hot`; không cho DHT và control cùng tính và ghi cảnh báo độc lập.

### 5.6 UART phản hồi trước khi output được áp dụng

`app_uart_send_state()` phản ánh shared state tại lần đọc của nó, không phải xác nhận phần cứng. Ngoài ra task UART lấy snapshot `current` để phát hiện thay đổi rồi hàm gửi lại lấy snapshot thứ hai: dữ liệu dùng phát hiện thay đổi và dữ liệu được gửi có thể khác nhau, dẫn đến bản tin lặp hoặc gộp thay đổi.

**Khắc phục theo yêu cầu giao thức:**

- Nếu chỉ cần bản trạng thái nhất quán cho mỗi vòng, truyền chính snapshot `current` vào hàm định dạng/gửi và dùng snapshot đó làm mốc so sánh lần sau.
- Nếu cần xác nhận lệnh đã áp dụng, trả ACK từ control sau bước ghi output, kèm command ID.
- Tách `requested`, `applied` và `feedback` khi cần: yêu cầu phần mềm, mức output đã áp dụng và tín hiệu phản hồi phần cứng có ý nghĩa khác nhau.

Polling snapshot có thể bỏ qua biến đổi nhanh `false → true → false` giữa hai lần đọc. Nếu phải ghi nhận mọi chuyển trạng thái, cần event queue thay vì chỉ so sánh trạng thái cuối.

### 5.7 Các nguy cơ khi mở rộng

| Thay đổi sau này | Nguy cơ | Biện pháp |
| --- | --- | --- |
| Thêm task gọi LCD/I2C | `ready`, `bus_installed` và chuỗi giao dịch bị truy cập đồng thời | Một task sở hữu LCD; hoặc mutex cho toàn bộ thao tác thiết bị |
| Thêm nhiều nơi gửi UART | Nội dung và CRLF của các dòng có thể xen kẽ giữa các lời gọi | Một task TX hoặc mutex bao trọn một bản tin |
| Task khác gọi `app_set_gas_alarm()` | Task gas giữ biến local `alarm` cũ rồi ghi đè quyết định bên ngoài | Giữ một nơi sở hữu cảnh báo gas hoặc thiết kế lại cơ chế command |
| Thêm ISR điều khiển | Dùng API task thường hoặc chờ trong ISR không phù hợp | Chuyển sự kiện qua API FreeRTOS dành cho ISR, xử lý ở task |
| Ghi lại toàn bộ snapshot vào state | Có thể xóa cập nhật mới của task khác | Chỉ cập nhật các trường thuộc trách nhiệm, dưới cùng khóa |

Các mục trong bảng là nguy cơ nếu thay đổi kiến trúc, không phải tất cả đều là lỗi đang xảy ra trong firmware hiện tại.

### 5.8 Kiến trúc đề xuất khi cần tuần tự hóa lệnh

```mermaid
flowchart LR
    UART["Task UART"] -->|"SET L1/L2/FAN"| Q["Command queue"]
    BTN["Task button"] -->|"TOGGLE L1/L2/FAN"| Q
    Q --> CTRL["Task control: xử lý lệnh và ghi output"]
    SENSOR["Task DHT và gas"] --> SAMPLE["Mẫu cảm biến có khóa"]
    SAMPLE --> CTRL
    CTRL --> RESULT["Kết quả điều khiển và phiên bản đã áp dụng"]
    RESULT --> LCD["Task LCD"]
    RESULT --> TX["Task UART: trạng thái / ACK"]
```

Đây là đề xuất cải tiến, **chưa triển khai**. Với quy mô hiện tại, có thể tiếp tục dùng shared state có khóa nếu chấp nhận độ trễ polling và quy tắc xử lý theo thứ tự thực thi. Không cần chuyển mọi luồng cảm biến sang queue chỉ để xử lý lệnh điều khiển.

<a id="kiem-chung"></a>

## 6. Các kịch bản kiểm chứng đề xuất

Những kịch bản dưới đây chưa được chạy trên bo mạch trong lần phân tích này.

| Nhóm | Kịch bản | Kết quả theo mã hiện tại |
| --- | --- | --- |
| Boot | Reset khi ngoại vi bình thường | State về zero, init ngoại vi, tạo sáu task |
| DHT | Mẫu 40.0 °C rồi > 40.0 °C | Lần đầu không báo nóng, lần sau bật `hot` khi control xử lý |
| DHT lỗi | Mất DHT sau khi đã có cảnh báo nóng | `sensor_valid` false, hiển thị lỗi, giữ `hot` |
| Gas bật | ADC 3500 rồi 3501 khi chưa báo | Giữ tắt ở 3500, bật ở 3501 |
| Gas tắt | ADC 3150 rồi 3149 khi đang báo | Giữ bật ở 3150, tắt ở 3149 |
| Gas lỗi | Đọc lỗi sau khi đã bật gas | `gas_valid` false, giữ cảnh báo và giá trị tốt cũ |
| Freshness | Không cập nhật mẫu qua ngưỡng tuổi | Hiển thị ERR, giữ cờ cảnh báo trước đó |
| Còi | Thử bốn tổ hợp gas/hot | Output đúng phép OR; LCD ưu tiên GAS |
| UART | CR, LF, CRLF, dòng rỗng | Kết thúc dòng phù hợp, bỏ qua dòng rỗng |
| UART | Lệnh lạ, thêm khoảng trắng, quá 31 ký tự | Báo lỗi tương ứng; reset parser sau dấu kết thúc dòng |
| UART | Nhiều lệnh trong một buffer RX | Xử lý tuần tự, trạng thái phản hồi có thể được gộp cuối lượt |
| LCD | Rút LCD, sau đó nối lại | Log lỗi, thử khởi tạo lại theo vòng retry |
| Nút | Gán chân thử nghiệm; nhấn có dội, giữ rồi nhả | Một lần toggle cho một cạnh nhấn đã ổn định |
| Đồng thời | Gửi ON cùng lúc xác nhận nút nhấn | Kết quả theo thứ tự set/toggle, không hỏng dữ liệu |
| Output | Thay đổi state khi control đang có snapshot cũ | Output được đồng bộ lại ở vòng tiếp theo |

Để kiểm chứng timing và tài nguyên, cần đo thời gian từ lệnh đến GPIO, thời gian critical section DHT, stack còn trống và khả năng tràn RX/queue trong cấu hình build thực tế. Các phép đo này bổ sung bằng chứng cho phân tích mã; build tài liệu MkDocs không kiểm chứng firmware.
