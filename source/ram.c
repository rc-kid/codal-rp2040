#include "hardware/irq.h"
#include "hardware/platform_defs.h"
#include "hardware/structs/nvic.h"
#include "hardware/structs/scb.h"

#include "pico/mutex.h"
#include "pico/assert.h"

#include "ram.h"

__force_inline void irq_set_enabled_(uint num, bool enabled)
{
    uint32_t mask = 1u << (num & 31u);
#if PICO_RP2040
    if (enabled)
    {
        // Clear pending before enable
        // (if IRQ is actually asserted, it will immediately re-pend)
        nvic_hw->icpr = mask;
        nvic_hw->iser = mask;
    }
    else
    {
        nvic_hw->icer = mask;
    }
#else
    // more than 32 IRQs, the NVIC registers are banked by 32
    uint bank = num / 32u;
    if (enabled)
    {
        nvic_hw->icpr[bank] = mask;
        nvic_hw->iser[bank] = mask;
    }
    else
    {
        nvic_hw->icer[bank] = mask;
    }
#endif
}

REAL_TIME_FUNC
void ram_irq_set_enabled(uint num, bool enabled)
{
    irq_set_enabled_(num, enabled);
}

REAL_TIME_FUNC
void ram_irq_set_priority(uint num, uint8_t hardware_priority)
{
    // note that only 32 bit writes are supported
    io_rw_32 *p = &nvic_hw->ipr[num >> 2];
    *p = (*p & ~(0xffu << (8 * (num & 3u)))) | (((uint32_t)hardware_priority) << (8 * (num & 3u)));
}
