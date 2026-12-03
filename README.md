# ec-round2-260431305
# 1.开发环境概述
  本项目基于STM32F103C8T6核心板开发，采用STM32CubeMX生成底层代码，结合CMake构建系统与GCC交叉编译工具链进行开发与调试。
  
## 2.硬件环境（MCU&接线）

  * **主控芯片**：STM32F103C8T6(ARM Cortex——M3）
  * 
  * **下载调试器**：ST-link v2
  * 
  * **接线说明**：
  * **底座 (Base)** | PA6 | TIM3_CH1 | 外部独立 5V 供电，共地 
 **肩部 (Shoulder)**| PA7 | TIM3_CH2 | 外部独立 5V 供电，共地 
 **肘部 (Elbow)** | PB0 | TIM3_CH3 | 外部独立 5V 供电，共地 
 **夹爪 (Gripper)** | PB1 | TIM3_CH4 | 外部独立 5V 供电，共地 
 **USB 通信** | PA11 (DM), PA12 (DP) | USB_OTG_FS / USB_FS | 用于 CDC 虚拟串口或 Custom HID 
 **按键 (Key)** | PA0 | GPIO_Input (Pull-up) | 按下为低电平 
 **LED 指示灯** | PA3 | GPIO_Output | 低
 *
## 3.软件工具链与构建环境（Debug/Release)

   * 本项目采用VScode及以下工具链进行编译与调试：
    
  * **码生成工具**：STM32CubeMX(V6.X)
  * 
  * **构建系统**：CMake（v3.x及以上）
  * 
  * **交叉编译器**:GNU Arm Embedded Toolchain(GCCarm-none-aebi)
  * 
  * **集成开发环境**：Visual Studio Code（配合STM32Cube for VSCode插件）
  *
  * **烧录与调试服务**：STM32CubeProgrammer/ST-LINK GBD Server
  * 
### 3.1构建说明（如何编译）

  1.确保已安装CMake和GCC工具链，并已加入系统环境变量‘path'.
  
  2.在VS Code中打开本项目根录。
  
  3.**Debug模式编译**：
  
   * 点击底部状态栏的生成按钮，编译生成的elf和hex文件存放于’build/Debug/目录下。
   * 
  4.Release模式编译：

   * 在CMake工具扩展中，将构建体改为Release。
   * 
   * 重新点击Build，生成优化后的代码，存放于build/Release/目录下。
   * 
 ###*采购清单
     *STM32 F103 C8T6核心板 1  28.8
*机械臂支架 21.0
*四个sg90 共46.8
*一个MG90 7.0
*一个MPU6050模块 14.8
*一个5V锂电池组 31.8
*一个st link 调试器 25.6
###供电与接口安全检查
<img width="1650" height="1080" alt="654ac82e770986a6951ca57fd94ddf78" src="https://github.com/user-attachments/assets/c98940fb-7652-4a56-be5a-e54b64911ee2" />
<img width="2200" height="1440" alt="85200ab9cbba29043153dbbea45f5653" src="https://github.com/user-attachments/assets/dbece54a-88a0-496c-b707-57fcbae580fb" />
<img width="2200" height="1440" alt="5efcaaf34ecd243dce50a85d886927f8" src="https://github.com/user-attachments/assets/f627e783-fb1f-44ed-8587-993dacee3717" />

*舵机独立供电
#主控板通过usb接口Type-C取电，vbus输入5v，排针引出 5V 与 3V3
*经稳压器转3.3V或直通排针5V
*5V 可作外部输入也可作输出（取决于跳帽/稳压器方向）
*本板使用LDO稳压，压差为1.7V
*LDO经典规格为1A，US规范上限为500mA 
*启用的tim3通道与led引脚均没有5V容忍，无电平转换芯片，为直出排针
*主控输出 3.3V，多数舵机信号阈值可接受 3.3V； 长线建议串 100Ω 左右电阻 抑制振铃，本板 未预留串阻 ，需外接或杜* 邦线上加

*ST-Link 的 3.3V 只作参考电平， 主控由板载电源供电 ，避免双电源对冲； 不建议带电插拔 ，拔插前先断电或用复位
*本板无舵机侧保护器件 。规避措施：独立舵机电源侧加 保险丝 + 大电容（如 470µF）+ TVS/续流二极管 ，主控与舵机之*间加共地与串阻
*先接地线 → 舵机上电 → 主控上电 ；断电顺序相反。测量点：先量 3V3 对 GND 电压（应 3.3V±5%），再量 5V 对 GND，*最后确认舵机电源电压
