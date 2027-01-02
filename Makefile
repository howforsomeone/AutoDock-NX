NX := $(DEVKITPRO)/libnx
FLAGS := -O2 -Wall -Wextra -march=armv8-a+crc+crypto -mtune=cortex-a57 -mtp=soft -fPIE -ffunction-sections -fdata-sections -D__SWITCH__ -isystem $(NX)/include
.PHONY: all test
all: test overlay
	mkdir -p build/exefs
	$(DEVKITPRO)/devkitA64/bin/aarch64-none-elf-gcc $(FLAGS) -specs=$(NX)/switch.specs source/main.c -L$(NX)/lib -lnx -o build/module.elf
	elf2nso build/module.elf build/exefs/main
	npdmtool module.json build/exefs/main.npdm
	build_pfs0 build/exefs build/exefs.nsp
	python3 package.py
test:
	mkdir -p build
	cc -Wall -Wextra -Werror -std=c11 tests/check.c -o build/check
	build/check
	cc -Wall -Wextra -Werror -std=c11 tests/lifecycle.c -o build/lifecycle
	build/lifecycle
	cc -Wall -Wextra -Werror -std=c11 tests/edges.c -o build/edges
	build/edges
	cc -Wall -Wextra -Werror -std=c11 tests/poll.c -o build/poll
	build/poll
	cc -Wall -Wextra -Werror -std=c11 tests/receiver.c -o build/receiver
	build/receiver
	cc -Wall -Wextra -Werror -std=c11 -O2 tests/timing.c -o build/timing
	build/timing
	cc -Wall -Wextra -Werror -std=c11 -O2 tests/stream.c -o build/stream
	build/stream
	g++ -std=c++17 -Wall -Wextra -Werror tests/recovery.cpp -o build/recovery
	build/recovery
	g++ -std=c++17 -Wall -Wextra -Werror tests/read_errors.cpp -o build/read_errors
	build/read_errors
	g++ -std=c++17 tests/toggles.cpp -o build/toggle
	build/toggle
	g++ -std=c++17 tests/panel.cpp -o build/panel
	build/panel

.PHONY: overlay
overlay:
	mkdir -p build
	aarch64-none-elf-gcc $(FLAGS) -c overlay/probe.c -o build/probe.o
	aarch64-none-elf-g++ $(FLAGS) -std=gnu++20 -fno-exceptions -specs=$(NX)/switch.specs overlay/main.cpp build/probe.o -L$(NX)/lib -lnx -o build/overlay.elf
	nacptool --create "AutoDock NX" "AutoDock NX" 0.5.10 build/overlay.nacp
	elf2nro build/overlay.elf build/AutoDock-NX.ovl --nacp=build/overlay.nacp
