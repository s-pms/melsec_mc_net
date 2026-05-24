# 程序整体介绍

- 项目名称：melsec_mc_net
- 开发语言：C 语言
- 支持操作系统：windows/linux
- 测试设备：QJ71E71 网络扩展卡/FX5U

目前实现功能，实现三菱 PLC 通讯类，采用 Qna 兼容 3E 帧协议实现，需要在 PLC 侧先进行以太网模块配置。当前库已支持 Binary 与 ASCII 两种通讯模式。

## 头文件

```c
#include "melsec_mc_bin.h"  //协议提供方法接口
#include "melsec_mc_ascii.h" //ASCII 协议接口（函数前缀为 mc_ascii_）
#include "typedef.h"   //部分类型宏定义
```

说明：

- Binary 模式接口前缀：`mc_`
- ASCII 模式接口前缀：`mc_ascii_`
- 两套接口语义一致（连接、读写、控制），仅协议编码不同

## 三菱 PLC 地址说明

## 连接属性

- network_addr 网络号，通常为 0
- station_addr 网络站号，通常为 0

### PLC 地址分类

类型的代号值（软元件代码，用于区分软元件类型，如：D，R）

| 序号 | 描述               | 地址类型 |
| :--: | :----------------- | -------- |
|  1   | 中间继电器         | M        |
|  2   | 输入继电器         | X        |
|  3   | 输出继电器         | Y        |
|  4   | 数据寄存器         | D        |
|  5   | 链接寄存器         | W        |
|  6   | 锁存继电器         | L        |
|  7   | 报警器             | F        |
|  8   | 边沿继电器         | V        |
|  9   | 链接继电器         | B        |
|  10  | 文件寄存器         | R        |
|  11  | 累计定时器的当前值 | SN       |
|  12  | 累计定时器的触点   | SS       |
|  13  | 累计定时器的线圈   | S        |
|  14  | 文件寄存器 ZR 区   | ZR       |
|  15  | 变址寄存器         | Z        |
|  16  | 定时器的线圈       | TC       |
|  17  | 定时器的触点       | TS       |
|  18  | 定时器的当前值     | TN       |
|  19  | 计数器的当前值     | CN       |
|  20  | 计数器的触点       | CS       |
|  21  | 计数器的线圈       | CC       |

## 实现方法

### 1.连接 PLC 设备

```c
int mc_connect(char* ip_addr, int port, byte network_addr, byte station_addr); //使用前先通过connect通过socket连接到设备，返回socket文件句柄
bool mc_disconnect(int fd);
```

### 2.读取数据

```c
mc_error_code_e mc_read_bool(int fd, const char* address, bool *val);  //读取设备的bool类型的数据
mc_error_code_e mc_read_short(int fd, const char* address, short *val);  //读取设备的short类型的数据
mc_error_code_e mc_read_ushort(int fd, const char* address, ushort *val); //读取设备的ushort类型的数据
mc_error_code_e mc_read_int32(int fd, const char* address, int32 *val);  //读取设备的int32类型的数据
mc_error_code_e mc_read_uint32(int fd, const char* address, uint32 *val); //读取设备的uint32类型的数据
mc_error_code_e mc_read_int64(int fd, const char* address, int64 *val);  //读取设备的int64类型的数据
mc_error_code_e mc_read_uint64(int fd, const char* address, uint64 *val); //读取设备的uint64类型的数据
mc_error_code_e mc_read_float(int fd, const char* address, float *val);  //读取设备的float类型的数据
mc_error_code_e mc_read_double(int fd, const char* address, double *val); ////读取设备的double类型的数据
mc_error_code_e mc_read_string(int fd, const char* address, int length, char **val); //读取设备的字符串数据，成功时返回 NUL 结尾字符串，建议调用 mc_free_string()/mc_free_buffer() 释放
```

### 3.写入数据

```c
mc_error_code_e mc_write_bool(int fd, const char* address, bool val);
mc_error_code_e mc_write_short(int fd, const char* address, short val);
mc_error_code_e mc_write_ushort(int fd, const char* address, ushort val);
mc_error_code_e mc_write_int32(int fd, const char* address, int32 val);
mc_error_code_e mc_write_uint32(int fd, const char* address, uint32 val);
mc_error_code_e mc_write_int64(int fd, const char* address, int64 val);
mc_error_code_e mc_write_uint64(int fd, const char* address, uint64 val);
mc_error_code_e mc_write_float(int fd, const char* address, float val);
mc_error_code_e mc_write_double(int fd, const char* address, double val);
mc_error_code_e mc_write_string(int fd, const char* address, int length, const char *val);
```

### 4.控制方法

```c
mc_error_code_e mc_remote_run(int fd);  //远程Stop操作
mc_error_code_e mc_remote_stop(int fd); //远程Run操作
mc_error_code_e mc_remote_reset(int fd); //远程Reset操作
mc_error_code_e mc_read_plc_type(int fd, char** type); //读取PLC的型号信息，成功时建议调用 mc_free_string()/mc_free_buffer() 释放
void mc_free_buffer(void* buffer); //释放库返回的堆内存，NULL 安全
void mc_free_string(char* value); //释放字符串返回值，NULL 安全
```

### 5.内存所有权与释放

- `mc_read_bool`、`mc_read_short` 以及批量读取接口，都是写入调用方提供的缓冲区，库本身不会为这些输出参数分配内存。
- `mc_read_string`、`mc_ascii_read_string`、`mc_read_plc_type`、`mc_ascii_read_plc_type` 会返回由库内部分配的堆内存。
- 这几类字符串接口在失败时会把输出指针置为 `NULL`；成功时返回由调用方持有的 NUL 结尾字符串。
- 推荐使用 `mc_free_string()` 释放字符串，或使用更通用的 `mc_free_buffer()`。直接调用 `free()` 也兼容，但不推荐作为公开用法。

示例：

```c
char* type = NULL;
if (mc_read_plc_type(fd, &type) == MC_ERROR_CODE_SUCCESS) {
  printf("plc type: %s\n", type);
  mc_free_string(type);
}
```

## ASCII 专章（独立）

本章仅描述 ASCII（3E 帧）相关内容，便于和 Binary 模式对照排查。

### 1. ASCII 与 Binary 报文差异

| 项目 | Binary | ASCII |
| :-- | :-- | :-- |
| 帧类型 | 3E 二进制帧 | 3E ASCII 帧 |
| 传输内容 | 原始字节 | 十六进制字符（以及 bit 场景下 0/1 字符） |
| 公共头长度 | 11 bytes | 22 chars |
| 子头 | `0x50 0x00` | `"5000"` |
| 响应子头 | `0xD0 0x00`（按协议） | `"D000"` |
| 结束码 | 2 bytes | 4 chars |

### 2. ASCII 3E 请求头字段顺序

请求头固定顺序如下（字符位）：

1. 子头：`5000`
2. 网络号：2 字符（如 `00`）
3. PLC 号：`FF`
4. 目标模块 I/O 号：`03FF`
5. 目标模块站号：2 字符（如 `00`）
6. 请求数据长度：4 字符（十六进制，大端表示）
7. 监视定时器：4 字符（如 `0010`）
8. MC 核心命令区（ASCII）

### 3. ASCII 核心命令区字段顺序

批量读（0401）核心区顺序：

1. 命令：`0401`
2. 子命令：`0000`（按字）或 `0001`（按位）
3. 软元件代码：2 字符（示例：`D*`、`M*`）
4. 软元件地址：6 字符（十进制地址补零到 6 位；十六进制地址按 6 位大写十六进制）
5. 点数：4 字符（十六进制）

批量写（1401）核心区顺序：

1. 命令：`1401`
2. 子命令：`0000`（按字）或 `0001`（按位）
3. 软元件代码：2 字符
4. 软元件地址：6 字符
5. 点数：4 字符
6. 写入数据区

### 4. ASCII 字数据字节序说明（重点）

对 word 数据（short/ushort/int32/uint32/int64/uint64/float/double/string）在 ASCII 编码时，需要按“每个 16 位字高字节在前”进行编码。

示例（float `12.375f`）：

1. 内存字节（小端）：`00 00 46 41`
2. 按 16 位字交换后编码：`00 00 41 46`
3. ASCII 数据区：`00004146`

若不做该处理，第三方工具读取时会出现数值异常。

### 5. 已验证报文样例（ASCII）

写 bool（`M100 = 1`）请求：

```text
500000FF03FF000019001014010001M*00010000011
```

读 int32（`D110`, 点数 2）请求：

```text
500000FF03FF000018001004010000D*0001100002
```

写 double（`D140`, 点数 4）请求样例：

```text
500000FF03FF000028001014010000D*0001400004ADFA5C6D454A9340
```

### 6. 远程控制指令说明

远程运行/停止/复位/读 PLC 型号属于“非批量读写”命令，虽然同样走 ASCII 3E 帧，但目标设备可能因以下原因不返回响应：

1. 仿真器未实现该命令
2. PLC 侧未开启远程控制权限
3. 当前 CPU 模式或保护参数限制

建议先用批量读写链路确认通信，再验证远程控制类命令。

### 7. Binary vs ASCII 一一对照示例（D140 写 double）

以下示例用于联调时快速核对同一业务在两种协议下的完整请求帧。

业务语义：

1. 地址：`D140`
2. 类型：`double`
3. 值：`1234.5678`
4. 点数：`4`（double 占 4 个 word）

数据区（内存字节，小端）示例：

```text
AD FA 5C 6D 45 4A 93 40
```

Binary 完整请求帧（十六进制字节流）：

```text
50 00 00 FF FF 03 00 16 00 0A 00 01 14 00 00 8C 00 00 A8 04 00 AD FA 5C 6D 45 4A 93 40
```

ASCII 完整请求帧（字符流）：

```text
500000FF03FF000028001014010000D*0001400004ADFA5C6D454A9340
```

字段对照（核心区）：

1. 命令：Binary `01 14` <-> ASCII `1401`
2. 子命令（按字）：Binary `00 00` <-> ASCII `0000`
3. 软元件：Binary `D140` 通过 `A8 + 地址字节` 表示 <-> ASCII `D*000140`
4. 点数：Binary `04 00` <-> ASCII `0004`
5. 数据：Binary 原始字节 <-> ASCII 十六进制字符

注意：

1. 对于 word 数据，ASCII 路径需按“每个 16 位字高字节在前”进行编码。
2. 若第三方工具读值异常，优先核对数据区每个 word 内部字节顺序。

### 8. Binary vs ASCII 一一对照示例（D130 写 float）

以下示例与上一节 double 对照配套，用于核对 2 word 浮点写入。

业务语义：

1. 地址：`D130`
2. 类型：`float`
3. 值：`12.375f`
4. 点数：`2`（float 占 2 个 word）

数据区（内存字节，小端）示例：

```text
00 00 46 41
```

Binary 完整请求帧（十六进制字节流）：

```text
50 00 00 FF FF 03 00 10 00 0A 00 01 14 00 00 82 00 00 A8 02 00 00 00 46 41
```

ASCII 完整请求帧（字符流）：

```text
500000FF03FF000020001014010000D*000130000200004641
```

字段对照（核心区）：

1. 命令：Binary `01 14` <-> ASCII `1401`
2. 子命令（按字）：Binary `00 00` <-> ASCII `0000`
3. 软元件：Binary `D130` 通过 `A8 + 地址字节` 表示 <-> ASCII `D*000130`
4. 点数：Binary `02 00` <-> ASCII `0002`
5. 数据：Binary 原始字节 <-> ASCII 十六进制字符

## 使用样例

完整样例参见代码中**main.c**文件，如下提供主要代码和使用方法：

_读取地址，格式为"**M100**","**D100**","**W1A0**"_

```c
#ifdef _WIN32
#include <WinSock2.h>
#endif
#include <stdio.h>
#include <stdlib.h>
#pragma warning(disable : 4996)

#define GET_RESULT(ret)  { if (!ret) failed_count++; }

// #define USE_SO
#ifndef USE_SO
#include "melsec_mc_bin.h"
#include "melsec_mc_ascii.h"
#endif

#ifdef USE_SO
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <errno.h>
#include <arpa/inet.h>
#include <memory.h>
#include <dlfcn.h>
#include <ctype.h>
#include <time.h>
#include <stdbool.h>

#include "typedef.h"

typedef bool (*pmc_mc_connect)(char *ip_addr, int port, byte network_addr, byte station_addr);
typedef bool (*pmc_mc_disconnect)(int fd);

typedef mc_error_code_e (*pmc_write_bool)(int fd, const char *address, bool val); // write
typedef mc_error_code_e (*pmc_write_short)(int fd, const char *address, short val);
typedef mc_error_code_e (*pmc_write_ushort)(int fd, const char *address, ushort val);
typedef mc_error_code_e (*pmc_write_int32)(int fd, const char *address, int32 val);
typedef mc_error_code_e (*pmc_write_uint32)(int fd, const char *address, uint32 val);
typedef mc_error_code_e (*pmc_write_int64)(int fd, const char *address, int64 val);
typedef mc_error_code_e (*pmc_write_uint64)(int fd, const char *address, uint64 val);
typedef mc_error_code_e (*pmc_write_float)(int fd, const char *address, float val);
typedef mc_error_code_e (*pmc_write_double)(int fd, const char *address, double val);
typedef mc_error_code_e (*pmc_write_string)(int fd, const char *address, int length, const char *val);

typedef mc_error_code_e (*pmc_read_bool)(int fd, const char *address, bool *val); // read
typedef mc_error_code_e (*pmc_read_short)(int fd, const char *address, short *val);
typedef mc_error_code_e (*pmc_read_ushort)(int fd, const char *address, ushort *val);
typedef mc_error_code_e (*pmc_read_int32)(int fd, const char *address, int32 *val);
typedef mc_error_code_e (*pmc_read_uint32)(int fd, const char *address, uint32 *val);
typedef mc_error_code_e (*pmc_read_int64)(int fd, const char *address, int64 *val);
typedef mc_error_code_e (*pmc_read_uint64)(int fd, const char *address, uint64 *val);
typedef mc_error_code_e (*pmc_read_float)(int fd, const char *address, float *val);
typedef mc_error_code_e (*pmc_read_double)(int fd, const char *address, double *val);
typedef mc_error_code_e (*pmc_read_string)(int fd, const char *address, int length, char **val);
typedef void (*pmc_mc_free_buffer)(void *buffer);
typedef void (*pmc_mc_free_string)(char *value);

pmc_mc_connect mc_connect;
pmc_mc_disconnect mc_disconnect;

pmc_write_bool mc_write_bool;
pmc_write_short mc_write_short;
pmc_write_ushort mc_write_ushort;
pmc_write_int32 mc_write_int32;
pmc_write_uint32 mc_write_uint32;
pmc_write_int64 mc_write_int64;
pmc_write_uint64 mc_write_uint64;
pmc_write_float mc_write_float;
pmc_write_double mc_write_double;
pmc_write_string mc_write_string;

pmc_read_bool mc_read_bool;
pmc_read_short mc_read_short;
pmc_read_ushort mc_read_ushort;
pmc_read_int32 mc_read_int32;
pmc_read_uint32 mc_read_uint32;
pmc_read_int64 mc_read_int64;
pmc_read_uint64 mc_read_uint64;
pmc_read_float mc_read_float;
pmc_read_double mc_read_double;
pmc_read_string mc_read_string;
pmc_mc_free_buffer mc_free_buffer;
pmc_mc_free_string mc_free_string;

void libso_fun(char *szdllpath)
{
 void *handle_so;
 handle_so = dlopen(szdllpath, RTLD_NOW);
 if (!handle_so)
 {
  printf("%s\n", dlerror());
 }

 mc_connect = (pmc_mc_connect)dlsym(handle_so, "mc_connect");
 mc_disconnect = (pmc_mc_disconnect)dlsym(handle_so, "mc_disconnect");

 mc_write_bool = (pmc_write_bool)dlsym(handle_so, "mc_write_bool");
 mc_write_short = (pmc_write_short)dlsym(handle_so, "mc_write_short");
 mc_write_ushort = (pmc_write_ushort)dlsym(handle_so, "mc_write_ushort");
 mc_write_int32 = (pmc_write_int32)dlsym(handle_so, "mc_write_int32");
 mc_write_uint32 = (pmc_write_uint32)dlsym(handle_so, "mc_write_uint32");
 mc_write_int64 = (pmc_write_int64)dlsym(handle_so, "mc_write_int64");
 mc_write_uint64 = (pmc_write_uint64)dlsym(handle_so, "mc_write_uint64");
 mc_write_float = (pmc_write_float)dlsym(handle_so, "mc_write_float");
 mc_write_double = (pmc_write_double)dlsym(handle_so, "mc_write_double");
 mc_write_string = (pmc_write_string)dlsym(handle_so, "mc_write_string");

 mc_read_bool = (pmc_read_bool)dlsym(handle_so, "mc_read_bool");
 mc_read_short = (pmc_read_short)dlsym(handle_so, "mc_read_short");
 mc_read_ushort = (pmc_read_ushort)dlsym(handle_so, "mc_read_ushort");
 mc_read_int32 = (pmc_read_int32)dlsym(handle_so, "mc_read_int32");
 mc_read_uint32 = (pmc_read_uint32)dlsym(handle_so, "mc_read_uint32");
 mc_read_int64 = (pmc_read_int64)dlsym(handle_so, "mc_read_int64");
 mc_read_uint64 = (pmc_read_uint64)dlsym(handle_so, "mc_read_uint64");
 mc_read_float = (pmc_read_float)dlsym(handle_so, "mc_read_float");
 mc_read_double = (pmc_read_double)dlsym(handle_so, "mc_read_double");
 mc_read_string = (pmc_read_string)dlsym(handle_so, "mc_read_string");
 mc_free_buffer = (pmc_mc_free_buffer)dlsym(handle_so, "mc_free_buffer");
 mc_free_string = (pmc_mc_free_string)dlsym(handle_so, "mc_free_string");
 return;
}
#endif

int main(int argc, char **argv)
{
#ifdef _WIN32
 WSADATA wsa;
 if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0)
 {
  return -1;
 }
#endif

#ifdef USE_SO
 char szdllpath[1024];
 strcpy(szdllpath, "../melsec_mc_net.so");
 libso_fun(szdllpath);
#endif

 char *plc_ip = "192.168.122.148";
 int plc_port = 6001;
 if (argc > 1)
 {
  plc_ip = argv[1];
  plc_port = atoi(argv[2]);
 }
 int fd = mc_connect(plc_ip, plc_port, 0, 0);
 if (fd < 0)
  goto label_end;

 mc_error_code_e ret = MC_ERROR_CODE_FAILED;

#if false
 char* type = NULL;
 ret = mc_read_plc_type(fd, &type);
 printf("plc type: %s\n", type);
 mc_free_string(type);
#endif

 const int TEST_COUNT = 5000;
 const int TEST_SLEEP_TIME = 200;
 int failed_count = 0;

 for (int i = 0; i < TEST_COUNT; i++)
 {
  printf("==============Test count: %d==============\n", i + 1);
  bool all_success = false;
  //////////////////////////////////////////////////////////////////////////
  bool val = true;
  ret = mc_write_bool(fd, "X1", val);
  printf("Write\t X1 \tbool:\t %d, \tret: %d\n", val, ret);
  GET_RESULT(ret);

  val = false;
  ret = mc_read_bool(fd, "x1", &val);
  printf("Read\t X1 \tbool:\t %d\n", val);
  GET_RESULT(ret);

  //////////////////////////////////////////////////////////////////////////
  short w_s_val = 23;
  ret = mc_write_short(fd, "D100", w_s_val);
  printf("Write\t D100 \tshort:\t %d, \tret: %d\n", w_s_val, ret);
  GET_RESULT(ret);

  short s_val = 0;
  ret = mc_read_short(fd, "D100", &s_val);
  printf("Read\t D100 \tshort:\t %d\n", s_val);
  GET_RESULT(ret);

  //////////////////////////////////////////////////////////////////////////
  ushort w_us_val = 255;
  ret = mc_write_ushort(fd, "D100", w_us_val);
  printf("Write\t D100 \tushort:\t %d, \tret: %d\n", w_us_val, ret);
  GET_RESULT(ret);

  ushort us_val = 0;
  ret = mc_read_ushort(fd, "D100", &us_val);
  printf("Read\t D100 \tushort:\t %d\n", us_val);
  GET_RESULT(ret);

  //////////////////////////////////////////////////////////////////////////
  int32 w_i_val = 12345;
  ret = mc_write_int32(fd, "D100", w_i_val);
  printf("Write\t D100 \tint32:\t %d, \tret: %d\n", w_i_val, ret);
  GET_RESULT(ret);

  int i_val = 0;
  ret = mc_read_int32(fd, "D100", &i_val);
  printf("Read\t D100 \tint32:\t %d\n", i_val);
  GET_RESULT(ret);

  //////////////////////////////////////////////////////////////////////////
  uint32 w_ui_val = 22345;
  ret = mc_write_uint32(fd, "D100", w_ui_val);
  printf("Write\t D100 \tuint32:\t %d, \tret: %d\n", w_ui_val, ret);
  GET_RESULT(ret);

  uint32 ui_val = 0;
  ret = mc_read_uint32(fd, "D100", &ui_val);
  printf("Read\t D100 \tuint32:\t %d\n", ui_val);
  GET_RESULT(ret);

  //////////////////////////////////////////////////////////////////////////
  int64 w_i64_val = 333334554;
  ret = mc_write_int64(fd, "D100", w_i64_val);
  printf("Write\t D100 \tuint64:\t %lld, \tret: %d\n", w_i64_val, ret);
  GET_RESULT(ret);

  int64 i64_val = 0;
  ret = mc_read_int64(fd, "D100", &i64_val);
  printf("Read\t D100 \tint64:\t %lld\n", i64_val);
  GET_RESULT(ret);

  //////////////////////////////////////////////////////////////////////////
  uint64 w_ui64_val = 4333334554;
  ret = mc_write_uint64(fd, "D100", w_ui64_val);
  printf("Write\t D100 \tuint64:\t %lld, \tret: %d\n", w_ui64_val, ret);
  GET_RESULT(ret);

  int64 ui64_val = 0;
  ret = mc_read_uint64(fd, "D100", &ui64_val);
  printf("Read\t D100 \tuint64:\t %lld\n", ui64_val);
  GET_RESULT(ret);

  //////////////////////////////////////////////////////////////////////////
  float w_f_val = 32.454f;
  ret = mc_write_float(fd, "D100", w_f_val);
  printf("Write\t D100 \tfloat:\t %f, \tret: %d\n", w_f_val, ret);
  GET_RESULT(ret);

  float f_val = 0;
  ret = mc_read_float(fd, "D100", &f_val);
  printf("Read\t D100 \tfloat:\t %f\n", f_val);
  GET_RESULT(ret);

  //////////////////////////////////////////////////////////////////////////
  double w_d_val = 12345.6789;
  ret = mc_write_double(fd, "D100", w_d_val);
  printf("Write\t D100 \tdouble:\t %lf, \tret: %d\n", w_d_val, ret);
  GET_RESULT(ret);

  double d_val = 0;
  ret = mc_read_double(fd, "D100", &d_val);
  printf("Read\t D100 \tdouble:\t %lf\n", d_val);
  GET_RESULT(ret);

  //////////////////////////////////////////////////////////////////////////
  const char sz_write[] = "wqliceman@gmail.com";
  int length = sizeof(sz_write) / sizeof(sz_write[0]);
  ret = mc_write_string(fd, "D100", length, sz_write);
  printf("Write\t D100 \tstring:\t %s, \tret: %d\n", sz_write, ret);
  GET_RESULT(ret);

  char *str_val = NULL;
  ret = mc_read_string(fd, "D100", length, &str_val);
  printf("Read\t D100 \tstring:\t %s\n", str_val);
  mc_free_string(str_val);
  GET_RESULT(ret);

#ifdef _WIN32
  Sleep(TEST_SLEEP_TIME);
#else
  usleep(TEST_SLEEP_TIME * 1000);
#endif
 }

 printf("All Failed count: %d\n", failed_count);

 // mc_remote_run(fd);
 // mc_remote_stop(fd);
 // mc_remote_reset(fd);
 mc_disconnect(fd);

label_end:
#ifdef _WIN32
 WSACleanup();
#else
 ;
#endif
}

```
