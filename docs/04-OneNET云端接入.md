# 04 · OneNET 云端接入

> 卡在「连不上」或「收不到下行」的人，直接看第三节的排查表。

---

## 一、平台侧准备

1. 登录 [OneNET 控制台](https://open.iot.10086.cn/)，创建**产品**：
   - 协议：`MQTT`
   - 接入方式：`设备密钥`（不要选"一型一密"，会增加复杂度）
   - 数据格式：`JSON`（透传也行，但物模型更省事）
2. 在产品下**创建设备**，记下三个值：
   - 产品 ID（`pid`）
   - 设备名称（`dev`）
   - 设备密钥 / Authinfo（`pass`）
3. 在「物模型」里按需添加数据流（也可以不建，OneNET 会自动创建）。

---

## 二、三个关键常量

```c
/* ONENET.h */
#define ONENET_WIFI_SSID   "your_ssid"
#define ONENET_WIFI_PWD    "your_password"

#define ONENET_MQTT_HOST   "mqtts.heclouds.com"   /* 加密版是 1883 → 用 1883 明文 */
#define ONENET_MQTT_PORT   1883
#define ONENET_MQTT_CLIENT "dev1_DHT11"           /* 客户端 ID，建议 = 设备名 */
#define ONENET_MQTT_USER   "EAE3i54VYN"           /* 产品 ID */
#define ONENET_MQTT_PASS   "version=2018&..."     /* 设备密钥 */

#define ONENET_TOPIC_POST  "$sys/EAE3i54VYN/dev1_DHT11/dp/post/json"
```

> **最容易错的一点**：`ONENET_MQTT_USER` 填的是**产品 ID**，不是账号名；`ONENET_MQTT_PASS` 填的是**设备密钥**，不是登录密码。搞反了会一直返回 `+MQTTCONNECTED:0,4`（认证失败）。

---

## 三、连不上？按这个表逐条排除

| 现象 | 大概率原因 | 处理 |
| :-- | :-- | :-- |
| `AT` 无响应 | 波特率不对 / CH_PD 没拉高 / 供电不足 | 试 115200 与 9600；CH_PD 接 3.3V；换独立电源 |
| `AT+CWJAP` 返回 `FAIL` | 5 GHz 网络 / 密码错 / 信号弱 | 换 2.4 GHz；先用手机热点验证 |
| `AT+CWJAP` 返回 `ERROR` | 模块还在配网状态 / 上一次连接未断 | 发 `AT+CWQAP` 断开后重试 |
| `+MQTTCONNECTED:0,4` | 三元组错误 | 核对 pid / 设备名 / 密钥；注意密钥里可能有 `&` `=` |
| `+MQTTCONNECTED:0,5` | 未授权 | 产品未启用该设备，或设备被禁用 |
| 能连上但上报无数据 | Topic 拼错 | 必须是 `$sys/{pid}/{dev}/dp/post/json` |
| 上报返回 `+MQTTPUB:FAIL` | payload 超长 / 未等到 `>` | payload < 4 KB；先等 `>` 再发正文 |
| 收不到下行 | 没订阅 / 订阅主题错 | 订阅 `$sys/{pid}/{dev}/cmd/request/+`，QoS 1 |

---

## 四、上行：一次推 11 项数据

```c
len = sprintf(json,
    "{\"id\":%u,\"dp\":{"
    "\"DHT11_TEMP\":[{\"v\":%d}],\"DHT11_HUMI\":[{\"v\":%d}],"
    "\"MQ2\":[{\"v\":%.2f}],\"FIRE\":[{\"v\":%d}],"
    "\"LED1\":[{\"v\":%d}],\"LED2\":[{\"v\":%d}],"
    "\"RELAY1\":[{\"v\":%d}],\"RELAY2\":[{\"v\":%d}],"
    "\"TEMP_HIGH\":[{\"v\":%d}],\"HUMI_LOW\":[{\"v\":%d}],"
    "\"MQ2_HIGH10\":[{\"v\":%d}]}}",
    onenet_id, temp, humi, mq2_v, fire, led1, led2, r1, r2,
    g_temp_high, g_humi_low, (int)(g_mq2_high * 10 + 0.5f));
```

三个细节值得注意：

1. **`json` 必须是 `static`**。11 个数据流拼出来约 290 字节，放栈上会顶爆 `espTask` 的 2 KB 栈。
2. **`id` 每次 +1**。OneNET 用它对上行做去重，重复 id 会被丢弃。
3. **`MQ2_HIGH10` 存的是放大 10 倍的整数**。因为 OneNET 的 JSON 数据点用整数最省事，浮点容易被序列化成科学计数法。

### 上报时机

```c
if (++cnt >= 5 || g_report_now) { ... }   /* 5 s 周期 + 状态变化立即上报 */
```

- 平时 5 秒一次，够画曲线；
- 继电器动作、报警状态翻转时 `g_report_now = 1`，**下一个 1 秒周期立刻上报**，避免"网页上开关状态延迟 5 秒"的观感问题。

---

## 五、下行：命令与回执

### 5.1 订阅

```
$sys/{pid}/{dev}/cmd/request/+
```

末尾的 `+` 是通配符，匹配平台生成的请求 ID。

### 5.2 报文

平台下发：

```json
{"id":"123456","version":"1.0","params":{"relay1":1,"temp_high":30}}
```

设备回执（**必须回，否则平台标记超时**）：

```json
{"id":"123456","code":200,"msg":"success"}
```

回执 Topic：`$sys/{pid}/{dev}/cmd/response/{请求ID}`

### 5.3 支持的字段

| 字段 | 范围 | 作用 |
| :-- | :-- | :-- |
| `relay1` | 0/1 | 排风扇，进入手动模式 |
| `relay2` | 0/1 | 喷淋泵，进入手动模式 |
| `auto` | 1 | 退出手动，恢复自动联动 |
| `temp_high` | 10~50 | 温度报警上限 |
| `humi_low` | 10~90 | 湿度报警下限 |
| `mq2_high10` | 17~22 | 烟雾阈值（真实值 ×10，18 即 1.8 V） |
| `mute` | 1 | 静音蜂鸣器 |

> 所有阈值都做**范围校验**，越界的命令直接忽略——防止平台侧误配置把设备搞成"永远报警"。

### 5.4 解析为什么不用 JSON 库

```c
static int json_get_int(const char *s, const char *key, int *out)
{
    char pat[24];
    const char *p;
    sprintf(pat, "\"%s\"", key);
    p = strstr(s, pat);              /* 找 "key" */
    if (!p) return 0;
    p = strchr(p + strlen(pat), ':'); /* 跳到冒号后 */
    if (!p) return 0;
    *out = atoi(p + 1);              /* atoi 遇非数字自停，天然兼容 } 和 , */
    return 1;
}
```

在 64 KB Flash 的 F103 上，引入 cJSON 要吃掉 10 KB 以上。而这个项目只有**扁平的、已知字段名**的命令，用 `strstr` + `atoi` 就够了，代价不到 1 KB。这是典型的"够用就好"取舍。

---

## 六、`AT+MQTTPUBRAW` 的正确姿势

```c
sprintf(cmd, "AT+MQTTPUBRAW=0,\"%s\",%d,0,0", topic, len);
if (!ESP01S_SendCmd(cmd, ">", 3000)) return 1;   /* ① 必须等到 '>' */
ESP01S_SendBytes((uint8_t *)json, (uint16_t)len); /* ② 再发正文 */
if (!ESP01S_WaitAck("+MQTTPUB:OK", 3000)) return 2;
```

**如果第 ① 步超时，ESP 就进入了"等待 payload"状态**。此时再发任何 AT 指令，都会被当成 payload 内容吞掉，模块彻底失联。

代码里的兜底方案：

```c
if (!ESP01S_SendCmd(cmd, ">", 3000)) {
    osDelay(1500);          /* 等模块自己超时退出 */
    ESP01S_ClearRx();       /* 清空缓冲区里的残渣 */
    return 2;
}
```

这也是为什么 `Ack` 发布失败要 `net_ok = 0` 触发重连——**宁可重连一次，也不要带着错乱的串口状态继续跑**。
