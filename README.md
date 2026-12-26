# TinyStories on the ESP32-C3

Generate short English stories on a [Waveshare ESP32-C3-LCD-0.71](https://docs.waveshare.com/ESP32-C3-LCD-0.71). This port of [llama2mcu](https://github.com/OmarAzizi/llama2mcu) runs a **2.8 million parameter model** on the board. It streams words to the round LCD and a USB serial terminal. Inference runs offline with 4 MB of flash and no external RAM.

<p align="center">
  <img src="docs/hardware.jpg" width="370" alt="Physical ESP32-C3 round LCD showing the last five lines of the benchmark story">
</p>
<p align="center"><em>Hardware test. The photo was cropped and rotated. The last five lines match the USB display report.</em></p>

## Try it on a flashed board

Power the board and wait for the book icon. Briefly press and release **BOOT** while idle to start a story. Keep BOOT released when connecting power.

For your own opening, connect a USB data cable and open a serial terminal at **115200 baud, 8N1**, local echo off and Newline enabled. In Arduino IDE, select **Tools → Port** and open Serial Monitor. Look for a new COM port on Windows, `/dev/ttyACM*` on Linux or `/dev/cu.usbmodem*` on macOS.

Send `A little robot found a red ball` and wait a few seconds. The LCD scrolls the last five lines while the terminal retains the whole story.

| Input | Result |
| --- | --- |
| Enter on an empty line | Start with “Once upon a time” |
| Short English opening, then Enter | Continue that opening |
| Esc | Interrupt generation in a terminal that sends Escape |
| `:help` | Show controls |
| `:screen` | Print current LCD lines and frame count when idle |
| `:test` | Run the fixed 32-token benchmark |

<p align="center">
  <img src="docs/home.png" alt="Home screen" width="160">
  <img src="docs/live.png" alt="Story in progress" width="160">
  <img src="docs/page.png" alt="End of benchmark" width="160">
</p>
<p align="center"><em>Software previews rendered by the same C layout code as the LCD.</em></p>

## Hardware results

One ESP32-C3 revision 0.4 generated **32 tokens in 17.345 seconds (1.84 tokens/s)** with the LCD active. The timing excludes prompt processing. The board reported 92,784 bytes of free heap. All 32 greedy token IDs and their decoded text matched a host build of the same generated C.

> Once upon a time, there was a little girl named Lily. She loved to play outside in the sunshine. One day, she went to the park with her mommy.

The model uses 4-bit weights in flash, an int8 KV cache and a 128-token context including the prompt. It can repeat phrases or stop mid-sentence. The fixed test checks one opening. The physical button and a second computer were not tested.

| GC9D01 LCD signal | MOSI | SCLK | CS | DC | RST |
| --- | --- | --- | --- | --- | --- |
| ESP32-C3 GPIO | 7 | 6 | 5 | 4 | 8 |

The panel uses 160 × 160 pixels and 20 MHz SPI. GPIO9 reads BOOT. The renderer sends 16-row strips, using 5,120 bytes for pixel data.

## Build from source

Tested on Apple Silicon macOS. Download selections also cover Intel macOS and x86-64 or ARM64 Linux. The build needs a C compiler, Bash, Git, curl, tar, unzip, shasum and [uv](https://docs.astral.sh/uv/). Allow about 2 GB of free space. Use a directory without spaces.

```sh
git clone https://github.com/sergiudanstan/llama2mcu-esp32c3.git
cd llama2mcu-esp32c3
./build.sh
shasum -a 256 -c build/SHA256SUMS
```

The first build downloads pinned dependencies into `.deps/`, checks their SHA-256 digests and generates the model locally. It builds a host reference, runs the layout test and produces the three flash images. Building does not access a board.

## Back up and flash

**Flashing replaces the bootloader, partition table and app.** The layout uses one 2.5 MiB factory app partition. Existing OTA layouts will change. Use these commands only on the 4 MB C3 target. Close serial monitors and set `PORT` to your device.

```sh
PORT=/dev/ttyACM0
esp() { uvx --python 3.12 esptool@5.7.0 --chip esp32c3 --port "$PORT" --baud 921600 "$@"; }
esp flash-id
esp get-security-info
```

Check the chip and flash size. These instructions assume secure boot and flash encryption are disabled. Keep the backup private and use a new file name for each device.

```sh
mkdir -p backup
esp read-flash 0 0x400000 backup/original.bin
esp verify-flash 0 backup/original.bin
```

Once the backup verifies, write and check all three images.

```sh
esp write-flash 0x0 build/bootloader.bin 0x8000 build/partitions.bin 0x10000 build/story.bin
esp verify-flash 0x0 build/bootloader.bin 0x8000 build/partitions.bin 0x10000 build/story.bin
```

## Verify and interact

Run these checks in order on the same board. The first requires the host reference built above. The second checks the exact five displayed lines reported over USB. Look at the LCD to confirm the physical pixels.

```sh
uv run --no-project --with pyserial==3.5 python check.py "$PORT"
uv run --no-project --with pyserial==3.5 python check_screen.py "$PORT"
```

For a live macOS or Linux terminal, run the following and press Ctrl+C to exit.

```sh
uv run --no-project --with pyserial==3.5 python console.py "$PORT"
```

## Project files and credits

- [story.c](story.c) handles inference, sampling and serial input. [display.c](display.c) drives the LCD and wraps the text.
- [tools/fetch.sh](tools/fetch.sh) fetches [Omar Azizi's llama2mcu](https://github.com/OmarAzizi/llama2mcu/tree/86669b99692ad43fcf996edd4e6191b8629c9e10) compiler, runtime, TinyStories checkpoint and tokenizer. See the [upstream third-party notices](https://github.com/OmarAzizi/llama2mcu/blob/86669b99692ad43fcf996edd4e6191b8629c9e10/THIRD_PARTY_NOTICES.md). These dependencies and built firmware are excluded from this repository.
- The build uses Espressif GCC 14.2.0 and ESP-IDF 5.5.4 libraries from Arduino-ESP32 3.3.8.
- Printable ASCII glyphs come from [DejaVu Sans](LICENSE_DEJAVU). To regenerate them with Pillow, run `python tools/font.py /path/to/ttf > font.h` with the directory containing DejaVuSans.ttf.
