#!/usr/bin/env bash
# Run from the repository root. Download only development dependencies.
set -euo pipefail
mkdir -p .deps
cd .deps

verify() {
    printf '%s  %s\n' "$2" "$1" | shasum -a 256 -c -
}

fetch() {
    local file=$1 digest=$2 url=$3
    if [[ ! -f $file ]]; then
        curl --fail --location --silent --show-error --retry 2 "$url" -o "$file.part"
        verify "$file.part" "$digest"
        mv "$file.part" "$file"
    else
        verify "$file" "$digest"
    fi
}

commit=86669b99692ad43fcf996edd4e6191b8629c9e10
if [[ ! -f upstream/.ready ]]; then
    fetch llama2mcu.tar.gz 6304521eafe40cfa3bf117b4b292ab727fff2d96a520eb3ce55d18f7af053500 \
        "https://codeload.github.com/OmarAzizi/llama2mcu/tar.gz/$commit"
    mkdir -p upstream
    tar -xzf llama2mcu.tar.gz -C upstream --strip-components=1 \
        "llama2mcu-$commit"/{compiler,runtime,models/stories3M.bin,models/tok2048.bin,THIRD_PARTY_NOTICES.md}
    touch upstream/.ready
fi
verify upstream/models/stories3M.bin a2302f6fe254969b6c49a6938df839dfb5d8c2123a44e844146ef6b9d388edb1
verify upstream/models/tok2048.bin 3f7400ee05b86fb3ef98b0e2546913a974ff7b4c26a3a31b62349fb24ad7fb90

fetch gen_esp32part.py 02f6c1c5f012393d47987ee64bc50ba319a2eda48cbcec754d8cfaf780cce529 \
    https://raw.githubusercontent.com/espressif/esp-idf/v5.5.4/components/partition_table/gen_esp32part.py
if [[ ! -f esp32c3-libs/.ready ]]; then
    fetch sdk.zip 9157ef480198ff387444649e5a9362840b3fc4f35e481697fb68cb9f2a9fb04a \
        https://github.com/espressif/arduino-esp32/releases/download/3.3.8/esp32c3-libs-3.3.8.zip
    unzip -qo sdk.zip
    touch esp32c3-libs/.ready
fi

if [[ ! -f riscv32-esp-elf/.ready ]]; then
    case "$(uname -s)-$(uname -m)" in
        Darwin-arm64) host=aarch64-apple-darwin; sha=cb32336452a4c8996b38814761a945fe7856fada1f4d57950cbabe9b0ecbfc52 ;;
        Darwin-x86_64) host=x86_64-apple-darwin; sha=bf649fd1c986baeb08865a4663637676b9f0159c034c54d0c61961f5c2847ba6 ;;
        Linux-x86_64) host=x86_64-linux-gnu; sha=1b79617f43cf0e25b92646359d1623d8bef135050aca44586df59b6a64496d82 ;;
        Linux-aarch64) host=aarch64-linux-gnu; sha=94f36eba9191f8cb8503cea29fd9a89ddd320527fba5ef3960c8bc693548d471 ;;
        *) echo "Use a 64-bit Linux or macOS build host." >&2; exit 1 ;;
    esac
    ver=14.2.0_20260121
    fetch gcc.tar.gz "$sha" \
        "https://github.com/espressif/crosstool-NG/releases/download/esp-$ver/riscv32-esp-elf-$ver-$host.tar.gz"
    # Skip picolibc and multilib targets other than the C3's RV32IMC.
    tar -xzf gcc.tar.gz --exclude='*/picolibc' --exclude='*/share' --exclude='*/include/c++' \
        --exclude='*/rv32ima*' --exclude='*/rv32i_*' --exclude='*/cc1plus' --exclude='*/lto1'
    touch riscv32-esp-elf/.ready
fi
