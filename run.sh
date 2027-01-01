#!/bin/bash
cd ~/buildroot-mobil/buildroot-2026.11
exec /usr/bin/qemu-system-aarch64 \
  -M virt \
  -cpu cortex-a57 \
  -m 2048 \
  -kernel output/images/Image \
  -drive file=output/images/rootfs.ext2,if=none,format=raw,id=hd0 \
  -device virtio-blk-device,drive=hd0 \
  -netdev user,id=net0 \
  -device virtio-net-pci,netdev=net0 \
  -device virtio-gpu-pci \
  -device virtio-tablet-pci \
  -device virtio-keyboard-pci \
  -display gtk \
  -serial stdio \
  -append "rootwait root=/dev/vda console=ttyAMA0 net.ifnames=0"
