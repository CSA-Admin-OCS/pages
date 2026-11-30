# OCS Pages for Linux

This GTK 4 app renders a bundled Jekyll build with WebKitGTK. It does not launch a browser or load the hosted Pages frontend. Native window controls provide Back, Forward, Reload, and Home.

From the Pages repository, generate `_site` with the normal Jekyll build if it is missing or stale. Then run `make -C _desktop install` and open **OCS Pages** from your app menu. The build uses a C compiler, pkg-config, GTK 4.10+, WebKitGTK 6.0, and rsync. Run the same command after rebuilding Pages to update the bundled site.

Bundled pages and assets are read from disk. Third-party embeds, CDN resources, and account features are not available offline. Hosted login, messaging, and submissions are not supported in this local-origin build; use the website for those features.

## Debian package

Choose the installer that matches `dpkg --print-architecture`: `amd64` for
64-bit Intel/AMD or `arm64` for 64-bit ARM. From the download directory, run
`sudo apt install ./ocs-pages_0.1.0_amd64.deb` (replace `amd64` with `arm64`
as needed). Open **OCS Pages** from the app menu or run `ocs-pages`.

To build the installer on Ubuntu 24.04 or Debian 13, use the normal app build
dependencies plus `dpkg-dev` and `desktop-file-utils`. From the repository
root, run `make -C _desktop deb` after generating `_site`. The resulting
`.deb` is in `_desktop/build/`. Override `VERSION` to set the package version.
The package includes the rendered site, so the download is large.
