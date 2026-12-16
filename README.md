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

The firmware uses plain HTTP. By default, `GET /version` returns JSON such as `{"version": 42}`. Change the unsigned integer when the frame changes. `GET /current-image` returns 192,000 raw panel bytes (two pixels per byte). On a timer wake the runner checks the version, redraws on a change, and schedules the next check on a ten-minute cycle. Serial output is at 9600 baud.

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



