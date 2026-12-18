# Linux 7.4-rc7 Mainline — Infinix HOT 11 (`infinix-x662`)

Work-in-progress mainline Linux `7.4-rc7` kernel tree for the **Infinix HOT 11 (`X662`, `x662_h6914`)**, based on [mt6768-mainline/linux](https://github.com/mt6768-mainline/linux) (`cleanup` @ `be4f19328`), prepared for **ztOS**.

For upstream Linux kernel documentation, see [`README`](README).

> **Note:** Hardware bring-up has not been tested on-device yet (awaiting replacement display). All entries below are marked **Broken** until verified on real hardware.

## Device Specs

| Component | Details |
|---|---|
| Device | Infinix HOT 11 (`X662`, `x662_h6914`) |
| SoC | MediaTek Helio G70 (`MT6769V`, `mt6768` platform: 2× Cortex-A75 + 6× Cortex-A55 `aarch64`) |
| GPU | ARM Mali-G52 MC2 (Panfrost / Mesa) |
| Storage | eMMC + microSD |
| Display | `1080×2408` FHD+ 60 Hz IPS LCD (`ILI7807S` BOE/TXD or `TD4375` Sharp/DJN) |
| Touchscreen | SPI TDDI (`ILITEK_TDDI` / Chipone) |
| PMIC / Charger | `MT6358` main PMIC, `MT6370` sub-PMIC (backlight/TCPC/ADC), `RT9471` charger |
| Kernel | Linux `7.4-rc7` (`mt6768_defconfig`, `mt6768-infinix-x662*.dtb`) |
| Bootloader | `mt6768-mainline/u-boot` + custom TF-A (`lkpatcher --cert-bypass wrap`) |

## Hardware

| Category | Feature | Status | Notes |
|---|---|---|---|
| Boot | Booting from internal storage (eMMC) via `u-boot` + TF-A | Broken | `atfsign-x662.img` and `uboot-x662-lk.img` packed with `lkpatcher` (`wrap`); untested on hardware |
| Display | Panel, `1080×2408` | Broken | `txd,ili7807s-x662` added to `panel-ilitek-ili7807s.c` (`mt6768-infinix-x662-ili7807s.dtso`); `TD4375` variant not added yet; untested |
| Display | Brightness | Broken | `mt6370-backlight` (`i2c5@0x34`, PWM mode) and `tps65132` bias (`i2c6@0x3e`) wired in DTS; untested |
| Touch | Touchscreen | Broken | `spi2@0` TDDI (`ILITEK_TDDI` / Chipone, `ilitek_ts_fw.bin` extracted); not yet wired in DTS |
| Input | Power & volume keys | Broken | `mt6358keys` + `keyboard` (`KPCOL0`/`KPCOL1`) wired in DTS; untested |
| GPU | Mali-G52 MC2 (Panfrost) | Broken | `CONFIG_DRM_PANFROST=y` and `&gpu` enabled with `mt6358_vgpu_reg`; untested |
| CPU | 2× Cortex-A75 + 6× Cortex-A55, frequency scaling | Broken | `mediatek-cpufreq` + DVFSRC wired in DTS; requires custom TF-A; untested |
| Audio | Earpiece | Broken | `mt6358codec` receiver path wired in DTS; untested |
| Audio | Loudspeaker | Broken | `mt6768-sound` I2S3 path wired in DTS; external `i2c7@0x34` FourSemi `fs18xx` speaker amp not wired yet; untested |
| Audio | Headphones & mic | Broken | `mt6358codec` headset/mic paths wired in DTS; untested |
| Modem | Calls, SMS, SIM | Broken | Not supported in `mt6768-mainline` (MediaTek CCCI) |
| Camera | Rear camera | Broken | Not supported in `mt6768-mainline` |
| Camera | Front camera | Broken | Not supported in `mt6768-mainline` |
| Network | Wi-Fi | Broken | `mt6768-mainline/connsys` (`wlan_drv_gen4m_6768.ko`) compiled; needs stock `vendor/firmware` + `nvdata` blobs; untested |
| Network | Bluetooth | Broken | `mt6768-mainline/connsys` (`mtk_stp_hci.ko`) compiled; needs stock `vendor/firmware` + `BT_Addr`; untested |
| Network | USB networking | Broken | `CONFIG_USB_CONFIGFS` (`RNDIS`/`NCM`/`ECM`/`ACM`) + `USB_ETH` enabled, `usb` OTG wired; untested |
| Storage | Internal eMMC + microSD | Broken | `mmc0` (HS400 eMMC) and `mmc1` (SD) wired in DTS; untested |
| Battery | Fuel gauge | Broken | `mt6358gauge` wired in DTS; untested |
| Charging | USB charging & Type-C | Broken | `rt9471` (`i2c5@0x53`) + `mt6370-tcpc` wired in DTS; untested |
| Sensors & LED | Ambient light, proximity, accel, mag, notification LED | Broken | `mmc5603`, `sc7a20`, `mn78911` not wired in DTS yet; `mt6370-indicator` node present; untested |
| Flashlight | Rear torch / flash LED | Broken | `mt6370-flashlight` node present (stock also lists `aw36515` strobe on `i2c6@0x63`); untested |
| Suspend | Deep sleep / idle | Broken | `mt6768-mainline` lacks SPM suspend firmware in TF-A |

## X662-Specific Changes

- [`arch/arm64/boot/dts/mediatek/mt6768-infinix-x662.dts`](arch/arm64/boot/dts/mediatek/mt6768-infinix-x662.dts)
- [`arch/arm64/boot/dts/mediatek/mt6768-infinix-x662-ili7807s.dtso`](arch/arm64/boot/dts/mediatek/mt6768-infinix-x662-ili7807s.dtso)
- [`drivers/gpu/drm/panel/panel-ilitek-ili7807s.c`](drivers/gpu/drm/panel/panel-ilitek-ili7807s.c) (`txd,ili7807s-x662`)
- [`arch/arm64/configs/mt6768_defconfig`](arch/arm64/configs/mt6768_defconfig) (`CONFIG_DRM_PANEL_ILITEK_ILI7807S=y`)
- [`arch/arm64/boot/dts/mediatek/Makefile`](arch/arm64/boot/dts/mediatek/Makefile)

## Build

```sh
make ARCH=arm64 CROSS_COMPILE=aarch64-linux-gnu- mt6768_defconfig
make ARCH=arm64 CROSS_COMPILE=aarch64-linux-gnu- -j$(nproc) \
  Image.gz modules mediatek/mt6768-infinix-x662.dtb mediatek/mt6768-infinix-x662-ili7807s.dtb
```

## License

Linux kernel sources are licensed under the GNU General Public License v2.0 ([`COPYING`](COPYING)).
