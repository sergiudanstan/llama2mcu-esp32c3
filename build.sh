#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
case "${1:-}" in
  ""|--host-only) ;;
  *) echo "Usage: ./build.sh [--host-only]" >&2; exit 1 ;;
esac
./tools/fetch.sh "${1:-}"
mkdir -p build evidence
shasum -a 256 -c model/SHA256SUMS
sdk="$PWD/.deps/esp32c3-libs"
cc="$PWD/.deps/riscv32-esp-elf/bin/riscv32-esp-elf-gcc"
esp=(uvx --python 3.12 esptool@5.7.0 --chip esp32c3)
py=(uv run --no-project --python 3.11 --with numpy==2.4.6 python)
"${py[@]}" corpus.py
PYTHONPATH="$PWD/.deps/upstream" "${py[@]}" -m compiler --model model/mecatronica.bin \
    --tokenizer model/words.bin --out build/model \
    --ctx 48 --kernel plain --weight-bits 8 --kv f32 --ram-weights-kb 0 | tee evidence/model.txt
common=(-I.deps/upstream/runtime -Ibuild/model -Imodel -DLLAMA_CTX=48 -DLLAMA_FASTEXP=1 -ffp-contract=off -O3)
src=(board.c tutor.c display.c build/model/{forward,vocab,weights}.c)
"${CC:-cc}" -std=gnu17 -Wall -O2 preview.c -o build/preview
cut -f2 model/test.tsv | build/preview
"${CC:-cc}" -std=gnu17 "${common[@]}" tutor.c build/model/{forward,weights,vocab}.c -o build/tutor -lm
"${py[@]}" test.py | tee evidence/test.txt
"${py[@]}" probe.py | tee evidence/probe.txt
if [[ ${1:-} == --host-only ]]; then exit 0; fi
"$cc" --version | head -1
for f in "${src[@]}"; do
    "$cc" @"$sdk/flags/c_flags" @"$sdk/flags/defines" -iprefix "$sdk/include/" @"$sdk/flags/includes" \
      -I"$sdk/dio_qspi/include" "${common[@]}" -g0 -Wall -c "$f" -o "build/$(basename "$f" .c).o"
done
sed 's/-u _Z5setupv -u _Z4loopv //;s/-Wl,--wrap=log_printf //' "$sdk/flags/ld_flags" > build/ld_flags
"$cc" @build/ld_flags @"$sdk/flags/ld_scripts" -L"$sdk/lib" -L"$sdk/ld" -L"$sdk/dio_qspi" \
    -Wl,-Map=build/mecatronica.map -Wl,--start-group build/{board,tutor,display,forward,vocab,weights}.o \
    @"$sdk/flags/ld_libs" -Wl,--end-group -o build/mecatronica.elf
"${cc%gcc}size" -A build/mecatronica.elf | tee evidence/sections.txt
uv run --no-project --python 3.12 python .deps/gen_esp32part.py --flash-size 4MB partitions.csv build/partitions.bin
"${esp[@]}" elf2image --flash-mode dio --flash-freq 80m --flash-size 4MB -o build/bootloader.bin "$sdk/bin/bootloader_dio_80m.elf"
"${esp[@]}" elf2image --flash-mode dio --flash-freq 80m --flash-size 4MB -o build/mecatronica.bin build/mecatronica.elf
test "$(wc -c < build/bootloader.bin)" -le $((0x8000))
test "$(wc -c < build/mecatronica.bin)" -le $((0x280000))
shasum -a 256 build/{bootloader,partitions,mecatronica}.bin > build/SHA256SUMS
cat build/SHA256SUMS
"${esp[@]}" image-info build/mecatronica.bin >evidence/image.log
test "$(grep -c '(valid)' evidence/image.log)" -eq 2
shasum -c -a 256 build/SHA256SUMS
