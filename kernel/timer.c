#include "timer.h"
#include "idt.h"
#include "pic.h"
#include "io.h"
#include "thread.h"

#define PIT_CHANNEL0 0x40
#define PIT_COMMAND  0x43
#define PIT_BASE_HZ  1193180

static volatile uint32_t timer_ticks = 0;
static uint32_t timer_freq = 100;

static void timer_callback(registers_t* regs) {
    (void)regs;
    timer_ticks++;
    /* Send EOI before switching stacks so the PIT keeps firing */
    pic_send_eoi(0);
    thread_schedule_tick();
}

void timer_init(uint32_t frequency_hz) {
    if (frequency_hz == 0) {
        frequency_hz = 100;
    }
    timer_freq = frequency_hz;

    uint32_t divisor = PIT_BASE_HZ / frequency_hz;

    /* Channel 0, lobyte/hibyte, mode 3 (square wave), binary */
    outb(PIT_COMMAND, 0x36);
    outb(PIT_CHANNEL0, (uint8_t)(divisor & 0xFF));
    outb(PIT_CHANNEL0, (uint8_t)((divisor >> 8) & 0xFF));

    idt_register_irq(0, timer_callback);
}

uint32_t timer_get_ticks(void) {
    return timer_ticks;
}

uint32_t timer_get_seconds(void) {
    return timer_ticks / timer_freq;
}
