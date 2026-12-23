#!/bin/bash -e

. ../../include/path.sh

build=_build$ndk_suffix

if [ "$1" == "build" ]; then
	true
elif [ "$1" == "clean" ]; then
	rm -rf $build
	exit 0
else
	exit 255
fi

# Local patches (e.g. preserve virtual EL lav_codecpar + Main10 profile so
# MediaCodec outputs 10-bit P010 for Dolby Vision Profile 7 enhancement layers).
for p in ../../patches/mpv/*.patch; do
	[ -e "$p" ] || continue
	if git apply --reverse --check "$p" 2>/dev/null; then
		echo "mpv patch already applied: $(basename "$p")"
	elif git apply --check "$p" 2>/dev/null; then
		echo "applying mpv patch: $(basename "$p")"
		git apply "$p"
	else
		echo "ERROR: mpv patch does not apply: $(basename "$p")" >&2
		exit 1
	fi
done

unset CC CXX # meson wants these unset

meson setup $build --cross-file "$prefix_dir"/crossfile.txt \
	--default-library shared \
	-Diconv=disabled -Dlua=enabled -Dvulkan=enabled \
	-Dlibmpv=true -Dcplayer=false \
	-Dmanpage-build=disabled

ninja -C $build -j$cores
if [ -f $build/libmpv.a ]; then
	echo >&2 "Meson fucked up, forcing rebuild."
	$0 clean
	exec $0 build
fi
DESTDIR="$prefix_dir" ninja -C $build install
