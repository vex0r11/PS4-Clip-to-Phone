 name: Build PS4 PKG
on: [push, workflow_dispatch]
jobs:
  build:
    runs-on: ubuntu-22.04
    steps:
      - uses: actions/checkout@v4
      - name: Install tools
        run: sudo apt-get update && sudo apt-get install -y clang lld libssl1.1 gh unzip
      - name: Setup OpenOrbis and QR library
        env:
          GH_TOKEN: ${{ secrets.GITHUB_TOKEN }}
        run: |
          sudo mkdir -p /opt/OpenOrbis && cd /opt/OpenOrbis
          sudo gh release download -R OpenOrbis/OpenOrbis-PS4-Toolchain --pattern "*linux*" --pattern "*.tar.gz" --pattern "*.zip" || sudo gh release download -R OpenOrbis/OpenOrbis-PS4-Toolchain
          for f in *.tar.gz; do [ -f "$f" ] && sudo tar -xzf "$f"; done
          for f in *.zip; do [ -f "$f" ] && sudo unzip -q "$f"; done
          LINK_DIR=$(dirname $(sudo find /opt/OpenOrbis -name "link.x" | head -n 1))
          echo "OO_PS4_TOOLCHAIN=$LINK_DIR" >> $GITHUB_ENV
          cd $GITHUB_WORKSPACE
          gh repo clone nayuki/QR-Code-generator /tmp/qr -- --depth 1
          cp /tmp/qr/c/qrcodegen.c /tmp/qr/c/qrcodegen.h PS4-Clip-to-Phone/
      - name: Build PKG
        env:
          DOTNET_SYSTEM_GLOBALIZATION_INVARIANT: 1
        run: |
          SDL_SAMPLE=$(find "$OO_PS4_TOOLCHAIN/samples" -maxdepth 2 -iname "*sdl*" | head -n 1)
          if [ -n "$SDL_SAMPLE" ]; then
            cp -rn "$SDL_SAMPLE/sce_module/"* sce_module/ 2>/dev/null || true
          fi
          sed -i '/pid_t/d' PS4-Clip-to-Phone/libjbc/defs.h
          make clean
          mkdir -p PS4-Clip-to-Phone/x64/Debug
          for f in PS4-Clip-to-Phone/libjbc/*.c PS4-Clip-to-Phone/qrcodegen.c; do
            clang --target=x86_64-pc-freebsd12-elf -fPIC -funwind-tables -isysroot "$OO_PS4_TOOLCHAIN" -isystem "$OO_PS4_TOOLCHAIN/include" -c "$f" -o "PS4-Clip-to-Phone/x64/Debug/$(basename "$f" .c).o"
          done
          make
          "$OO_PS4_TOOLCHAIN/bin/linux/PkgTool.Core" sfo_setentry sce_sys/param.sfo TITLE --type Utf8 --maxsize 128 --value "PS4-Clip-to-Phone v2.0"
          "$OO_PS4_TOOLCHAIN/bin/linux/PkgTool.Core" sfo_setentry sce_sys/param.sfo APP_VER --type Utf8 --maxsize 8 --value "02.00"
          "$OO_PS4_TOOLCHAIN/bin/linux/PkgTool.Core" sfo_setentry sce_sys/param.sfo VERSION --type Utf8 --maxsize 8 --value "02.00"
          "$OO_PS4_TOOLCHAIN/bin/linux/PkgTool.Core" pkg_build pkg.gp4 .
          mv *.pkg PS4-Clip-to-Phone.pkg
      - name: Upload PKG
        uses: actions/upload-artifact@v4
        with:
          name: PS4-Clip-to-Phone-PKG
          path: PS4-Clip-to-Phone.pkg
