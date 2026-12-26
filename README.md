# Mechatronics on ESP32-C3

**English** · [Română](README.ro.md)

A small offline tutor for the [Waveshare ESP32-C3-LCD-0.71](https://docs.waveshare.com/ESP32-C3-LCD-0.71). The language model runs on the microcontroller and shows its answers on the 160 × 160 round display and in a USB terminal. It comes in two builds, English and Romanian, each with its own trained model.

**64 topics · 128 definitions and examples · 380,832 parameters (English) · 4 MB of flash**

<p align="center">
  <img src="en/docs/home.png" width="160" alt="Tutor home screen">
  <img src="en/docs/pid0.png" width="160" alt="First page of the PID controller answer">
  <img src="en/docs/pid1.png" width="160" alt="Second page of the PID controller answer">
</p>
<p align="center"><em>English previews, rendered on a computer by the application's display code.</em></p>

## Running on the board

<p align="center">
  <img src="en/docs/photo-home.jpg" width="380" alt="Round display showing Mechatronics, Press BOOT or use USB">
  <img src="en/docs/photo-answer.jpg" width="380" alt="Round display showing the first page of the English definition of mechatronics">
</p>
<p align="center"><em>English firmware: the home screen, then the first page of the definition of mechatronics.</em></p>

The photos below show the **Romanian** firmware on the same type of board.

<p align="center">
  <img src="docs/encoder-1.jpg" width="380" alt="Round display showing the first page of the Romanian encoder definition">
  <img src="docs/encoder-2.jpg" width="380" alt="Round display showing the last page of the Romanian encoder definition">
</p>
<p align="center"><em>The answer to “Ce este un encoder?” (What is an encoder?), split across two pages.</em></p>

<p align="center">
  <img src="docs/serial-monitor.jpg" width="770" alt="The board in front of the Arduino Serial Monitor, both showing the answer about sensors">
</p>
<p align="center"><em>“Ce e un senzor?” (What is a sensor?) in Serial Monitor on a Windows PC, with the end of the same answer on the display. “Ozobot DRVKit” is the name Arduino IDE gave the port, not the board used here.</em></p>

## Try it over USB

You need a board with the tutor installed, a USB data cable and a serial terminal.

1. Connect the board and wait for the home screen. Do not hold BOOT while connecting.
2. In [Arduino IDE](https://www.arduino.cc/en/software/), choose the new port under **Tools → Port**. On Linux it is usually `/dev/ttyACM*`, on macOS `/dev/cu.usbmodem*`.
3. Open **Serial Monitor** and select **115200 baud** and **Newline**. In other terminals use 8N1, UTF-8 and no local echo.
4. Send a question and wait for the `>` prompt before sending the next one.

| English firmware | Romanian firmware | Result |
| --- | --- | --- |
| `:topics` | `:teme` | Numbered list of the 64 topics |
| `23` | `23` | Definition of a PID controller |
| `Give me an example of PWM.` | `Dă-mi un exemplu de PWM.` | A numerical duty cycle example |
| `:repeat` | `:repeta` | The last answer again |
| `:help` | `:ajutor` | Available commands |

Without a terminal, press **BOOT** briefly after startup. Each press moves through the definition and the example of a topic, then on to the next topic.

## What the model can do

The [English lessons](en/lessons.txt) and [Romanian lessons](lectii.txt) cover sensors, actuators, control, communication, mechanisms and robotics.

Each model is a Llama-style network trained from scratch, with 3 layers, 4 attention heads, 2 KV heads and a 48-token context. The weight matrices are quantized to 8 bits. The English model has a 792-token vocabulary and was trained on 6,336 phrasings of the 128 answers.

This is a tutor with a fixed set of answers, not a general chatbot. [tutor.c](tutor.c) recognizes the topic and the type of question, the model generates the answer word by word, and the result is checked against the approved text. If it does not match after a second attempt with a standard phrasing, the tutor declines to answer. It does not handle several topics at once, remember a conversation or solve arbitrary exercises.

## Results

| Check | English | Romanian |
| --- | --- | --- |
| Training phrasings answered exactly, on a Mac | 6,336 / 6,336 | 6,399 / 6,399 |
| Two sets of rephrased questions, on a Mac | 128 / 128 and 128 / 128 | 128 / 128 and 128 / 128 |
| Firmware size | 731,680 bytes | 754,304 bytes |
| Answers checked over USB on the board | 128 / 128 exact | First 67 of 128 exact, then the USB connection dropped |
| Median response time on the board | 1.85 s | 1.89 s |

The rephrased questions cover the same topics and answers as the training data, so they do not measure knowledge of new subjects. Response times include the USB transfer and a 0.5 s pause while the question is shown. The USB check compares text only. On the English firmware, the BOOT button was checked by hand: three presses showed a definition, its example and the next topic on the display. The [verification report](docs/verificare.md) for the Romanian firmware is in Romanian.

## Build

The build has been tested on macOS with Apple Silicon. The script also has settings for Intel Macs and for Linux on x86-64 and ARM64. You need Git, Bash, a C compiler, curl, tar, unzip, shasum and [uv](https://docs.astral.sh/uv/). Use a path without spaces and allow about 2 GB for the tools.

```sh
git clone https://github.com/sergiudanstan/llama2mcu-esp32c3.git
cd llama2mcu-esp32c3
./build.sh --english
```

The English firmware goes to `en/build/`. Without `--english`, the script builds the Romanian firmware in `build/`. Both use the trained models included in the repository, run the local tests and leave the board untouched.

To try the English tutor without a board:

```sh
./build.sh --english --host-only
cd en
./build/tutor "What is an encoder?"
```

On a Mac you can also open `en/Mechatronics.command`.

## Install on a board

**This replaces the bootloader, partition table and application.** Use only a 4 MB ESP32-C3 board with a compatible pinout, with Secure Boot and Flash Encryption disabled. Set `PORT` to your own port, then back up the original flash and check the copy.

```sh
PORT=/dev/ttyACM0
esp() { uvx --python 3.12 esptool@5.7.0 --chip esp32c3 --port "$PORT" --baud 921600 "$@"; }
esp flash-id
esp get-security-info
mkdir -p backup
esp read-flash 0 0x400000 backup/original.bin
esp verify-flash 0 backup/original.bin
```

Continue only if the backup is verified and the board matches.

```sh
esp write-flash 0x0 en/build/bootloader.bin 0x8000 en/build/partitions.bin 0x10000 en/build/mechatronics.bin
esp verify-flash 0x0 en/build/bootloader.bin 0x8000 en/build/partitions.bin 0x10000 en/build/mechatronics.bin
uv run --no-project --with pyserial==3.5 python console.py --english "$PORT"
```

To test the installed firmware, close the terminal and run the checker. Add `--all` to go through all 128 answers.

```sh
uv run --no-project --with pyserial==3.5 python check_board.py --english "$PORT"
```

## Training

[corpus.py](corpus.py) builds the vocabulary and training pairs from the lessons. [train.py](train.py) trains the model on Apple Silicon with MLX 0.32.5 and NumPy 2.5.5. To retrain the English model, run `python3 ../train.py` from `en/` in a separate copy of the project, because it overwrites the included model. Then rebuild and repeat the tests.

## Credits

The compiler and runtime come from [llama2mcu](https://github.com/OmarAzizi/llama2mcu/tree/86669b99692ad43fcf996edd4e6191b8629c9e10). See the [original project's notices](https://github.com/OmarAzizi/llama2mcu/blob/86669b99692ad43fcf996edd4e6191b8629c9e10/THIRD_PARTY_NOTICES.md). The build uses Espressif GCC 14.2.0 and the ESP-IDF 5.5.4 libraries from Arduino-ESP32 3.3.8. The glyphs come from [DejaVu Sans](LICENSE_DEJAVU).
