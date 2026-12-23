#!/bin/sh
# Builds Sleigh.asi with clang and the MinGW-w64 headers and libraries (apt install clang-20 lld-20 g++-mingw-w64-x86-64).
# -fasync-exceptions isn't optional: without it clang drops the memory guards (__try / __except) every feature that
# reads the game's memory relies on, and a bad read would crash the game. Only the files with guards get it (clang 18
# crashes on some of the others with it).
set -e
cd "$(dirname "$0")"
mkdir -p build/obj
T="--target=x86_64-w64-windows-gnu"
F="$T -std=c++17 -O2 -w -fms-extensions -DSLEIGH_SEH -D_CRT_SECURE_NO_WARNINGS -Isdk/vicehook/inc -Isrc"
x86_64-w64-mingw32-dlltool -d sdk/vicehook/ViceHook.def -l build/libViceHook.a
for f in src/*.cpp; do o=build/obj/$(basename "$f" .cpp).o
  if [ ! -f "$o" ] || [ -n "$(find "$f" src/*.h src/*.inc include sdk -newer "$o" | grep -v '\.cpp$' | head -1)" ] || [ "$f" -nt "$o" ]; then echo "$f"; fi
done | xargs -r -P2 -I{} sh -c 'A=; if grep -qE "\b__try\b" {}; then A=-fasync-exceptions; fi; clang++-20 '"$F"' $A -c {} -o build/obj/$(basename {} .cpp).o'
x86_64-w64-mingw32-windres -Isrc src/Kerosene.rc build/obj/version.res.o
clang++-20 $T -shared -static -Wl,--exclude-all-symbols -fuse-ld=lld-20 -s build/obj/*.o build/libViceHook.a -luser32 -lgdi32 -lhid -lsetupapi -ladvapi32 -lole32 -o build/Sleigh.asi
ls -l build/Sleigh.asi
