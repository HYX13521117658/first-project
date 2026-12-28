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

四.额外说明
该项目尚存不足：遥控器解析部分尚未验证，并且部分代码验证尚未完善。
















