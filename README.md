# Zapret2 Manager — Linux

Linux edition. Builds and bundles upstream Zapret2 **nfqws2 v1.0.9**, so no system-wide nfqws2/dvtws2 binary is needed.

## Build on Debian/Ubuntu
Install: build-essential, cmake, ninja-build, pkg-config, qt6-base-dev, libnetfilter-queue-dev, libnfnetlink-dev, libmnl-dev, zlib1g-dev and libluajit-5.1-dev.

    cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr
    cmake --build build --parallel
    cd build && cpack -G DEB && cpack -G TGZ

Install the generated DEB and launch with sudo zapret2-manager. Root is required for NFQUEUE and nftables.

GitHub Actions builds DEB and tar.gz artifacts. Push a v* tag to publish a GitHub Release.

Linux uses nfqws2 (NFQUEUE), not FreeBSD's dvtws2. The application owns the dedicated inet zapret2_manager nftables table and deletes only that table when stopped. Review your firewall policy before enabling.
