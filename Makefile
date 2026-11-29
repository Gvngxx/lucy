CMAKE ?= cmake
BUILD_DIR ?= .build
JOBS ?= 2
BUILD_TYPE := Release
ifneq ($(filter debug nocolor,$(MAKECMDGOALS)),)
	BUILD_TYPE := Debug
endif

.PHONY: all debug nocolor release web clean clean_deps update configure

all release debug nocolor: configure
	$(CMAKE) --build $(BUILD_DIR) --parallel $(JOBS)

configure:
	$(CMAKE) -S . -B $(BUILD_DIR) -DCMAKE_BUILD_TYPE=$(BUILD_TYPE)

web: all
	./scripts/run-game-novnc.sh

clean:
	$(CMAKE) -E rm -rf $(BUILD_DIR)
	$(CMAKE) -E rm -f bin/Game bin/libEngine.so

clean_deps:
	$(CMAKE) --build $(BUILD_DIR) --target clean

update:
	git pull && git submodule update --init --recursive
