#include <device.h>
#include "mbx_isr.h"

#include "csk6_cm33/include/venus_ap.h"
#include "zephyr/irq.h"

extern void Interrupt21_Handler(void);

static void csk_mbx_isr(const struct device *dev)
{
	Interrupt21_Handler();
}

void install_mbx_isr(void)
{
	irq_disable(IRQ_CMN_MAILBOX_VECTOR);
	IRQ_CONNECT(IRQ_CMN_MAILBOX_VECTOR, 2, csk_mbx_isr, NULL, 0);

}
