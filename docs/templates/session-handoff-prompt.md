请先阅读仓库中的以下文件，再继续当前项目：

- `AGENTS.md`
- `docs/project-status.md`
- `docs/tasks/board-bringup-status.md`
- `docs/verification/board-bringup-bringup.md`

目标：继续处理 `STM32 board bring-up baseline` 相关工作。

在开始改代码前，请先输出：

1. 已实现的子系统和直接证据。
2. 尚未验证的子系统和原因。
3. 被硬件条件阻塞的内容。
4. 本次准备修改的文件以及原因。
5. 本次会更新哪些 handoff 文档。

执行要求：

- 如果缺少基础文档，先补齐最小必要文档，再继续实现。
- 如果只有代码实现，没有真实硬件证据，不要把 `hardware-validated` 设为 `yes`。
- 把 `make` 成功、主机侧测试、真实硬件验证分开描述。
- 如果切换了 `APP_CAN_RUNTIME_MODE`，必须记录本次构建和验证使用的是哪一种模式。
- 结束本次工作前，先更新相关文档，再总结结果。

补充关注点：

- 本次已经新增 aircraft presence detection，代码入口在 `Core/Src/aircraft_presence.c` 和 `Core/Src/app_legacy_rtos.c`。
- 新功能当前只完成了 host-side checks 和 `make -j4` 交叉编译验证，还没有真实硬件 ADC 证据。
- 下次如果继续该任务，请优先确认 `RK_DET_1`/`RK_DET_2` 在“飞机不在位 / 在位”两种状态下的实测电压，以及 USART1 上 `AIRCRAFT presence=...` / `AIRCRAFT ...error...` 日志是否符合预期的状态切换与 1Hz 节流。
