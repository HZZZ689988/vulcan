# Status Rules

Use this reference whenever you need to decide how to update task status in project docs.

## Allowed State Values

- `implemented`: `yes | no | blocked`
- `hardware-validated`: `yes | no | blocked`
- `done`: `yes | no`

## Meaning

### `implemented`

Set to:

- `yes` when code, config, build scripts, docs, or preparation exists in the repo for that task;
- `no` when work has not started in a meaningful way;
- `blocked` when implementation itself cannot proceed because a dependency is missing.

### `hardware-validated`

Set to:

- `yes` only when real hardware conditions were used and evidence was recorded;
- `no` when validation has not happened yet;
- `blocked` when validation cannot happen because hardware, wiring, tools, permissions, SELinux policy, network environment, or board access is unavailable.

### `done`

Set to `yes` only when all of these are true:

- `implemented: yes`
- `hardware-validated: yes`
- `evidence` is present
- `next-step` is empty or `none`

Otherwise keep `done: no`.

Daily summaries do not make a task done. They report status from task and verification docs.

## Evidence Levels

Use an evidence level when it helps avoid overstating progress.

| Level | Meaning | Can Prove | Cannot Prove |
|---|---|---|---|
| `none` | no useful evidence yet | nothing | implementation or validation |
| `static-review` | code/config inspected | intended structure exists | build or runtime behavior |
| `build-pass` | build/compile passed | syntax and link path are valid | board behavior |
| `unit-test` | host or unit tests passed | local logic behavior | real peripheral behavior |
| `loopback` | loopback/simulation/emulator passed | partial data path | external wiring or field behavior |
| `device-log` | logs captured from target | runtime behavior on target | electrical correctness by itself |
| `hardware-measurement` | instrument, bus analyzer, real network, or real board measurement | hardware behavior under recorded conditions | untested conditions |

If the task requires external hardware, `build-pass`, `unit-test`, and `loopback` are not enough for `hardware-validated: yes`.

## Honest Status Examples

### Code exists, no hardware yet

```md
- implemented: yes
- hardware-validated: blocked
- done: no
- blockers: 缺少真实硬件环境，无法完成上板验证
- evidence: NDK build passed for arm64 Android binary
- next-step: 拿到 RK3562 板卡后在 /data/local/tmp 运行并保存 adb log
```

### Loopback works, real bus not tested

```md
- implemented: yes
- hardware-validated: no
- done: no
- evidence: CAN loopback self-test path exists and related tests pass
- next-step: 在真实 CAN 总线环境中验证收发与终端电阻配置
```

### Fully validated on hardware

```md
- implemented: yes
- hardware-validated: yes
- done: yes
- evidence: 2026-04-27 board test log recorded ADC reading and CAN traffic on real hardware
- next-step: none
```

## Evidence Rules

Good evidence:

- file paths
- test names
- commands and exact outputs
- init functions or symbols
- target-board logs
- board measurements
- captured bus or network traffic
- UART logs with test conditions
- explicit mention of real hardware setup

Weak evidence:

- `should work now`
- `probably done`
- `code looks correct`
- `build passed` when the task requires hardware behavior
- `loopback passed` when the task requires real external hardware

## Blocker Rules

Use `blockers` to record what prevents progress now. Be specific.

Good:

- `缺少可控输入电压源，暂未完成 ADC 实测`
- `缺少 CAN 收发器和终端电阻环境`
- `未确认板卡实际参考电压`
- `缺少 root 权限，无法修改 wlan0 tc qdisc`
- `SELinux denial 尚未定位，vendor 服务无法访问设备节点`

Weak:

- `hardware issue`
- `needs testing`
- `权限问题`

## Work Log Link Rules

Use `last-work-log` to link task state to the latest relevant work-log entry.

Use `last-summary` only after a report file exists.

Example:

```md
- last-work-log: `docs/work-log/2026-04-27.md#entry-2135-asia-shanghai`
- last-summary: `docs/reports/2026-04-27-summary.md`
```

The work log can show process and attempts. The task doc should show the latest stable status.

## Update Discipline

Before ending a session:

1. Update task docs if task state changed.
2. Update bring-up docs if validation happened, failed, or is blocked by a newly discovered condition.
3. Append a work-log entry if meaningful work occurred.
4. Update `docs/project-status.md` if project focus, blockers, latest log, or latest summary changed.
5. Write the daily summary if the user requested it.
6. Only then summarize in chat.

If code changed but docs did not, the handoff is incomplete.

## Conflict Rule

If docs and repo evidence disagree:

- do not ignore the mismatch;
- update the docs with a short evidence note;
- keep status conservative until the conflict is resolved.
