# Release helper for CardPilot.
#
# Each edition has an app-only image for M5Launcher and a full image for 0x0.
#
# Requires PlatformIO (the pio CLI, or the default ~/.platformio install).

PROJECT     := CardPilot
ENV         := cardputer-adv
PLATFORMIO_BUILD_DIR ?= .pio/build
RELEASE_DIR := release

PIO       ?= $(shell command -v pio 2>/dev/null || echo $(HOME)/.platformio/penv/bin/pio)
ESPTOOL   ?= $(shell command -v esptool 2>/dev/null || echo $(HOME)/.platformio/penv/bin/esptool)
PLATFORMIO_CORE_DIR ?= $(HOME)/.platformio
BOOT_APP0 := $(PLATFORMIO_CORE_DIR)/packages/framework-arduinoespressif32/tools/partitions/boot_app0.bin

.PHONY: all build release test flash clean help

all: release

# pio owns incremental builds; delegate unconditionally.
build:
	@test -x "$(PIO)" || { \
		echo "error: pio not found - install PlatformIO first"; \
		exit 1; }
	"$(PIO)" run -e $(ENV)

define package
	"$(ESPTOOL)" --chip esp32s3 merge-bin -o "$(RELEASE_DIR)/$(PROJECT)-$(1)-full.bin" \
		0x0     "$(PLATFORMIO_BUILD_DIR)/$(2)/bootloader.bin" \
		0x8000  "$(PLATFORMIO_BUILD_DIR)/$(2)/partitions.bin" \
		0xe000  "$(BOOT_APP0)" \
		0x10000 "$(PLATFORMIO_BUILD_DIR)/$(2)/firmware.bin"
	cp "$(PLATFORMIO_BUILD_DIR)/$(2)/firmware.bin" "$(RELEASE_DIR)/$(PROJECT)-$(1)-app.bin"
endef

# CI supplies the release tag. Local packages identify their source revision.
REVISION := $(shell git rev-parse --short=7 HEAD 2>/dev/null)
ifneq ($(REVISION),)
release: export PLATFORMIO_BUILD_SRC_FLAGS ?= -DCARDPUTER_VERSION=dev-$(REVISION)
endif

release: build
	"$(PIO)" run -e $(ENV)-standard
	mkdir -p "$(RELEASE_DIR)"
	$(call package,curated,$(ENV))
	$(call package,standard,$(ENV)-standard)
	cp LICENSE "$(RELEASE_DIR)/LICENSE"

test:
	"$(PIO)" test -e native

flash: build
	$(PIO) run -e $(ENV) -t upload

clean:
	$(PIO) run -t clean
	rm -rf $(RELEASE_DIR)

help:
	@echo "make release  - build + produce full and app-only bins in $(RELEASE_DIR)/"
	@echo "make test     - run the native unit tests"
	@echo "make flash    - build + upload over USB"
	@echo "make clean    - clean the PlatformIO build + remove $(RELEASE_DIR)/"
