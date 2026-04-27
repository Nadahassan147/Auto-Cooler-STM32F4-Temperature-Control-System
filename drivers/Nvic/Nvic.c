
#include "Nvic.h"

typedef struct {
    volatile uint32 NVIC_ISER[8];
    uint32 _reserved[24];
    volatile uint32 NVIC_ICER[8];
} NvicType;

#define NVIC ((NvicType*)0xE000E100)

void Nvic_EnableIrq(NvicIrqNum IrqNum)
{
    NVIC->NVIC_ISER[IrqNum / 32] = (1UL << (IrqNum % 32));
}

void Nvic_DisableIrq(NvicIrqNum IrqNum)
{
    NVIC->NVIC_ICER[IrqNum / 32] = (1UL << (IrqNum % 32));
}