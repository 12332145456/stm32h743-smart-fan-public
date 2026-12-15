# STM32H743 智能风扇控制系统

基于 STM32H743VIT6 的智能风扇工程，包含距离检测、PWM 调速、舵机摆头和 OLED 显示。根目录是原始 CubeMX 工程，`智能风扇控制系统_H743VIT6/` 是智能风扇工程；建议先使用后者。

## 在自己的电脑上运行

1. 安装 Git 和 [Keil MDK](https://www.keil.arm.com/mdk5/)，在 Pack Installer 安装 STM32H7 系列器件支持包和 ARM Compiler 6。
2. 执行 `git clone https://github.com/12332145456/stm32h743-smart-fan-public.git`，或通过 GitHub 的 Code → Download ZIP 下载并解压到英文路径。
3. 打开 Keil，选择 Project → Open Project，打开 `智能风扇控制系统_H743VIT6/MDK-ARM/SmartFan.uvprojx`。如提示缺少器件包或编译器，请安装并在工程选项中选择对应版本。
4. 选择 SmartFan 目标并点击 Build。若找不到头文件，在 Options for Target → C/C++ → Include Paths 检查 `../Core/Inc`、`../Drivers/STM32H7xx_HAL_Driver/Inc`、`../Drivers/CMSIS/Device/ST/STM32H7xx/Include` 和 `../Drivers/CMSIS/Include`。
5. 用 ST-LINK 连接板卡的 SWDIO、SWCLK、GND 和目标电压参考，选择正确调试器与芯片，点击 Download。首次上电前检查供电和接线。

## 硬件迁移与排查

目标芯片为 STM32H743VIT6。外设型号、引脚表、电源和调试步骤见 [工程说明](智能风扇控制系统_H743VIT6/README.md)。不同开发板应检查芯片封装、时钟、引脚复用、电压和电机驱动电流；更改引脚时同步检查 `Core/Inc/main.h`、`Core/Src/main.c`、`stm32h7xx_hal_msp.c` 和中断文件，然后重新编译。电机和舵机需合适的外部供电并共地，不能由 MCU 引脚直接驱动。

无法下载时检查驱动、SWD 接线和目标电压；OLED 无显示时检查 I2C 线路、地址及供电；驱动电机时复位则检查电源余量、共地和去耦。

## 授权

本项目原创代码按 MIT 许可证提供。第三方代码、芯片厂商库及其附带文件遵循各自的许可证和版权声明。
