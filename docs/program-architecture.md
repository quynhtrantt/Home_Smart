# Kiến trúc chương trình, data flow và máy trạng thái

## Mô hình thực thi

Ứng dụng gồm sáu vòng lặp task, một cấu trúc trạng thái dùng chung và các driver đồng bộ. Không thấy queue, event group, software timer hay callback ngắt GPIO do application đăng ký. Các máy trạng thái bên dưới là mô hình rút ra từ điều kiện và biến trong mã; firmware không khai báo một FSM toàn cục dạng `enum`.

### Trình tự khởi động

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

### Phân bổ task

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

## Trạng thái dùng chung và quyền ghi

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

### Đồng bộ và tính nhất quán

`app_get_state()` sao chép toàn bộ state dưới `portENTER_CRITICAL(&state_mux)`. Các cập nhật dữ liệu, setter và toggle cũng giữ cùng khóa trong lúc sửa. Toggle thực hiện đọc–đảo–ghi trong một critical section nên không bị mất cập nhật do tách hai bước.

Khóa chỉ bao phủ thao tác bộ nhớ ngắn; không giữ khóa state trong lúc đọc cảm biến, ghi UART hoặc giao dịch I2C. Khóa `dht_mux` dùng đo xung là một khóa riêng.

Snapshot nhất quán tại thời điểm đọc, nhưng các mẫu DHT/gas có timestamp độc lập. Chuỗi đọc snapshot → tính toán → ghi GPIO không phải một giao dịch nguyên tử. Nút hoặc UART có thể đổi yêu cầu sau khi control đã lấy snapshot; thay đổi sẽ được áp dụng ở vòng sau. Nếu hai nguồn cùng đổi một output, thứ tự gọi setter/toggle thực tế quyết định kết quả, không có cơ chế ưu tiên nguồn lệnh.

## Data flow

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

### Ví dụ chuỗi nhận lệnh bật đèn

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

## Máy trạng thái cảnh báo gas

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

## Máy trạng thái cảnh báo nhiệt và còi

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

## Máy trạng thái chất lượng dữ liệu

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

## Máy trạng thái debounce nút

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

## Máy trạng thái parser UART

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

## Máy trạng thái phục hồi LCD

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

## Điểm mở rộng và giới hạn kiến trúc

| Nhu cầu | Vị trí liên quan | Việc cần giải quyết |
| --- | --- | --- |
| Kích hoạt đèn/quạt/nút vật lý | `board.h`, `bsp_gpio.c` | Gán chân phù hợp, xác nhận mức tác động và điện trở kéo input |
| Phản hồi quạt thực tế | `bsp_gpio_is_fan_powered()`, `app_state_t` | Tách trạng thái yêu cầu và đo được, bổ sung task/luồng cập nhật |
| Đổi ngưỡng khi chạy | `app_config.h`, UART, state | Hiện ngưỡng là macro; cần quy định API cập nhật và đồng bộ |
| Tách giao thức khỏi log | `board.h`, `uart_drv.c`, cấu hình SDK | UART0 hiện giữ nguyên mapping, chưa dành riêng một cổng |
| Bảo đảm deadline | Task và driver DHT/LCD | Cần đo thời gian thực tế, thời gian critical section và cấu hình tick |
| Báo lỗi cảm biến riêng | Freshness helper và control | Hiện giữ cảnh báo cũ, chưa có output báo lỗi độc lập |

Các mục này là điểm mở rộng được suy ra từ mã, không phải chức năng đã triển khai. Ma trận hành vi hiện có được trình bày tại [tính năng hiện tại](features.md).
