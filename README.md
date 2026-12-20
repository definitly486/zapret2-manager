# Zapret2 Manager for FreeBSD

Qt6 Widgets GUI for controlling the local `zapret2` installation on FreeBSD.

## Features

- Start / stop / restart `nfq2/dvtws2`.
- Add and remove the two managed `ipfw` divert rules.
- Check that `ipfw` and `ipdivert` kernel modules are available.
- Does **not** enable the firewall automatically.
- Configure interface, divert port, rule numbers and binary/Lua paths.
- Configure the Lua desync parameters.
- Manage an inclusion hostlist. The default list is for YouTube only.
- Run a simple HTTPS `curl` check and view output in the log tab.

## Requirements

- FreeBSD with Qt 6 development packages and CMake.
- A working `zapret2` tree with:
  - `nfq2/dvtws2`
  - `lua/zapret-lib.lua`
  - `lua/zapret-antidpi.lua`
- `ipfw`, `ipdivert`, `curl`.

Install build tools and Qt6 using the package manager, for example:

```sh
doas pkg install cmake ninja qt6-base
```

Package names can differ between FreeBSD repository versions.

## Build

```sh
cd zapret2-manager
cmake -S . -B build -G Ninja
cmake --build build
```

## Configure and run

Edit the paths in the GUI to match the location of your zapret2 repository.
The defaults assume `/root/zapret2`.

Run the manager as root because it controls `ipfw` and starts `dvtws2`:

```sh
doas ./build/zapret2-manager
```

## Important safety behavior

- The application refuses to start if the selected `ipfw` rule numbers are already occupied.
- It does not automatically enable `ipfw`, change the default firewall policy, or rewrite unrelated firewall rules.
- On stop, it removes only rules whose number, divert port and interface match the manager's expected rule pattern.
- The strategy is filtered by the inclusion hostlist. Keep only domains you intend to process.
- Review the existing firewall rules before enabling `ipfw` manually.

## Default YouTube strategy

```text
--lua-desync=wssize:wsize=1:scale=6
--payload=tls_client_hello
--lua-desync=multidisorder:pos=midsld
```

The default hostlist is:

```text
youtube.com
googlevideo.com
ytimg.com
youtubei.googleapis.com
youtube.googleapis.com
```

This is the previously tested YouTube strategy from the user's setup. It is not a ChatGPT bypass strategy.
