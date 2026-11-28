#!/usr/bin/env bash
# Copyright 2026 Georgi Dobrishinov. Licensed under the Apache License, Version 2.0 (see LICENSE).
# Builds TSCal.app, the sensor explorer (see README.md here).
set -euo pipefail
cd "$(dirname "$0")"
APP_VMA=${APP_VMA:-0x20000280}                 # the overlay address of F4HWN v7 (Core/py32f071xb.ld)

# the SDK: sdk/ in this repository, or App/apps/ when this folder sits in the firmware tree
SDK=../../sdk
[ -f "$SDK/app_api.h" ] || SDK=..
PYTHON=${PYTHON:-python3}

CC=/opt/toolchain/bin/arm-none-eabi-gcc       # the firmware's Docker image
OBJCOPY=/opt/toolchain/bin/arm-none-eabi-objcopy
command -v arm-none-eabi-gcc >/dev/null 2>&1 && { CC=arm-none-eabi-gcc; OBJCOPY=arm-none-eabi-objcopy; }

APP=tscal
APP_NAME="TS Cal"
APP_VER="1.0"
APP_API_MIN=3

CFLAGS="-mcpu=cortex-m0plus -mthumb -Os -std=gnu11 -ffreestanding -fno-builtin -fno-common \
  -fomit-frame-pointer -ffunction-sections -fdata-sections -Wall -Wextra -I$SDK"
LDFLAGS="-nostdlib -nostartfiles -T app.ld -Wl,--defsym,APP_VMA=${APP_VMA} \
  -Wl,--gc-sections -Wl,-Map=${APP}.map -Wl,--build-id=none -Wl,--no-warn-rwx-segments"

rm -f ./*.app ./*.elf ./*.bin
"$CC" $CFLAGS $LDFLAGS "${APP}_app.c" -lgcc -o "${APP}.elf"
"$OBJCOPY" -O binary "${APP}.elf" "${APP}.bin"
"$PYTHON" "$SDK/pack_app.py" "${APP}.bin" "TSCal.app" --name "$APP_NAME" --ver "$APP_VER" \
  --api-min "$APP_API_MIN" --vma "$APP_VMA" --screensaver >/dev/null
NM="${OBJCOPY%objcopy}nm"
END=$("$NM" "${APP}.elf" | awk '/ __app_end$/ {print $1}')
echo "TSCal.app ${APP_VER}: $(( 0x$END - APP_VMA )) of 4096 B used"
