# A³ Motion UI

The touchscreen app of [A³ Motion](https://github.com/a3-audio/a3-motion), the
motion sampler of [A³ Audio](https://github.com/a3-audio/a3-system). It records
movements on a sphere, plays them back in time with the beat and sends each
channel's position to A³ Core over OSC. JUCE 9 / C++17; it is the `ui`
submodule of a3-motion.

![Four StemDecks around the A³ desk and A³ Motion, each deck playing its own track](https://a3-audio.github.io/img/a3-setup.jpg)

**Documentation: https://a3-audio.github.io/a3-doc/**

- [A³ Motion user guide](https://a3-audio.github.io/a3-doc/user/a3motion.html)
- [Development](https://a3-audio.github.io/a3-doc/development/moc.html) and
  [Configuration](https://a3-audio.github.io/a3-doc/configuration/moc.html)
- [OSC reference](https://a3-audio.github.io/a3-doc/ressources/osc.html).
  Addresses, ports and hosts come from a3-core's `a3-osc.json`, not from
  `config.json`.

**For developers: [ARCHITECTURE.md](ARCHITECTURE.md)** explains the build, the
tests and the code.

## Install from the A³ apt archive

The package `a3-motion-ui` installs the Motion UI, which runs as the user service `a3-motion.service`. Add the signed archive once (suite `forky`: Debian testing, amd64; `trixie`: Debian 13 or Raspberry Pi OS, arm64), then install:

```sh
SUITE=forky   # or trixie
wget -qO- https://a3-audio.github.io/a3-system/KEY.gpg | sudo gpg --dearmor -o /usr/share/keyrings/a3-audio.gpg
sudo tee /etc/apt/sources.list.d/a3-audio.sources >/dev/null <<EOF
Types: deb
URIs: https://a3-audio.github.io/a3-system
Suites: $SUITE
Components: main
Signed-By: /usr/share/keyrings/a3-audio.gpg
EOF
sudo apt update && sudo apt install a3-motion-ui
```

More: [installing A³](https://a3-audio.github.io/a3-doc/configuration/install.html).

## Dependencies

On Debian:

```bash
sudo apt install build-essential cmake pkg-config git \
    xorg-dev libasound2-dev libfreetype-dev libcurl4-openssl-dev libegl-dev \
    libgsl-dev libserial-dev libgpiod-dev \
    googletest libgtest-dev libgmock-dev
```

Older releases call the freetype package `libfreetype6-dev`. Install
`libegl-dev` before the first configure (see ARCHITECTURE.md). `ccache` is used
when it is installed.

The app builds against **JUCE 9.0.3**, the one JUCE every A³ product uses. It is pinned as
`JUCE_VERSION` in a3-system's `installer/roles/base.py`, and the installer sets it up in
`~/local/juce`. By hand:

```bash
git clone https://github.com/juce-framework/JUCE.git ~/src/JUCE
cd ~/src/JUCE && git checkout 9.0.3
cmake -S . -B build -DCMAKE_INSTALL_PREFIX=$HOME/local/juce
cmake --build build --target install
```

## Build, test, run

```bash
./build.sh        # Release build; -d Debug, -c clean, -s restart the service
./test.sh         # build the tests, then run them
./run.sh          # run it (the Debug build if there is one, else Release)
```

Installed from the `a3-motion-ui` package, Motion runs as the user service
`a3-motion.service` and keeps its settings, skins and pattern library in
`~/.local/share/a3-motion` and its log in `~/.local/state/a3-motion/`. A dev
build reaches the rig only through a drop-in; see "Packaged: what lives where"
in [ARCHITECTURE.md](ARCHITECTURE.md).

The files the machine needs (user service, i3 config, X rules for the
touchscreen) are in [`platform_config/`](platform_config/README.md), with
where each one goes.

## License

REUSE-compliant: the licenses are in `LICENSES/`, which file has which is in
`.reuse/dep5`.
