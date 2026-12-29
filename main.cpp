#include <chrono>
#include <modm/board.hpp>
#include <modm/architecture/interface/delay.hpp>
#include <modm_lwip.hpp>
#include <tusb.h>

#include "et_smoke_test.h"
#include "tcp_echo.h"
#include "usb_network.h"

using namespace std::chrono_literals;

static_assert(__cplusplus >= 202302L, "C++23 or newer is required");

int
main()
{
    Board::initialize();

    if (!et_smoke_test())
    {
        // Fast blink forever so a failed ExecuTorch check is visible on the board
        while (true)
        {
            Board::Led::toggle();
            modm::delay(50ms);
        }
    }

    Board::initializeUsb();
    tusb_init();

    modm::lwip::initialize();
    usb_network_init();
    tcp_echo_init();

    // Blink pattern durations in ms; the loop must keep running so USB and lwIP are serviced
    constexpr uint32_t blink_ms[] = {150, 150, 150, 550};
    uint32_t phase = 0;
    uint32_t elapsed = 0;
    Board::Led::toggle();

    while (true)
    {
        tud_task();
        usb_network_task();
        modm::lwip::processTimeouts();
        tcp_echo_task();
        modm::delay(1ms);

        if (++elapsed >= blink_ms[phase])
        {
            elapsed = 0;
            Board::Led::toggle();
            phase = (phase + 1) % 4;
        }
    }
}
