#include <chrono>
#include <modm/board.hpp>
#include <modm/architecture/interface/delay.hpp>
#include <tusb.h>

using namespace std::chrono_literals;

int
main()
{
    Board::initialize();
    Board::initializeUsb();
    tusb_init();

    // Blink pattern durations in ms; the loop must keep running so tud_task() can service USB
    constexpr uint32_t blink_ms[] = {150, 150, 150, 550};
    uint32_t phase = 0;
    uint32_t elapsed = 0;
    Board::Led::toggle();

    while (true)
    {
        tud_task();
        modm::delay(1ms);

        if (++elapsed >= blink_ms[phase])
        {
            elapsed = 0;
            Board::Led::toggle();
            phase = (phase + 1) % 4;
        }
    }
}
