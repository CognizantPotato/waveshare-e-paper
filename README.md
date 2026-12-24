# HTTP image frame firmware

This fork runs an ESP32-S3 and a Waveshare 7.3-inch E (800 × 480) panel. Open [HttpImageRetrieverRunner.ino](HttpImageRetrieverRunner/HttpImageRetrieverRunner.ino) in Arduino IDE. The Waveshare platform examples follow below.

| Panel signal | SCK | MOSI / DIN | CS | DC | RST | BUSY |
|---|---|---|---|---|---|---|
| ESP32-S3 GPIO | 13 | 11 | 10 | 9 | 8 | 7 |

From the repository root, copy the example once and edit the local header with your Wi-Fi credentials, server address and optional API key. Git ignores the local header.

```sh
cd HttpImageRetrieverRunner/src/HttpImageRetriever
cp -n HttpImageRetrieverConfig.example.h HttpImageRetrieverConfig.local.h
cd ../../..
```

The firmware uses plain HTTP. By default, `GET /version` returns JSON such as `{"version": 42}`. Change the unsigned integer when the frame changes. `GET /current-image` returns 192,000 raw panel bytes (two pixels per byte). On the frame’s Olimex ESP32-S3-DevKit-LiPo Rev B, the runner polls the version every 30 seconds with external power and every 10 minutes on battery. Each wake samples the power source before Wi-Fi connects. Plugging in during a battery sleep takes effect at the next wake (up to 10 minutes). Serial output at 9600 baud reports the detected source, estimated cell voltage, warning state, and polling interval.

**While plugged in**, the upper-right corner shows a color-coded battery gauge and an approximate range such as `~65-75%`. The label and battery rim independently choose black or white against the photo, with a one-pixel contrasting outline and no solid background. The fill uses the range midpoint. It is red below 30%, yellow from 30% to below 70%, and green at 70% or above. No setup or calibration is needed for the Adafruit 354 pack. Every 30 seconds the runner checks the estimate. The display moves in five-point steps with a small deadband to reduce flicker. It clears on the next eligible battery redraw. A reading outside 2.8–4.3 V suppresses the estimate.

The estimate starts from voltage alone on boot, or blends in a recent battery reading when USB is connected. Across timer wakes it estimates charge added using the [Adafruit 354’s 4,400 mAh capacity](https://www.adafruit.com/product/354) and the [Olimex Rev B charger’s nominal 100 mA](https://github.com/OLIMEX/ESP32-S3-DevKit-LiPo/blob/main/HARDWARE/ESP32-S3-DevKit-LiPo_Rev_B/ESP32-S3-DevKit-LiPo_Rev_B.pdf). The timer stops adding charge at 4.14 V. Live voltage limits the time correction to five percentage points. A reset or a gap over three minutes between powered samples restarts the estimate from voltage.

The range is a rough guide. Actual charge can fall outside it. The board senses external power and voltage but cannot confirm battery presence, active charging or completion from those readings. The gauge remains visible while plugged in. The top range widens to `~80-100%` because [voltage can plateau before charging finishes](https://www.batteryuniversity.com/article/bu-409-charging-lithium-ion/).

A small red battery symbol appears in the upper-right corner at or below 3.55 V on battery. It clears above 3.70 V or on external power. When the server version, displayed range or warning changes, the runner fetches the latest frame on the first eligible poll and draws it in a single refresh. Full redraws are spaced at least 180 seconds apart across timer wakes, following the [panel guidance](https://www.waveshare.com/wiki/7.3inch_e-Paper_HAT_%28E%29_Manual). If the server is unavailable, the displayed image and icon persist until a successful update.

The ESP32-S3 build assumes the Olimex board’s onboard dividers on GPIO5 (external supply) and GPIO6 (battery). Boards with different wiring need a matching sensing configuration in `src/FramePower` inside the sketch. [Olimex sensing example](https://github.com/OLIMEX/ESP32-S3-DevKit-LiPo/blob/main/SOFTWARE/Arduino/ESP32-S3-DevKit-Lipo-bat-sense/ESP32-S3-DevKit-Lipo-bat-sense.ino)

**Build from the repository root** with Arduino CLI 1.3.1. CI uses the ESP32-S3 Dev Module profile with OPI PSRAM. Verify the module and memory settings on your board before uploading.

```sh
index=https://espressif.github.io/arduino-esp32/package_esp32_index.json
arduino-cli core update-index --additional-urls "$index"
arduino-cli core install esp32:esp32@3.3.7 --additional-urls "$index"
arduino-cli compile --fqbn esp32:esp32:esp32s3:PSRAM=opi HttpImageRetrieverRunner
```

For the standalone panel diagnostic, vendor updates, and the hardware smoke test, see the [maintenance guide](MAINTENANCE.md).

---

# 说明 explain
Development 分支用于存放用户的提交的修改代码，经验证后，我们将移植到主分支中；非常感谢您对我们的支持</br>
The Development branch is used to store the modified code submitted by users. After verification, we will migrate it to the main branch. Thank you very much for your support </br>

# e-Paper  
waveshare electronics</br>
![waveshare_logo.png](waveshare_logo.png)

# 说明 explain
这个开发分支用于存放用户的提交的修改代码，经验证后，我们将移植到主分支中；非常感谢您对我们的支持</br>
This development branch is used to store the changes committed by users. After verification, we will migrate them to the main branch. Thank you very much for your support</br>

随着屏幕越来越多，程序包也越来越大，用户移植相对比较复杂；因此我们决定在保留原有git路径的基础下，新建一个目录用于保存以后的新屏幕或者老屏幕分离出来的代码。</br>
With more and more screens and larger packages, user migration is relatively complex. So we decided to create a directory where we could store any new screen or any code that's split from the old one, while keeping the old git path.</br>

E-paper_Separate_Program 这个文件用于存放每个墨水屏单独的示例代码，用户在使用时仅需在原本的路径下添加 /E-paper_Separate_Program/xxx  (PS: xxx 为对应屏幕名称)</br>
E-paper_Separate_Program This file is used to store the separate example code for each electronic paper. Users only need to add /E-paper_Separate_Program/xxx (PS: xxx is the corresponding screen name) to the original path.</br>

## 中文:  
Jetson Nano、Raspberry Pi、Arduino、STM32例程</br>
* RaspberryPi_JetsonNano  
    > C</br>
    > Python </br>
* Arduino:  
    > Arduino UNO R3 (最新屏幕无该示例代码)</br>
    > Arduino UNO R4</br>
* STM32:  
    > STM32F103ZET6 </br>
    
更多资料请在官网上搜索:  </br>
http://www.waveshare.net</br>


## English:  
Jetson Nano、Raspberry Pi、Arduino、STM32 Demo:  </br>
* RaspberryPi_JetsonNano:  
    > C</br>
    > Python</br>
* Arduino:  
    > Arduino UNO R3 (The latest screen does not have this example code)</br>
    > Arduino UNO R4 </br>
* STM32:  
    > STM32F103ZET6 </br>
    
For more information, please search on the official website:   </br>
https://www.waveshare.com</br>



