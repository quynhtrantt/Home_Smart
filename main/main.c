#include "board.h"
#include "smart_home_app.h"

void app_main(void) {
    // 1. Khởi tạo toàn bộ phần cứng (BSP -> Driver)
    board_init();
    
    // 2. Khởi chạy logic ứng dụng (FreeRTOS)
    smart_home_app_init();
}