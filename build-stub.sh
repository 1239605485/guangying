#!/usr/bin/env bash
# 生成桌面平台空壳模块并放入 Package/Resources/lib。
#
# 光影本体只支持 Android；桌面空壳只为满足 TEFKernel 多人版本校验
# （pkg_id + version_code 必须与 Android 版一致），init/cleanup 均为空操作。
#
# 依赖：
#   linux-x64    : clang / cc
#   windows-x64  : x86_64-w64-mingw32-gcc
#   windows-x86  : i686-w64-mingw32-gcc
#   macos-*      : clang + ld64.lld（默认不构建，BUILD_MAC=1 启用）
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
SRC="$ROOT/stub/stub.c"
OUT="$ROOT/Package/Resources/lib"
mkdir -p "$OUT"

CC_LINUX="${CC_LINUX:-clang}"
CC_WIN64="${CC_WIN64:-x86_64-w64-mingw32-gcc}"
CC_WIN32="${CC_WIN32:-i686-w64-mingw32-gcc}"
BUILD_MAC="${BUILD_MAC:-0}"

# 与 KernelLoader 的 PLATFORM_NAME / ARCH_NAME 规则一致：
#   lib<name>.<platform>.<arch>.so|.dll|.dylib
build() {
  local desc="$1"; shift
  if "$@" >/dev/null 2>&1; then
    echo "  ✓ $desc"
  else
    echo "  ✗ $desc（失败）"
    return 1
  fi
}

echo "building desktop stub:"
build "linux.x64   -> libLightsAndShadows.linux.x64.so" \
  "$CC_LINUX" -shared -fPIC -O2 -fvisibility=hidden \
  -o "$OUT/libLightsAndShadows.linux.x64.so" "$SRC"

# Windows 用 -nostdlib：产物零导入表（不依赖 msvcrt/kernel32），
# 由空壳自带的 DllMain 作为入口点，memdl 从内存加载时最稳。
build "windows.x64 -> LightsAndShadows.windows.x64.dll" \
  "$CC_WIN64" -shared -nostdlib -O2 -Wl,-e,DllMain -Wl,--no-insert-timestamp \
  -o "$OUT/LightsAndShadows.windows.x64.dll" "$SRC"

build "windows.x86 -> LightsAndShadows.windows.x86.dll" \
  "$CC_WIN32" -shared -nostdlib -O2 -Wl,-e,DllMain -Wl,--no-insert-timestamp \
  -o "$OUT/LightsAndShadows.windows.x86.dll" "$SRC"

if [ "$BUILD_MAC" = "1" ]; then
  build "macos.x64   -> libLightsAndShadows.macos.x64.dylib" \
    "$CC_LINUX" -target x86_64-apple-darwin -shared -nostdlib -fuse-ld=lld -O2 \
    -o "$OUT/libLightsAndShadows.macos.x64.dylib" "$SRC"

  build "macos.arm64 -> libLightsAndShadows.macos.arm64.dylib" \
    "$CC_LINUX" -target arm64-apple-darwin -shared -nostdlib -fuse-ld=lld -O2 \
    -o "$OUT/libLightsAndShadows.macos.arm64.dylib" "$SRC"
fi

echo "done:"
ls -l "$OUT"
