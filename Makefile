BR_DIR = buildroot-2026.11
HOST_BIN = $(BR_DIR)/output/host/bin
SYSROOT = $(BR_DIR)/output/host/aarch64-buildroot-linux-gnu/sysroot
CC = $(HOST_BIN)/aarch64-buildroot-linux-gnu-gcc
SCANNER = $(HOST_BIN)/wayland-scanner
XDG_XML = $(SYSROOT)/usr/share/wayland-protocols/stable/xdg-shell/xdg-shell.xml

CFLAGS = -Wall -O2 --sysroot=$(SYSROOT) -Isrc
LDFLAGS = --sysroot=$(SYSROOT) -lwayland-client -lwayland-cursor


all: overlay/usr/bin/mobil_ui

src/xdg-shell-client-protocol.h:
	$(SCANNER) client-header $(XDG_XML) $@

src/xdg-shell-protocol.c:
	$(SCANNER) private-code $(XDG_XML) $@

overlay/usr/bin/mobil_ui: src/mobil_ui.c src/xdg-shell-client-protocol.h src/xdg-shell-protocol.c
	$(CC) $(CFLAGS) src/mobil_ui.c src/xdg-shell-protocol.c -o $@ $(LDFLAGS)

run: all
	nice -n 19 $(MAKE) -C $(BR_DIR)
	./run.sh

.PHONY: all run





release: $(BIN)
	./make_release.sh
