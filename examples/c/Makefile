#
#  Copyright (c) 2024-2026 Siddharth Chandrasekaran <sidcha.dev@gmail.com>
#
#  SPDX-License-Identifier: Apache-2.0
#

ROOT_DIR ?= ../..
BUILD_DIR ?= $(ROOT_DIR)/build

all:
	gcc -I$(ROOT_DIR)/include -I. cp_app.c uart_drv.c logging.c linux_gpio.c -o cp_sample -L$(BUILD_DIR)/lib -losdp -lbcm2835
	gcc -I$(ROOT_DIR)/include pd_app.c uart_drv.c logging.c -o pd_sample -L$(BUILD_DIR)/lib -losdp
