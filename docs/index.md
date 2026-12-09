# Kiến trúc tổng quan

## Phạm vi và nền tảng thực tế

Tài liệu phân tích mã C và header trong `main/` tại thời điểm 06/12/2026, bao gồm các thay đổi đang có trong thư mục làm việc. Đây là phân tích tĩnh; chưa xác nhận hành vi bằng cách nạp và chạy trên bo mạch. Tệp ghi chú `main/tom_tat_cuoc_tro_chuyen.m` không được dùng làm căn cứ cho hành vi firmware.

!!! info "Nền tảng là ESP32"
    Dù yêu cầu ban đầu nhắc STM32, mã hiện tại dùng ESP-IDF, FreeRTOS, `esp_timer`, `esp_adc` và API `driver/*`. `main/CMakeLists.txt` khai báo `REQUIRED_IDF_TARGETS esp32` và tên dự án `esp32_smart_home`. Không thấy STM32 HAL, CMSIS hoặc cấu hình STM32 trong phạm vi mã được phân tích.

Ứng dụng nhà thông minh đọc DHT11 và MQ-2, nhận lệnh UART hoặc nút nhấn, duy trì trạng thái dùng chung, phát còi cảnh báo và hiển thị LCD1602. Sáu task FreeRTOS chia trách nhiệm theo chức năng. Chưa có Wi-Fi, MQTT, cloud hoặc ứng dụng điện thoại trong mã hiện tại.

## Sơ đồ hệ thống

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

## Các lớp phần mềm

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

## Cấu hình phần cứng hiện tại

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

## Điểm vào và cách tổ chức build firmware

`app_main()` là điểm vào ứng dụng. Nó khởi tạo trạng thái, khởi tạo toàn bộ ngoại vi, sau đó tạo các task. Chi tiết thứ tự và lịch task nằm ở [kiến trúc chương trình](program-architecture.md).

`main/CMakeLists.txt` có hai nhánh: đăng ký component khi có `idf_component_register`, hoặc gọi project ESP-IDF khi được dùng làm thư mục project. Kho hiện tại không có `sdkconfig` hay manifest chốt phiên bản ESP-IDF; không thể kết luận firmware đã build thành công chỉ từ cấu trúc này. Bộ tài liệu không thay đổi firmware hoặc tạo bản port STM32.

## Dùng bộ tài liệu MkDocs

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

Đọc tiếp [tính năng hiện tại](features.md) để phân biệt chức năng đã có logic, phần đã nối phần cứng và các giới hạn đang tồn tại.
