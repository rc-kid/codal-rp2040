#include "RP2040LowLevelTimer.h"
#include "CodalDmesg.h"
#include "hardware/irq.h"
#include "hardware/timer.h"
#include "hardware/structs/scb.h"
#include "ram.h"

#define PRESCALE_VALUE_MAX 9

// The timer block used by CODAL. RP2040 has a single timer, which is shared with pico-sdk. RP2350 has two, CODAL takes
// timer1 so that it can pause and reset its counter without affecting the pico-sdk time functions that use timer0.
#if PICO_RP2040
#define CODAL_TIMER_HW timer_hw
#define CODAL_TIMER_IRQ_0 TIMER_IRQ_0
#define CODAL_TIMER_ISR(n) isr_timer_##n
#else
#define CODAL_TIMER_HW timer1_hw
#define CODAL_TIMER_IRQ_0 TIMER1_IRQ_0
#define CODAL_TIMER_ISR(n) isr_timer1_##n
#endif

using namespace codal;

static RP2040LowLevelTimer *instance = NULL;

static inline irq_handler_t *get_vtable(void)
{
    return (irq_handler_t *)scb_hw->vtor;
}

inline uint alarm_irq_number(uint8_t num)
{
    return CODAL_TIMER_IRQ_0 + num;
}

inline int alarms_enabled()
{
    int count = 0;
    for (unsigned i = 0; i < NUM_ALARMS; i++)
        count += NVIC_GetEnableIRQ((IRQn_Type)alarm_irq_number(i));
    return count;
}

void timer_handler(uint8_t instance_number)
{
    if (instance == NULL)
        return;

    uint8_t channel_bitmsk = CODAL_TIMER_HW->intr;
    CODAL_TIMER_HW->intr = channel_bitmsk;

    if (instance->timer_pointer)
        instance->timer_pointer(channel_bitmsk);
}

extern "C" void CODAL_TIMER_ISR(0)()
{
    timer_handler(0);
}
extern "C" void CODAL_TIMER_ISR(1)()
{
    timer_handler(1);
}
extern "C" void CODAL_TIMER_ISR(2)()
{
    timer_handler(2);
}
extern "C" void CODAL_TIMER_ISR(3)()
{
    timer_handler(3);
}

RP2040LowLevelTimer::RP2040LowLevelTimer() : LowLevelTimer(3)
{
    if (!instance)
    {
        irq_msk = 0;
        instance = this;
        this->timer = CODAL_TIMER_HW;
        disable();
        setIRQPriority(2);
        setBitMode(BitMode32);
        reset();
    }

    irq_msk = CODAL_TIMER_HW->inte;
}

int RP2040LowLevelTimer::setIRQPriority(int priority)
{
    for (unsigned i = 0; i < NUM_ALARMS; i++)
        NVIC_SetPriority((IRQn_Type)alarm_irq_number(i), priority);
    return DEVICE_OK;
}

int RP2040LowLevelTimer::enable()
{
    for (unsigned i = 0; i < NUM_ALARMS; i++)
        NVIC_ClearPendingIRQ((IRQn_Type)alarm_irq_number(i));

    CODAL_TIMER_HW->pause = 0;
    return DEVICE_OK;
}

int RP2040LowLevelTimer::enableIRQ()
{
    CODAL_TIMER_HW->inte = irq_msk;
    return DEVICE_OK;
}

int RP2040LowLevelTimer::disable()
{
    disableIRQ();
    CODAL_TIMER_HW->pause = 1;
    return DEVICE_OK;
}

int RP2040LowLevelTimer::disableIRQ()
{
    irq_msk = CODAL_TIMER_HW->inte;
    CODAL_TIMER_HW->inte = 0;
    return DEVICE_OK;
}

int RP2040LowLevelTimer::reset()
{
    int wasEnabled = alarms_enabled();
    disableIRQ();

    CODAL_TIMER_HW->timelw = 0;
    CODAL_TIMER_HW->timehw = 0;

    if (wasEnabled > 0)
        enableIRQ();

    return DEVICE_OK;
}

int RP2040LowLevelTimer::setMode(TimerMode t)
{
    return DEVICE_NOT_IMPLEMENTED;
}

REAL_TIME_FUNC
int RP2040LowLevelTimer::setCompare(uint8_t channel, uint32_t value)
{
    if (channel > getChannelCount() - 1)
        return DEVICE_INVALID_PARAMETER;

    CODAL_TIMER_HW->alarm[channel] = value;
    hw_set_bits(&CODAL_TIMER_HW->inte, (1 << channel));
    ram_irq_set_priority(alarm_irq_number(channel), 2 << 6);
    ram_irq_set_enabled(alarm_irq_number(channel), true);

    return DEVICE_OK;
}

int RP2040LowLevelTimer::offsetCompare(uint8_t channel, uint32_t value)
{
    if (channel > getChannelCount() - 1)
        return DEVICE_INVALID_PARAMETER;

    CODAL_TIMER_HW->alarm[channel] = CODAL_TIMER_HW->alarm[channel] + value;
    hw_set_bits(&CODAL_TIMER_HW->inte, (1 << channel));

    return DEVICE_OK;
}

int RP2040LowLevelTimer::clearCompare(uint8_t channel)
{
    if (channel > getChannelCount() - 1)
        return DEVICE_INVALID_PARAMETER;

    hw_clear_bits(&CODAL_TIMER_HW->inte, (1 << channel));
    return DEVICE_OK;
}

REAL_TIME_FUNC
uint32_t RP2040LowLevelTimer::captureCounter()
{
    return CODAL_TIMER_HW->timerawl;
}

int RP2040LowLevelTimer::setClockSpeed(uint32_t speedKHz)
{
    return DEVICE_NOT_IMPLEMENTED;
}

int RP2040LowLevelTimer::setBitMode(TimerBitMode t)
{
    return DEVICE_NOT_IMPLEMENTED;
}

int RP2040LowLevelTimer::setSleep(bool doSleep)
{
    return DEVICE_NOT_IMPLEMENTED;
}