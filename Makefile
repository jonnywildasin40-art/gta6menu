ifndef PS5_PAYLOAD_SDK
$(error Set PS5_PAYLOAD_SDK to your ps5-payload-sdk folder)
endif
include $(PS5_PAYLOAD_SDK)/toolchain/prospero.mk

gta6menu.elf: main.c menu_html.h
	$(CC) -Wall -O2 -DPS5_BUILD -o $@ main.c -lSceSystemService -lSceUserService
