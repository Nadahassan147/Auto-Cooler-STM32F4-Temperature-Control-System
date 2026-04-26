#include "Nvic.h"

#define NVIC_ISER0 (*(volatile uint32 *)0xE000E100UL)
#define NVIC_ISER1 (*(volatile uint32 *)0xE000E104UL)
#define NVIC_ISER2 (*(volatile uint32 *)0xE000E108UL)

#define NVIC_ICER0 (*(volatile uint32 *)0xE000E180UL)
#define NVIC_ICER1 (*(volatile uint32 *)0xE000E184UL)
#define NVIC_ICER2 (*(volatile uint32 *)0xE000E188UL)

void Nvic_EnableIrq(uint8 IrqNum)
{
    if (IrqNum < 32U)
    {
        NVIC_ISER0 = (1UL << IrqNum);
    }
    else if (IrqNum < 64U)
    {
        NVIC_ISER1 = (1UL << (IrqNum - 32U));
    }
    else if (IrqNum < 96U)
    {
        NVIC_ISER2 = (1UL << (IrqNum - 64U));
    }
}

void Nvic_DisableIrq(uint8 IrqNum)
{
    if (IrqNum < 32U)
    {
        NVIC_ICER0 = (1UL << IrqNum);
    }
    else if (IrqNum < 64U)
    {
        NVIC_ICER1 = (1UL << (IrqNum - 32U));
    }
    else if (IrqNum < 96U)
    {
        NVIC_ICER2 = (1UL << (IrqNum - 64U));
    }
}
