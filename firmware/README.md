# Viscometer firmware
Layers: drivers -> core (pure math) -> app (state machine) -> ui.
Rules: no delay() in main flow; all constants in config.h; types.h changes need lead review.
Run PC tests:  pio test -e native
Build ESP32:   pio run -e esp32
