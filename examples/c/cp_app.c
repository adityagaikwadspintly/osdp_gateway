/*
 * Copyright (c) 2019-2024 Siddharth Chandrasekaran <sidcha.dev@gmail.com>
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <stdio.h>
#include <osdp.h>
#include <stdint.h>
#include <unistd.h>
#include <bcm2835.h>
#include <string.h>
#include "uart_drv.h"
#include "linux_gpio.h"
#include "/home/pi/linux_legacy_files/linux_message_queues.h"

uart_drv_t uart_drv;

/**
 * This method overrides the one provided by libosdp. It should return
 * a millisecond reference point from some tick source.
 */
// int64_t osdp_millis_now()
// {
// 	return 0;
// }
/* Maximum number of Peripheral Devices (PDs) this CP manages. */
#define OSDP_MAX_PDS	6
#define UART_PORT		"ttyACM0"

#define DCS_LOG_QUEUE_ID      (key_t)0x0244
#define DCS_LOG_PAYLOAD_SKIP  1
#define DCS_LOG_TOTAL_LEN     (DCS_LOG_PAYLOAD_SKIP + sizeof(osdp_dcs_log_test_msg_v1_t))  // = 8

static int dcs_log_queue_id = -1;

#define ARG_UNUSED(x) (void)(x)

static osdp_pd_info_t pd_info[OSDP_MAX_PDS];

void delay_ms(int msec)
{
	usleep(msec*1000);
}

// const uint8_t scbk[16] = { 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F, 0x10 };

#define LOG_HEX(tag, data, len)                                \
    do {                                                       \
        printf("%s ", tag);                                    \
        for (int i = 0; i < (len); i++) {                   \
            printf("%02X", ((const unsigned char*)(data))[i]); \
        }                                                      \
        printf("\n");                                          \
    } while (0)

int sample_cp_send_func(void *data, uint8_t *buf, int len)
{
	(void)(data);
	(void)(buf);
	(void)(len);

	int ret;

	// TODO (user): send buf of len bytes, over the UART channel.
	rs485_tx_enable();
	ret = uart_drv_send(&uart_drv, buf, len);
	rs485_rx_enable();
	
	LOG_HEX("TX_PKT:", buf, len);

	return len;
}

int sample_cp_recv_func(void *data, uint8_t *buf, int len)
{
	(void)(data);
	(void)(buf);
	(void)(len);

	int ret;
	uint32_t recv_len = 0;

	// TODO (user): read from UART channel into buf, for upto len bytes.
	ret = uart_drv_receive(&uart_drv, buf, len, &recv_len);

	LOG_HEX("RX_PKT:", buf, recv_len);

	return recv_len;
}

static struct osdp_channel cp_channel = {
    .data = NULL,
    .send = sample_cp_send_func,
    .recv = sample_cp_recv_func,
};

static void init_pd_info(void)
{
    for (int i = 0; i < OSDP_MAX_PDS; i++) {
        pd_info[i].address      = i+1;
        pd_info[i].baud_rate    = 9600;
        pd_info[i].flags        = OSDP_FLAG_ENABLE_NOTIFICATION;
        // pd_info[i].channel.send = sample_cp_send_func;
        // pd_info[i].channel.recv = sample_cp_recv_func;
        // pd_info[i].scbk         = scbk;
    }
}

typedef struct __attribute__((packed)) {
    uint8_t  pd_address;
    uint16_t seq_id;
    uint32_t epoch_time;
} osdp_dcs_log_test_msg_v1_t;

typedef struct __attribute__((packed)) {
    long int                    msg_type;
    osdp_dcs_log_test_msg_v1_t payload;
} dcs_log_queue_msg_t;

static void write_dcs_log_csv(uint8_t pd_address, uint16_t seq_id, uint32_t epoch_time, const char *status)
{
    FILE *f = fopen("/home/pi/osdp_dcs_log.csv", "a");
    if (!f) {
        printf("Failed to open dcs log csv\n");
        return;
    }

    fseek(f, 0, SEEK_END);
    if (ftell(f) == 0) {
        fprintf(f, "pd_address,seq_id,epoch_time,status\n");
    }

    fprintf(f, "%d,%u,%u,%s\n", pd_address, seq_id, epoch_time, status);
    fclose(f);
}

int event_callback(void *arg, int pd, struct osdp_event *ev)
{
	ARG_UNUSED(arg);
	ARG_UNUSED(pd);
	ARG_UNUSED(ev);

	// printf("CP: event: %d\n", ev->type);
	switch(ev->type)
	{
		case OSDP_EVENT_CARDREAD:
		{
			printf("EVENT_CARDREAD\n");
			printf("reader_no : %d\n", ev->cardread.reader_no);
			printf("format    : %d\n", ev->cardread.format);
			printf("direction : %d\n", ev->cardread.direction);
			printf("length    : %d\n", ev->cardread.length);
			LOG_HEX("data      : ", ev->cardread.data, ev->cardread.length);
		}
		break;

		case OSDP_EVENT_KEYPRESS:
		{
			printf("EVENT_KEYPRESS\n");
			printf("reader_no : %d\n", ev->keypress.reader_no);
			printf("length    : %d\n", ev->keypress.length);
			LOG_HEX("data      : ", ev->keypress.data, ev->keypress.length);
		}
		break;

		case OSDP_EVENT_MFGREP:
		{
		    printf("EVENT_MFGREP\n");
		    printf("vendor_code : %u\n", ev->mfgrep.vendor_code);
		    printf("length      : %d\n", ev->mfgrep.length);
		    LOG_HEX("data        : ", ev->mfgrep.data, ev->mfgrep.length);
		
		    if (ev->mfgrep.length == (int)DCS_LOG_TOTAL_LEN) {
		        osdp_dcs_log_test_msg_v1_t msg;
		        memcpy(&msg, ev->mfgrep.data + DCS_LOG_PAYLOAD_SKIP, sizeof(msg));
		        msg.pd_address = (uint8_t)pd_info[pd].address;
		        printf("seq_id      : %u\n", msg.seq_id);
		        printf("epoch_time  : %u\n", msg.epoch_time);
		        printf("pd_address  : %d\n", msg.pd_address);
			
		        dcs_log_queue_msg_t q_msg;
		        q_msg.msg_type = 1;
		        q_msg.payload  = msg;
		        int qret = write_msg_queue(dcs_log_queue_id, &q_msg, sizeof(dcs_log_queue_msg_t) - sizeof(long int));
		        if (qret != 0) {
		            printf("write_msg_queue failed\n");
		        }
		        write_dcs_log_csv(msg.pd_address, msg.seq_id, msg.epoch_time, qret == 0 ? "OK" : "FAILED");
		    }
		}
		break;

		case OSDP_EVENT_STATUS:
		{
			printf("EVENT_STATUS\n");
			printf("type       : %d\n", ev->status.type);
			printf("nr_entries : %d\n", ev->status.nr_entries);
			printf("mask       : %d\n", ev->status.report[0]);
		}
		break;

		case OSDP_EVENT_NOTIFICATION:
		{
			printf("EVENT_NOTIFICATION\n");
			printf("type : %d\n", ev->notif.type);
			printf("arg0 : %d\n", ev->notif.arg0);
			printf("arg1 : %d\n", ev->notif.arg1);
		}
		break;

		default:
		{
			printf("CP: Unknown event type: %d\n", ev->type);
			return -1;
		}
	}
	
	return 0;
}

int main()
{
	int ret;
	osdp_t *ctx;
	uart_drv.p_PortName = UART_PORT;

	osdp_logger_init("osdp::cp", OSDP_LOG_INFO, NULL);
	if (!bcm2835_init()) {
    	printf("bcm2835_init failed\n");
    	return -1;
	}

	rs485_gpio_init();

	// printf("Toggling TX_CNTRL (BCM25/phy22)\n");
	// bcm2835_gpio_set(RPI_BPLUS_GPIO_J8_22);
	// bcm2835_delay(10000);
	// bcm2835_gpio_clr(RPI_BPLUS_GPIO_J8_22);

	// printf("Toggling RX_CNTRL (BCM17/phy11)\n");
	// bcm2835_gpio_set(RPI_BPLUS_GPIO_J8_11);
	// bcm2835_delay(10000);
	// bcm2835_gpio_clr(RPI_BPLUS_GPIO_J8_11);

	ret = uart_drv_open(&uart_drv);
	if(ret != 0){
		printf("Failed to open port ret: %d", ret);
		return -1;
	}

	dcs_log_queue_id = init_msg_queue(DCS_LOG_QUEUE_ID, 64);
    if (dcs_log_queue_id < 0) {
        printf("Failed to init DCS log queue\n");
        return -1;
    }

	init_pd_info();

	ctx = osdp_cp_setup(&cp_channel, OSDP_MAX_PDS, pd_info);
	if (ctx == NULL) {
		printf("cp init failed!\n");
		return -1;
	}

	osdp_cp_set_event_callback(ctx, event_callback, NULL);

	while (1) {
		// your application code.
		// printf("cp init failed!\n");

		osdp_cp_refresh(ctx);
		delay_ms(200);
	}
	return 0;
}
