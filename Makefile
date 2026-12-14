SKETCH := arduino_mega_mqtt_led
PROFILE := mega
BAUD := 115200

.PHONY: compile upload monitor test clean

compile:
	@if [ ! -f "$(SKETCH)/config.h" ]; then \
		echo "Error: $(SKETCH)/config.h not found."; \
		echo "Copy $(SKETCH)/config_example.h to $(SKETCH)/config.h and fill in your settings."; \
		exit 1; \
	fi
	arduino-cli compile --warnings all --profile $(PROFILE) $(SKETCH)

upload:
	@if [ ! -f "$(SKETCH)/config.h" ]; then \
		echo "Error: $(SKETCH)/config.h not found."; \
		echo "Copy $(SKETCH)/config_example.h to $(SKETCH)/config.h and fill in your settings."; \
		exit 1; \
	fi
	@if [ -z "$(PORT)" ]; then \
		echo "Error: PORT is required. Run 'arduino-cli board list' to find it."; \
		echo "Example: make upload PORT=/dev/cu.usbmodemXXXX"; \
		exit 1; \
	fi
	arduino-cli upload --profile $(PROFILE) -p $(PORT) $(SKETCH)

monitor:
	@if [ -z "$(PORT)" ]; then \
		echo "Error: PORT is required. Run 'arduino-cli board list' to find it."; \
		echo "Example: make monitor PORT=/dev/cu.usbmodemXXXX"; \
		exit 1; \
	fi
	arduino-cli monitor -p $(PORT) -c baudrate=$(BAUD)

test:
	./scripts/test-host.sh

clean:
	rm -rf build $(SKETCH)/build
