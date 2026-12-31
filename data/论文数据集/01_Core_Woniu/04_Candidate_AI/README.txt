蜗牛 WIFI 嵌入式生成代码

本目录下的生成文件：
generated_woniu_control.h / generated_woniu_control.c
根据需求文档生成的整机控制逻辑。
涵盖了制水、冲洗、滤芯复位、故障显示、WiFi 状态桥接以及工厂模式的钩子函数（hooks）。
generated_hf_lpt262_at.h / generated_hf_lpt262_at.c
结合《任务说明要求.txt》生成的 HF-LPT262 AT 指令层代码。
涵盖了异步 AT 指令队列、串口（UART）收发中断钩子函数、+OK/+ERR/ERROR 响应解析、+PUTCHAR 指令分发、WiFi 状态解析、数据上报以及 MCU OTA（空中升级）功能。
HF_LPT262_AT接入说明.txt
关于使用新的 AT 指令流程来替换旧的 HEX+TLV 格式 api_canane_wifi_protocol.c 流程的集成说明。

建议的集成顺序：
将 generated_hf_lpt262_at.h 添加到项目的头文件包含路径（include path）中。
将 generated_hf_lpt262_at.c 添加到 BF7807 的 Keil 工程中。
将 WoniuAtPort_t 结构体绑定到 UART3：
RX（接收）中断调用 WoniuAt_RxByte(byte)。
TX（发送）中断调用 WoniuAt_TxIrq()。
在主循环或 10ms 任务中调用 WoniuAt_Task()。

将 WoniuAtCallbacks_t 结构体绑定到现有的业务数据提供端：
水量/滤芯/故障/水流速的上报回调函数。
用于处理滤芯复位和手动冲洗的 APP 指令回调函数。
将 WoniuAtOtaPort_t 结构体绑定到项目的 IAP/FLASH 底层驱动层。
在 AT 模块运行稳定后，逐步弃用旧的 api_canane_wifi_protocol.c 中的发送、接收及 OTA 处理逻辑。

当前编译注意事项：
Keil 命令行已测试通过，但由于以下原因，本机无法完成构建：
未安装 BYD.BF7807AMXX_DFP.1.0.5 设备包。
缺少 ARM Compiler 5 的授权许可。
请在安装 BF7807 设备包并启用 ARM Compiler 5 后，再进行实际的 Keil 编译。