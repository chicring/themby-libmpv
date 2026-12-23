#!/bin/bash -e

. ../../include/path.sh

if [ "$1" == "build" ]; then
	true
elif [ "$1" == "clean" ]; then
	rm -rf obj_* libs_*
	exit 0
else
	exit 255
fi

builddir=$PWD

abi=armeabi-v7a
[[ "$ndk_triple" == "aarch64"* ]] && abi=arm64-v8a
[[ "$ndk_triple" == "x86_64"* ]] && abi=x86_64
[[ "$ndk_triple" == "i686"* ]] && abi=x86

shaderc_src="$(dirname "$(which ndk-build)")/sources/third_party/shaderc"
if [ ! -d "$shaderc_src" ]; then
	echo "ERROR: NDK shaderc source directory not found at $shaderc_src" >&2
	exit 1
fi

cd "$shaderc_src"
ndk-build -j$cores \
	NDK_PROJECT_PATH=. \
	APP_BUILD_SCRIPT=Android.mk \
	APP_PLATFORM=android-24 \
	APP_STL=c++_shared \
	APP_SUPPORT_FLEXIBLE_PAGE_SIZES=true \
	APP_ABI="$abi" \
	NDK_APP_OUT="$builddir/obj_$abi" \
	NDK_APP_LIBS_OUT="$builddir/libs_$abi" \
	libshaderc_combined

cd "$builddir"
shaderc_lib="$(find "$builddir/libs_$abi" -name 'libshaderc.a' | head -n 1)"
if [ -z "$shaderc_lib" ] || [ ! -f "$shaderc_lib" ]; then
	echo "ERROR: libshaderc.a not produced under $builddir/libs_$abi" >&2
	find "$builddir/libs_$abi" -maxdepth 4 || true
	exit 1
fi

mkdir -p "$prefix_dir/include/shaderc" "$prefix_dir/lib/pkgconfig"
cp -v "$shaderc_src/libshaderc/include/shaderc"/*.h "$prefix_dir/include/shaderc/"
if ls "$shaderc_src/libshaderc/include/shaderc"/*.hpp >/dev/null 2>&1; then
	cp -v "$shaderc_src/libshaderc/include/shaderc"/*.hpp "$prefix_dir/include/shaderc/"
fi
cp -v "$shaderc_lib" "$prefix_dir/lib/libshaderc_combined.a"

# Provide both shaderc.pc (used by libplacebo meson) and shaderc_combined.pc.
for pc_name in shaderc shaderc_combined; do
	cat >"$prefix_dir/lib/pkgconfig/${pc_name}.pc" <<END
Name: ${pc_name}
Description: Google Shaderc combined static library (from Android NDK)
Version: 2024.1
Libs: -L/usr/local/lib -lshaderc_combined
Libs.private: -lc++
Cflags: -I/usr/local/include
END
done

if [ -z "$(pkg-config --cflags shaderc)" ]; then
	echo "shaderc pkg-config sanity check failed" >&2
	exit 1
fi
