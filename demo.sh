#!/bin/sh
set -eu
cd "$(dirname "$0")"
exec qemu-system-i386 -m 32M -drive file=demo/milos.img,format=raw,if=ide -snapshot -nic none -no-reboot -display none -serial stdio -monitor none
