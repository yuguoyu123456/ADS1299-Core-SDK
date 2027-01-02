CC ?= gcc
CFLAGS ?= -std=c11 -O2 -Wall -Wextra -Werror
CPPFLAGS += -I. -I../../../core_driver/ads1299 -I../../../common/data_packet -I../../../transport

CORE_DIR := ../../../core_driver/ads1299
CORE_SOURCES := \
	$(CORE_DIR)/ads1299.c \
	$(CORE_DIR)/ads1299_frame.c \
	$(CORE_DIR)/ads1299_model.c \
	$(CORE_DIR)/ads1299_multi.c

PACKET_SOURCES := ../../../common/data_packet/ads1299_packet.c ../../../transport/ads1299_transport.c

TARGET := build/jetson_orin_ads1299_probe
DEMO_TARGET := build/jetson_orin_ads1299_demo
BOARD_CONFIG_TEST := build/test_board_config
SOURCES := ads1299_linux_port.c probe.c $(CORE_SOURCES)
DEMO_SOURCES := ads1299_linux_port.c ads1299_linux_demo.c $(CORE_SOURCES) $(PACKET_SOURCES)

.PHONY: all clean check test

all: $(TARGET) $(DEMO_TARGET)

$(TARGET): $(SOURCES) ads1299_linux_port.h board_config.h
	@mkdir -p build
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SOURCES) -o $@

$(DEMO_TARGET): $(DEMO_SOURCES) ads1299_linux_port.h board_config.h
	@mkdir -p build
	$(CC) $(CPPFLAGS) $(CFLAGS) $(DEMO_SOURCES) -lm -o $@

$(BOARD_CONFIG_TEST): tests/test_board_config.c board_config.h
	@mkdir -p build
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_board_config.c -o $@

test: $(BOARD_CONFIG_TEST) $(DEMO_TARGET)
	./$(BOARD_CONFIG_TEST)
	./$(DEMO_TARGET) --simulate --mode full --frames 16

check: all test
	@echo "Orin_Nano_NX Linux userspace compile OK: $(TARGET) & $(DEMO_TARGET)"
	@echo "Orin_Nano_NX board configuration contract OK: $(BOARD_CONFIG_TEST)"

clean:
	rm -rf build
