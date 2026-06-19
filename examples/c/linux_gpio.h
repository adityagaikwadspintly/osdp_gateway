/**
 * linux_gpio.h — RS485 direction-control GPIO for Spintly OSDP gateway
 *
 * Uses bcm2835 library for direct register writes (~100ns per toggle),
 * replacing sysfs GPIO (~1-5ms per toggle) and solving the RS485 receiver
 * enable timing problem.
 *
 * Hardware mapping (from schematic):
 *   RS485_TX_CNTRL  → J2 pin 22 → BCM GPIO 25 → DE   (active HIGH)
 *   RS485_RX_CNTRL  → J2 pin 11 → BCM GPIO 17 → /RE  (active LOW)
 *
 * bcm2835 requires root (accesses /dev/mem).
 * Install: wget http://www.airspayce.com/mikem/bcm2835/bcm2835-1.68.tar.gz
 *          tar xvfz bcm2835-1.68.tar.gz && cd bcm2835-1.68 && ./configure && make && sudo make install
 */

#ifndef _LINUX_GPIO_H
#define _LINUX_GPIO_H

#include <bcm2835.h>

/* RS485 direction-control pins (BCM GPIO numbers, matching RPI_BPLUS_GPIO_J8_xx) */
#define RS485_TX_CNTRL  RPI_BPLUS_GPIO_J8_22   /* GPIO 25 — DE,  active HIGH */
#define RS485_RX_CNTRL  RPI_BPLUS_GPIO_J8_11   /* GPIO 17 — /RE, active LOW  */

/**
 * rs485_gpio_init() — configure DE and /RE pins as outputs, default to RX mode.
 * Must be called after bcm2835_init().
 */
void rs485_gpio_init(void);

/**
 * rs485_tx_enable() — switch bus to transmit mode.
 *   DE=1 (enable driver), /RE=1 (disable receiver).
 * Call immediately before uart_drv_send().
 */
void rs485_tx_enable(void);

/**
 * rs485_rx_enable() — switch bus back to receive mode.
 *   /RE=0 first (enable receiver), then DE=0 (disable driver).
 * Call immediately after uart_drv_send() returns (after tcdrain).
 */
void rs485_rx_enable(void);

#endif /* _LINUX_GPIO_H */