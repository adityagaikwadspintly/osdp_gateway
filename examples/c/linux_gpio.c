/**
 * linux_gpio.c — RS485 direction-control GPIO implementation (bcm2835)
 *
 * Adapted from linux_gateway_master_new/source/linux_gpio.c
 */

#include "linux_gpio.h"

void rs485_gpio_init(void)
{
    bcm2835_gpio_fsel(RS485_TX_CNTRL, BCM2835_GPIO_FSEL_OUTP);
    bcm2835_gpio_fsel(RS485_RX_CNTRL, BCM2835_GPIO_FSEL_OUTP);

    /* Default: RX mode — DE=0, /RE=0 */
    bcm2835_gpio_set(RS485_TX_CNTRL);
    bcm2835_gpio_clr(RS485_RX_CNTRL);

    // disable
    // bcm2835_gpio_clr(RS485_TX_CNTRL);
    // bcm2835_gpio_set(RS485_RX_CNTRL);
}

void rs485_tx_enable(void)
{
    // bcm2835_gpio_set(RS485_RX_CNTRL);   /* /RE=1 — disable receiver */
    bcm2835_gpio_set(RS485_TX_CNTRL);   /* DE=1  — enable driver   */
}

void rs485_rx_enable(void)
{  
    bcm2835_gpio_clr(RS485_TX_CNTRL);   /* DE=0  — disable driver   */
    // bcm2835_gpio_clr(RS485_RX_CNTRL);   /* /RE=0 — enable receiver  */
}