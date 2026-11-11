#include "board.h"
#include "smart_home_app.h"

void app_main(void)
{
    board_init();
    smart_home_app_init();
}
