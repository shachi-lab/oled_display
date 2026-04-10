# OLED Display for ESP-IDF（日本語版）

## 概要

OLEDディスプレイドライバのESP-IDF用コンポーネントです。

ThingPulse の Arduino 用OLEDライブラリを基にして、  
C++のクラス構造からクリーンなC言語インターフェースの  
ESP-IDF向けのコンポーネントに再構築したものです。

現在は、SSD1306ベースのOLEDディスプレイが対象です。

*Shachi-lab* によるプロジェクトです。  
[https://shachi-lab.com](https://shachi-lab.com)

![ビットマップの表示例](./images/oled_display_screen_1.jpg)  
ビットマップ画像を全画面に表示した例（ESP32-C3）

![各フォントの文字表示例](./images/oled_display_screen_2.jpg)  
3種類のフォントで文字を表示した例（ESP8684）

---

## 特徴

- ThingPulseライブラリとの高い互換性
- C++クラスからCベースAPIへ変更
- シングルインスタンス設計
- Kconfigによる設定対応
  - I2C / SPI 切り替え
  - ダブルバッファの有効/無効
- デフォルト設定でそのまま動作

---

## ThingPulse版との違い

このコンポーネントは、ThingPulseライブラリをベースにしていますが、以下の点が異なります。

- クラスベースAPIを廃止し、C関数ベースに変更
- インスタンスは1つのみ（グローバル管理）
- コンストラクタを廃止し、代わりに `OLEDDisplay_config()` を追加
- 関数名に `OLEDDisplay_` プレフィックスを付与
- ESP-IDF向けに依存関係や構造を整理
- RESETピンによるリセット機能を追加
- 現在の対応デバイスはSSD1306のみ

描画処理やAPIの基本的な使い方は、ThingPulse版と同じです。

---

## ビルド時オプション（Kconfig）

本コンポーネントは Kconfig に対応しています。

menuconfig の「Component config -> OLED Display」から設定可能です。

主な設定項目：

* 通信方式の選択（I2C / SPI）
* ダブルバッファの有効/無効  
  有効にすると差分描画になりますが、その分バッファ用メモリを消費します。

デフォルトは、「I2C方式、ダブルバッファ有効」に設定されます。

---

## 初期化設定（config）

本ライブラリでは、コンストラクタの代わりに  
`OLEDDisplay_config()` を使用して初期設定を行います。

この関数は `OLEDDisplay_init()` を呼ぶ前に必ず実行する必要があります。

```c
OLEDDisplay_Config config = {
    // パラメータ設定
};
OLEDDisplay_config(&config);
OLEDDisplay_init();
```

### config パラメーター

`OLEDDisplay_Config` 構造体には、ディスプレイ初期化に必要なハードウェア依存パラメータを設定します。

この構造体の内容は、Kconfig のビルド設定（I2C / SPI）に応じて切り替わりますが、  
型名および `OLEDDisplay_config()` のインターフェースは共通です。

各設定パラメーターの詳細および定義は、`OLEDDisplayConfig.h` を参照してください。

※ I2C および SPI のドライバの初期化はこのライブラリでは行いません。  
以下のIDF標準関数等を使用してアプリケーション側で事前に初期化しておく必要があります。

- I2C : `i2c_new_master_bus()`  
- SPI : `spi_master_init_driver()`

---

## 基本的な使い方

初期化は以下の流れで行います。

```c
// I2C の場合
i2c_new_master_bus(&i2c_conf);
// SPI の場合
spi_master_init_driver(&spi_conf);
 :
// 設定
OLEDDisplay_config(&config);
// 初期化
OLEDDisplay_init();
 :
// 描画
OLEDDisplay_drawXXXX(...);
 :
// 反映
OLEDDisplay_display();
```

設定と初期化の後、描画関数で内部バッファに描画し、最後に `OLEDDisplay_display()` で OLED に反映します。

---

## API 一覧

### Initialize functions
```
OLEDDisplay_config
OLEDDisplay_init
OLEDDisplay_end
OLEDDisplay_allocateBuffer
OLEDDisplay_resetDisplay
```

### Drawing functions
```
OLEDDisplay_setColor
OLEDDisplay_getColor
OLEDDisplay_setPixel
OLEDDisplay_setPixelColor
OLEDDisplay_clearPixel
OLEDDisplay_drawLine
OLEDDisplay_drawRect
OLEDDisplay_fillRect
OLEDDisplay_drawCircle
OLEDDisplay_drawCircleQuads
OLEDDisplay_fillCircle
OLEDDisplay_drawTriangle
OLEDDisplay_fillTriangle
OLEDDisplay_drawHorizontalLine
OLEDDisplay_drawVerticalLine
OLEDDisplay_drawProgressBar
OLEDDisplay_drawFastImage
OLEDDisplay_drawXbm
OLEDDisplay_drawIco16x16
```

### Text functions
```
OLEDDisplay_drawString
OLEDDisplay_drawStringf
OLEDDisplay_drawStringMaxWidth
OLEDDisplay_getStringWidth
OLEDDisplay_getStringWidth_len
OLEDDisplay_setTextAlignment
OLEDDisplay_setFont
OLEDDisplay_setFontTableLookupFunction
```

### Display functions
```
OLEDDisplay_displayOn
OLEDDisplay_displayOff
OLEDDisplay_invertDisplay
OLEDDisplay_normalDisplay
OLEDDisplay_setContrast
OLEDDisplay_setBrightness
OLEDDisplay_resetOrientation
OLEDDisplay_flipScreenVertically
OLEDDisplay_mirrorScreen
OLEDDisplay_clear
OLEDDisplay_cls
OLEDDisplay_setLogBuffer
OLEDDisplay_drawLogBuffer
OLEDDisplay_getWidth
OLEDDisplay_getHeight
OLEDDisplay_write_byte
OLEDDisplay_write
OLEDDisplay_display
OLEDDisplay_utf8ascii
```

### Extended functions
```
OLEDDisplay_getBuffer
OLEDDisplay_drawBuffer
```

---

## UI モジュール

UIモジュールについても移植済みですが、現時点では未テストです。  
ビルドは通っていますが、動作確認は行っていません。

---

## ThingPulseライブラリについて

本コンポーネントは、以下のライブラリをベースにしています。

[https://github.com/ThingPulse/esp8266-oled-ssd1306](https://github.com/ThingPulse/esp8266-oled-ssd1306)

APIの詳細な仕様については、上記リポジトリを参照してください。

---

## ライセンス / クレジット

本コンポーネントは ThingPulse のライブラリをベースにしています。
ライセンスは元ライブラリに従います。
