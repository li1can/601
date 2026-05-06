# 仿真接口 5 组精确输入数据样本 

> [!NOTE]
> 为保持简洁，未提及的数组索引（如 30 维中剩余的位）默认填充为 `0`。

---

## 组 1：标准 2v1 接敌 (Standard Engagement)
**场景**：2架战斗机对 1架敌机，距离 40km，常规环境。

### InVar
- `friendCount`: 2 | `enemyCount`: 1
- `friendPos[0]`: `[0, 0, 8000]` | `friendPos[1]`: `[0, 2000, 8000]`
- `enemyPos[0]`: `[40000, 1000, 7500]`
- `friendVel[0]`: `[250, 0, 0]` | `friendVel[1]`: `[250, 0, 0]`
- `enemyVel[0]`: `[-200, -10, 0]`
- `friendTypes`: `[1, 1]` (战斗机)
- `enemyTypes`: `[1]` (多用途)
- `targetValues`: `[50.0]`

### ParVar
- `weatherSeverity`: 0.1 | `electronicJam`: 0.05
- `maxSpeed`: 340.0 | `maxTurnAngle`: 30.0

---

## 组 2：高速拦截战 (High-Speed Intercept)
**场景：** 4架战机拦截 2架高速突防的隐身机。

### InVar
- `friendCount`: 4 | `enemyCount`: 2
- `friendPos[0..3]`: `[10k, y, 9k]` (y 间隔 1000m)
- `enemyPos[0]`: `[60000, 0, 11000]` | `enemyPos[1]`: `[61000, 2000, 11000]`
- `friendVel`: 统一 `[450, 0, 0]` (超音速)
- `enemyVel`: 统一 `[-550, 0, -20]` (俯冲攻击)
- `friendTypes`: `[1, 1, 1, 1]`
- `enemyTypes`: `[0, 0]` (隐身机 Y 级)
- `threatLevels`: `[0.9, 0.9]`

---

## 组 3：全规模 30v15 综合作战 (Max Scale)
**场景：** 满额阵列稳定性测试，验证内存寻址。

### InVar
- `friendCount`: 30 | `enemyCount`: 15
- `friendPos`: `[x=0, y=i*500, z=8000]` for i=0..29
- `enemyPos`: `[x=80000, y=j*1000, z=8500]` for j=0..14
- `friendVel`: 统一 `[320, 0, 0]`
- `enemyVel`: 统一 `[-280, 0, 0]`
- `friendTypes`: `[0, 1, 1, 1... 2, 2]` (混合编队)
- `enemyTypes`: 循环 `[0, 1, 2]` 重复填充至 15 项
- `targetValues`: 随机 `[60 ~ 90]`

---

## 组 4：复杂环境突防演练 (Adverse Weather)
**场景：** 强侧风和强电磁压制下的 3v2 近距缠斗。

### ParVar (核心改动)
- `windSpeed`: 25.0 | `windDirection`: 45.0 (强东北风)
- `electronicJam`: 0.85 (强力电子压制)
- `visibility`: 0.2 (视野极低)

### InVar
- `friendCount`: 3 | `enemyCount`: 2
- `friendPos`: `[20k, 20k, 4k]` 呈 V 字分布
- `enemyPos`: `[25k, 21k, 4.2k]` (极近距离)
- `friendVel`: `[220, 10, 5]`
- `enemyVel`: `[-200, 50, -10]` (剧烈机动)

---

## 组 5：无人机蜂群侦察 (UAV Swarm)
**场景：** 大量无人机（WRJ类型）对少数核心目标侦察。

### InVar
- `friendCount`: 20 | `enemyCount`: 2
- `friendTypes`: `[2, 2, 2... 2]` (全部为无人机)
- `friendPos`: `[i*200, i*100, 3000]` (低空散布)
- `enemyPos[0]`: `[15000, 500, 0]` (地面高价值建筑/目标)
- `enemyTypes`: `[1, 1]`
- `targetValues`: `[100, 100]`

### ParVar
- `bodySize`: 2 (无人机碰撞体积小)
- `maxTurnAngle`: 60.0 (高机动能力)
- `maxSpeed`: 150.0 (低速巡航)
