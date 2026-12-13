#!/usr/bin/env bash
set -euo pipefail

# Bundle the X11 backend for both X11 and XWayland sessions.
app=build/FreeJoy
plugins=$(qmake -query QT_INSTALL_PLUGINS)
qtlib=$(qmake -query QT_INSTALL_LIBS)
mkdir -p "$app"/{lib,plugins/{platforms,imageformats,iconengines}}
cp build/src/FreeJoyQt src/linux/99-hid-FreeJoy.rules "$app/"
cp "$plugins/platforms/libqxcb.so" "$app/plugins/platforms/"
cp "$plugins/imageformats/libqsvg.so" "$app/plugins/imageformats/"
cp "$plugins/iconengines/libqsvgicon.so" "$app/plugins/iconengines/"
printf '[Paths]\nPlugins=plugins\n' > "$app/qt.conf"

# Copy only Qt and ICU dependencies of the executable and its plugins.
LD_LIBRARY_PATH="$qtlib" ldd "$app/FreeJoyQt" "$app"/plugins/*/*.so > build/dependencies.txt
if grep 'not found' build/dependencies.txt; then
    exit 1
fi
awk '/lib(Qt6|icu).* => \// {print $3}' build/dependencies.txt | sort -u |
    while read -r lib; do cp -L "$lib" "$app/lib/"; done

cat > "$app/run.sh" <<'EOF'
#!/bin/sh
dir=$(dirname "$(readlink -f "$0")")
export LD_LIBRARY_PATH="$dir/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
exec "$dir/FreeJoyQt" "$@"
EOF
chmod +x "$app/run.sh"
tar -czf dist/FreeJoy-linux.tar.gz -C build FreeJoy
