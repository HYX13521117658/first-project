一、项目功能
  本工程基于 STM32H723 搭建电控基础框架，目前已实现：
     BSP 层封装：串口，CAN，IMU ，INS,LED，蜂鸣器等底层外设驱动
     姿态角解算
     DR16 遥控器 DBUS 协议解析（摇杆、拨杆数据）
     电机 CAN 通信驱动（达妙 DM-J4310P，MIT 模式）
     自由RTOS 任务框架
     
二.项目目录
project1/
├── BSP/
│   ├── Inc/
│   │   ├── bap_dbus.h          # DBUS 遥控器接收驱动声明
│   │   ├── bsp_buzzer.h        # 蜂鸣器驱动声明
│   │   ├── bsp_can.h           # CAN/FDCAN 收发驱动声明
│   │   ├── bsp_imu.h           # BMI088 惯性传感器驱动声明
│   │   ├── bsp_ins.h           # Mahony 姿态解算声明
│   │   ├── bsp_led.h           # LED 驱动声明
│   │   ├── bsp_motor.h         # 达妙电机 MIT 控制驱动声明
│   │   └── bsp_uart.h          # 串口驱动声明
│   └── Src/
│       ├── bsp_buzzer.c
│       ├── bsp_can.c
│       ├── bsp_dbus.c         
│       ├── bsp_imu.c           
│       ├── bsp_ins.c        
│       ├── bsp_led.c
│       ├── bsp_motor.c         
│       └── bsp_uart.c         
├── Core/
│   ├── Inc/
│   │   ├── dma.h
│   │   ├── fdcan.h
│   │   ├── FreeRTOSConfig.h    
│   │   ├── gpio.h
│   │   ├── main.h
│   │   ├── spi.h
│   │   ├── stm32h7xx_hal_conf.h
│   │   ├── stm32h7xx_it.h
│   │   ├── tim.h
│   │   └── usart.h
│   └── Src/
│       ├── dma.c
│       ├── fdcan.c            
│       ├── freertos.c         
│       ├── gpio.c
│       ├── main.c              
│       ├── spi.c               
│       ├── stm32h7xx_hal_msp.c
│       ├── stm32h7xx_hal_timebase_tim.c
│       ├── stm32h7xx_it.c      
│       ├── syscalls.c
│       ├── sysmem.c
│       ├── system_stm32h7xx.c
│       ├── tim.c
│       └── usart.c          
├── cmake/
│   ├── gcc-arm-none-eabi.cmake
│   ├── starm-clang.cmake
│   └── stm32cubemx/
│       └── CMakeLists.txt     
├── .gitignore                 
├── .mxproject                  
├── CMakeLists.txt             
├── CMakePresets.json           
├── project1.ioc            
├── startup_stm32h723xx.s       
└── STM32H723xG_flash.ld       

三.项目说明
项目	                                               配置
操作系统	                                          Windows
开发工具                                         CLion 2026.2.2
目标芯片	                                      STM32H723VGT6
开发板	                                     达妙 DM-MC-Board02
图形化配置	                                       STM32CubeMX 
编译器	                         STM32CubeCLT 1.22.0 中的 arm-none-eabi-gcc 14.3.1
构建工具	                                        CMake
调试/烧录工具	                                     ST-LINK  
调试接口	                  SWD：PA13（SWDIO）、PA14（SWCLK）、GND、3.3V

四.测试记录
1. LED 与蜂鸣器
- 测试方式：上电运行主程序，观察板载 LED 与蜂鸣器；
- 结果：LED 按预设逻辑闪烁，蜂鸣器正常鸣响，GPIO 输出正常。
 2. 串口通信
- 测试方式：主控通过串口向上位机发送调试信息；
- 结果：上位机正常收到串口打印数据，串口配置正确。

3. CAN 电机通信
- 测试方式：主控通过 CAN 发送控制帧，电机回传反馈帧；
- 结果：电机反馈的速度、角度、电流数据解析正常，控制指令可响应。
- 
- 4. IMU 角速度与加速度数据获取
- 传感器：BMI088，SPI 接口；
- 输出数据：陀螺仪三轴角速度（gx / gy / gz）、加速度计三轴加速度（ax / ay / az）；
- 测试结果：串口/上位机可正常读取，静止时数据在零点附近，转动板子时对应轴数据明显变化。

5. 姿态角解算（Mahony 融合）
- 输入：陀螺仪角速度 + 加速度计加速度；
- 输出：Pitch（俯仰角）、Roll（横滚角）、Yaw（偏航角）；
- 测试结果：姿态角随开发板转动实时更新，无明显发散与跳变。

四.额外说明
该项目尚存不足：遥控器解析部分尚未验证，并且部分代码验证尚未完善。
















