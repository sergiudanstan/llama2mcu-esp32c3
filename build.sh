#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
root=$PWD
app=mecatronica
host=''
srcdir=''
for arg in "$@"; do
    case "$arg" in
      --english) app=mechatronics; srcdir=../ ;;
      --host-only) host=--host-only ;;
      *) echo "Usage: ./build.sh [--english] [--host-only]" >&2; exit 1 ;;
    esac
done
./tools/fetch.sh "$host"
if [[ $app == mechatronics ]]; then cd en; fi
mkdir -p build evidence
shasum -a 256 -c model/SHA256SUMS
sdk="$root/.deps/esp32c3-libs"
cc="$root/.deps/riscv32-esp-elf/bin/riscv32-esp-elf-gcc"
esp=(uvx --python 3.12 esptool@5.7.0 --chip esp32c3)
py=(uv run --no-project --python 3.11 --with numpy==2.4.6 python)
"${py[@]}" "${srcdir}corpus.py"
PYTHONPATH="$root/.deps/upstream" "${py[@]}" -m compiler --model "model/$app.bin" \
    --tokenizer model/words.bin --out build/model \
    --ctx 48 --kernel plain --weight-bits 8 --kv f32 --ram-weights-kb 0 | tee evidence/model.txt
common=("-I$root/.deps/upstream/runtime" -Ibuild/model -Imodel -DLLAMA_CTX=48 -DLLAMA_FASTEXP=1 -ffp-contract=off -O3)
if [[ $app == mechatronics ]]; then common+=(-DTUTOR_EN); fi
src=("${srcdir}board.c" "${srcdir}tutor.c" "${srcdir}display.c" build/model/{forward,vocab,weights}.c)
"${CC:-cc}" -std=gnu17 -Wall "${common[@]}" "${srcdir}preview.c" -o build/preview
cut -f2 model/test.tsv | build/preview
"${CC:-cc}" -std=gnu17 "${common[@]}" "${srcdir}tutor.c" build/model/{forward,weights,vocab}.c -o build/tutor -lm
"${py[@]}" "${srcdir}test.py" | tee evidence/test.txt
"${py[@]}" "${srcdir}probe.py" | tee evidence/probe.txt
if [[ $host == --host-only ]]; then exit 0; fi
"$cc" --version | head -1
for f in "${src[@]}"; do
    "$cc" @"$sdk/flags/c_flags" @"$sdk/flags/defines" -iprefix "$sdk/include/" @"$sdk/flags/includes" \
      -I"$sdk/dio_qspi/include" "${common[@]}" -g0 -Wall -c "$f" -o "build/$(basename "$f" .c).o"
done
sed 's/-u _Z5setupv -u _Z4loopv //;s/-Wl,--wrap=log_printf //' "$sdk/flags/ld_flags" > build/ld_flags
"$cc" @build/ld_flags @"$sdk/flags/ld_scripts" -L"$sdk/lib" -L"$sdk/ld" -L"$sdk/dio_qspi" \
    -Wl,-Map=build/${app}.map -Wl,--start-group build/{board,tutor,display,forward,vocab,weights}.o \
    @"$sdk/flags/ld_libs" -Wl,--end-group -o build/${app}.elf
"${cc%gcc}size" -A build/${app}.elf | tee evidence/sections.txt
uv run --no-project --python 3.12 python "$root/.deps/gen_esp32part.py" --flash-size 4MB "$root/partitions.csv" build/partitions.bin
"${esp[@]}" elf2image --flash-mode dio --flash-freq 80m --flash-size 4MB -o build/bootloader.bin "$sdk/bin/bootloader_dio_80m.elf"
"${esp[@]}" elf2image --flash-mode dio --flash-freq 80m --flash-size 4MB -o build/${app}.bin build/${app}.elf
test "$(wc -c < build/bootloader.bin)" -le $((0x8000))
test "$(wc -c < build/${app}.bin)" -le $((0x280000))
shasum -a 256 build/{bootloader,partitions,${app}}.bin > build/SHA256SUMS
cat build/SHA256SUMS
"${esp[@]}" image-info build/${app}.bin >evidence/image.log
test "$(grep -c '(valid)' evidence/image.log)" -eq 2
shasum -c -a 256 build/SHA256SUMS
