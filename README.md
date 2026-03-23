# xn_esp_claw

`xn_esp_claw` 是 `ESP32` 设备端工程，对接已经跑通的 `esp32voice-plugin` 服务端链路。

当前目标很明确：设备负责采集语音、上传音频、轮询任务结果、显示文本。音频理解和 Agent 回复都放在服务端完成，设备端不承担本地 ASR、LLM、TTS。

## 当前链路

第一版端到端流程：

1. 设备开机，连 Wi-Fi。
2. 调用 `POST /api/esp32/session/open` 建立会话。
3. 用户按键开始录音，结束后拿到一段 `pcm` 或 `wav` 音频。
4. 调用 `POST /api/esp32/tasks` 上传音频。
5. 服务端异步执行：
   - 保存音频
   - 用 `qwen3-omni-flash` 做音频理解
   - 将 `recognizedText` 送入 OpenClaw Agent
   - 生成 `replyText`
6. 设备轮询 `GET /api/esp32/tasks?taskId=...`
7. 设备拿到 `recognizedText` / `replyText`
8. 屏幕显示结果

## 设备端职责

当前阶段设备端负责：

- Wi-Fi 连接和重连
- 录音控制
- 音频缓冲和编码
- HTTP 请求发送
- 任务轮询
- UI 状态显示
- 错误提示和恢复

当前阶段设备端不负责：

- 本地音频理解
- 直接调用 OpenClaw
- TTS
- 音频播放
- 长对话历史管理

## 服务端接口

当前只需要对接这 4 个接口：

- `POST /api/esp32/session/open`
- `POST /api/esp32/tasks`
- `GET /api/esp32/tasks?taskId=<id>`
- `POST /api/esp32/events`

其中主链路只依赖前 3 个接口，`events` 可以在后续接设备遥测时补上。

## 建议状态机

- `BOOT`
- `WIFI_CONNECTING`
- `SESSION_OPENING`
- `IDLE`
- `RECORDING`
- `UPLOADING`
- `WAITING_RESULT`
- `SHOWING_TEXT`
- `ERROR`

状态机设计细节见 [框架设计.md](/d:/xingnian/client/client_json/xn_claw/xn_esp_claw/框架设计.md)。

## 当前实现状态

- 服务端插件链路已实测跑通
- `hello.pcm` 已经验证可上传并返回 `recognizedText` / `replyText`
- 设备端工程目前仍是状态机示例骨架，尚未切到真实业务模块

所以下一步重点不是继续改服务端，而是把设备端代码结构按真实链路重组出来。
