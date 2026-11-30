#!/bin/sh
set -eu

site=$(realpath "$1")
output=$(realpath -m "$2")
version=$3
dpkg --validate-version "$version"
arch=$(dpkg-architecture -qDEB_HOST_ARCH)
multiarch=$(dpkg-architecture -qDEB_HOST_MULTIARCH)
package=ocs-pages
app_dir=/usr/lib/$package
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
stage=$work/stage

make install SITE="$site" BUILD_DIR="$work/build" DESTDIR="$stage" APP_DIR="$app_dir" DATA_DIR=/usr/share
install -d "$stage/usr/bin" "$stage/usr/share/doc/$package" "$stage/DEBIAN" "$work/debian"
ln -s "$app_dir/$package" "$stage/usr/bin/$package"
install -m644 ../LICENSE "$stage/usr/share/doc/$package/copyright"
desktop-file-validate "$stage/usr/share/applications/com.opencodingsociety.Pages.desktop"

cat > "$work/debian/control" <<EOF
Source: $package
Section: education
Priority: optional
Maintainer: OCS Pages desktop packaging <ocs-pages@localhost>

Package: $package
Architecture: any
Description: Open Coding Society desktop app
EOF

depends=$(cd "$work" && dpkg-shlibdeps -l"/usr/lib/$multiarch" -O "$stage$app_dir/$package")
installed_size=$(du -sk "$stage" | cut -f1)
cat > "$stage/DEBIAN/control" <<EOF
Package: $package
Version: $version
Architecture: $arch
Section: education
Priority: optional
Maintainer: OCS Pages desktop packaging <ocs-pages@localhost>
Installed-Size: $installed_size
Depends: ${depends#shlibs:Depends=}
Homepage: https://pages.opencodingsociety.com/
Description: Open Coding Society desktop app
 GTK desktop app with a locally bundled copy of the Pages frontend.
EOF

mkdir -p "$output"
artifact="$output/${package}_${version}_${arch}.deb"
temporary=$(mktemp "$output/.${package}_${arch}.XXXXXX")
trap 'rm -rf -- "$work"; rm -f -- "$temporary"' EXIT
dpkg-deb --root-owner-group -Zgzip -z3 --build "$stage" "$temporary"
chmod 644 "$temporary"
mv -f -- "$temporary" "$artifact"
printf '%s\n' "$artifact"
