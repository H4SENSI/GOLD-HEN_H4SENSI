PS4_HOST ?= ps4
PS4_PORT ?= 9021

ifndef PS4_PAYLOAD_SDK
$(error PS4_PAYLOAD_SDK is undefined)
endif

include $(PS4_PAYLOAD_SDK)/toolchain/orbis.mk

PAYLOAD := h4sensi_fan_health.elf
SRCS := main.c

CFLAGS := -Wall -Wextra -Werror -std=c11 -O1 -g

.PHONY: all clean

all: $(PAYLOAD)

$(PAYLOAD): $(SRCS)
	$(CC) $(CFLAGS) $^ -o $@

clean:
	rm -f $(PAYLOAD) *.o
