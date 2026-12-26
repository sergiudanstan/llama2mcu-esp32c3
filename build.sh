#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
./tools/fetch.sh
mkdir -p build evidence
sdk="$PWD/.deps/esp32c3-libs"
cc="$PWD/.deps/riscv32-esp-elf/bin/riscv32-esp-elf-gcc"
esp=(uvx --python 3.12 esptool@5.7.0 --chip esp32c3)
(cd .deps/upstream && uv run --no-project --python 3.11 --with numpy==2.4.6 python -m compiler \
    --model models/stories3M.bin --tokenizer models/tok2048.bin --out ../../build/model \
    --ctx 128 --kernel plain --weight-bits 4 --kv int8 --ram-weights-kb 0) | tee evidence/model.txt
common=(-I.deps/upstream/runtime -Ibuild/model -DLLAMA_CTX=128 -DLLAMA_FASTEXP=1 -ffp-contract=off -O3)
src=(story.c display.c .deps/upstream/runtime/text.c build/model/{forward,vocab,weights}.c)
"${CC:-cc}" -std=gnu17 -Wall -O2 preview.c -o build/preview
build/preview
"${CC:-cc}" -std=gnu17 "${common[@]}" "${src[@]}" -o build/reference -lm
build/reference | tee evidence/reference.txt
"$cc" --version | head -1
for f in "${src[@]}"; do
    "$cc" @"$sdk/flags/c_flags" @"$sdk/flags/defines" -iprefix "$sdk/include/" @"$sdk/flags/includes" \
      -I"$sdk/dio_qspi/include" "${common[@]}" -g0 -Wall -c "$f" -o "build/$(basename "$f" .c).o"
done
sed 's/-u _Z5setupv -u _Z4loopv //;s/-Wl,--wrap=log_printf //' "$sdk/flags/ld_flags" > build/ld_flags
"$cc" @build/ld_flags @"$sdk/flags/ld_scripts" -L"$sdk/lib" -L"$sdk/ld" -L"$sdk/dio_qspi" \
    -Wl,-Map=build/story.map -Wl,--start-group build/{story,display,text,forward,vocab,weights}.o \
    @"$sdk/flags/ld_libs" -Wl,--end-group -o build/story.elf
"${cc%gcc}size" -A build/story.elf | tee evidence/sections.txt
uv run --no-project --python 3.12 python .deps/gen_esp32part.py --flash-size 4MB partitions.csv build/partitions.bin
"${esp[@]}" elf2image --flash-mode dio --flash-freq 80m --flash-size 4MB -o build/bootloader.bin "$sdk/bin/bootloader_dio_80m.elf"
"${esp[@]}" elf2image --flash-mode dio --flash-freq 80m --flash-size 4MB -o build/story.bin build/story.elf
test "$(wc -c < build/bootloader.bin)" -le $((0x8000))
test "$(wc -c < build/story.bin)" -le $((0x280000))
shasum -a 256 build/{bootloader,partitions,story}.bin > build/SHA256SUMS
cat build/SHA256SUMS
