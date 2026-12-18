# Dual-door sequence

An eight-state controller for a miniature two-door model. An ultrasonic entry sensor and an active-low exit sensor trigger separate servos, with two buttons for bench tests.

![Host simulation of Dual-door sequence](docs/images/preview.png)

## Hardware

Entry trigger and echo on D2/D3, exit sensor D4, indicators D6/D7, buzzer D8, servos D9/D10 and test buttons D11/D12.

The native test runs a synthetic passage and checks that the two commanded open intervals never overlap. A command is not confirmation of the physical door position. This is a tabletop model only, unsuitable for access control or occupied spaces.

## Build and check

PlatformIO builds the Uno firmware. The C++17 host test runs the same source with local hardware stubs. Python 3 renders its output as a standalone SVG.

```sh
pio run -e uno
g++ -std=c++17 -Wall -Wextra -Itests tests/run.cpp -o /tmp/arduino-dual-door-demo
/tmp/arduino-dual-door-demo
python3 tests/render.py /tmp/arduino-dual-door-demo > /tmp/arduino-dual-door-demo.svg
```

The preview uses simulated inputs and a desktop font. It is not a photograph or a hardware acceptance test.

## License

MIT · Guelord Mwenderwa
