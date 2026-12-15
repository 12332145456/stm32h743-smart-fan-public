# 基于 STM32 的智能风扇模拟控制系统（STM32H743VIT6）

题目二课程大作业实现。核心功能：超声波检测人体距离 → 按距离分档调速（直流减速电机 + 扇叶）＋ 舵机左右摆头 ＋ OLED 实时显示，
实现“人来风转、人走风停、越近风越大”；自选功能只做一项——按键调速（K+ / K- 手动加减档，MODE 键回到自动）。

## 一、工程结构

```
智能风扇控制系统_H743VIT6
├─ Core
│  ├─ Inc   main.h  bsp_time.h  hcsr04.h  servo.h  fan_motor.h  key.h  app_fan.h
│  │        oled_app.h  oled_ssd1306.h  oled_font.h  stm32h7xx_hal_conf.h  stm32h7xx_it.h
│  └─ Src   main.c  stm32h7xx_hal_msp.c  stm32h7xx_it.c  system_stm32h7xx.c
│           stm32h7xx_hal_timebase_tim.c
│           bsp_time.c  hcsr04.c  servo.c  fan_motor.c  key.c  app_fan.c
│           oled_app.c  oled_ssd1306.c
├─ Drivers        CMSIS + STM32H7xx_HAL_Driver（沿用实验板工程）
├─ MDK-ARM        SmartFan.uvprojx  startup_stm32h743xx.s
└─ Docs           设计报告 .docx/.pdf，svg/ 下为报告插图（png + svg 源）
```

分层：HAL 库 → 板级驱动（bsp_time / hcsr04 / servo / fan_motor / key / oled_ssd1306）→ 应用层 app_fan。
应用层不直接操作寄存器，更换引脚只需改 main.h 的宏与对应 MspInit。

## 二、主要功能

| 功能 | 说明 |
| --- | --- |
| 距离检测 | HC-SR04，EXTI1 双边沿 + DWT 计时，60ms 一次；5 点中值 + 一阶低通（0.7/0.3） |
| 距离分档 | <40cm→4 档 100%；40~70→3 档 75%；70~100→2 档 50%；100~130→1 档 28%；>130cm 视为无人 |
| 回差防抖 | 4cm 迟滞，避免站在分界线上时档位来回切换 |
| 人来风转 / 人走风停 | 距离 ≤130cm 进入 RUN 送风；>130cm 回到 IDLE，占空比清零并拉低 STBY |
| 风机调速 | TIM1_CH1 20kHz PWM → TB6612FNG（PWMA/AIN1/AIN2/STBY），千分比占空比 |
| 摆头 | TIM2_CH1 50Hz，500~2500μs 对应 0~180°；区间 40°~140°，步长 (1+档位)°/20ms，待机回中 90° |
| 状态机 | 仅 IDLE / RUN 两态，逻辑简单、便于逐条验证 |
| 按键调速（自选） | K+(PC0)／K-(PC2) 在 1~4 档加减并切到 MANUAL；MODE(PC3) 在 AUTO/MANUAL 间切换 |
| 显示 | SSD1306 128×64，I2C4，4 行×16 字符，200ms 刷新，整行定长重绘 |

## 三、接线表（与报告表 3-2 一致）

| 功能 | 信号 | STM32 引脚 | 模式 | 备注 |
| --- | --- | --- | --- | --- |
| OLED | SCL / SDA | PD12 / PD13 | I2C4 复用开漏 | 4.7kΩ 上拉，地址 0x3C |
| 超声波 | Trig | PB2 | 推挽输出 | 12μs 高脉冲 |
| 超声波 | Echo | PB1 | EXTI1 双边沿 | 5V 电平，建议 1k/2k 分压 |
| 舵机 | PWM | PA0 | TIM2_CH1 | 50Hz，橙线接此脚 |
| TB6612 | PWMA | PA8 | TIM1_CH1 | 20kHz |
| TB6612 | AIN1 / AIN2 | PA2 / PA1 | 推挽输出 | 1/0 单向送风 |
| TB6612 | STBY | PE1 | 推挽输出 | 高电平使能 |
| 按键 | K+ / K- / MODE | PC0 / PC2 / PC3 | 输入上拉 | 另一端接 GND，低有效 |

电源：用 **DC-DC 降压模块**（丝印 `Input voltage: 6V–30V`，输出 5V / 3.3V / GND）供电——5V 供舵机、TB6612 的 VM、
HC-SR04，3.3V 供 MCU、OLED 与逻辑；输入侧接 5～12V 适配器，**所有 GND 必须共地**。
舵机与直流减速电机电源入口各并 470μF + 0.1μF 去耦，否则启动瞬间会把 MCU 拉复位。
实物在 830 孔面包板上用杜邦线搭接。

## 四、编译与下载

1. 用 Keil MDK（ARM Compiler 6）打开 `MDK-ARM/SmartFan.uvprojx`，Target 已配置为 STM32H743VITx。
2. 编译前确认 `Options for Target → C/C++ → Include Paths` 含 `../Core/Inc`、`../Drivers/STM32H7xx_HAL_Driver/Inc`、
   `../Drivers/CMSIS/Device/ST/STM32H7xx/Include`、`../Drivers/CMSIS/Include`（已预置）。
3. 下载后 OLED 应显示四行信息；上电默认 AUTO 模式，按 K+/K- 可手动固定档位，按 MODE 回到自动。

> 说明：本工程由实验板 H743 工程裁剪而来，未附带 .ioc 文件；外设初始化全部写在 `main.c` 与 `stm32h7xx_hal_msp.c` 中，
> 不需要 CubeMX 重新生成，改动引脚时同步修改 `main.h` 宏、`stm32h7xx_hal_msp.c` 与 `stm32h7xx_it.c` 即可。

## 五、调试要点（踩坑记录）

- **OLED 不亮**：I2C4 的 PD12/PD13 复用配置与 I2C4 时钟要使能（`HAL_I2C_MspInit`）。
- **距离恒为 0**：EXTI1 必须配置双边沿，中断里按电平判断上升/下降沿。
- **一摆头就复位**：舵机必须独立 5V 供电并共地。
- **电机啸叫**：PWM 低于 20kHz 会听到啸叫，ARR 取 11999（20kHz）。
- **DWT 计时**：CPU 主频 240MHz，1μs = 240 个周期，`SystemCoreClock` 即 HCLK，无需手动改系数。

## 六、报告

课程设计报告未包含在公开版本中，接线和操作要点见本说明。
