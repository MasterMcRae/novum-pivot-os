-- ============================================================
--  iKuai Vision · 爱快网关仪表（.pva 版）
--
--  移植自 ESP32-S3 横屏仪表固件 iKuai Vision（320x480 / AXS15231B）：
--    P1 概览  双弧速率 + CPU/内存/在线终端/连接数 + 状态条
--    P2 流量  上下行曲线 + 峰值 + 实时/累计
--    P3 终端  名称 / IP / 上下行 列表
--    P4 系统  型号 版本 WAN 运行时长 信号 固件
--  固件用 LVGL 的 lv_arc + lv_chart；Pivot 沙箱没有 canvas，
--  概览保留单弧（下行），流量页用块字符 sparkline 复刻折线形态。
--
--  数据源：真机走 GET /api/v4.0/monitoring/{interfaces-status,system,acct}
--  沙箱里没有 HTTP，这里用与真机字段一一对应的本地快照驱动界面；
--  fetcher 接上之后，把 S 换成网关返回即可，界面代码不用动。
-- ============================================================

local S = {
  model = "iKuai 4.0 · A620", ver = "v4.0.1",
  wan = "192.168.1.2", sig = -52,
  cpu = 18, mem = 42, conns = 812, online = 23,
  up_s = 3 * 86400 + 12 * 3600 + 305,
  down = 12400, up = 1180,          -- KB/s
  peak = 38600,
  total = 812 * 1024,               -- KB
  clients = {
    { n = "iPhone-13",  ip = "192.168.1.23", d = 2400, u = 320 },
    { n = "MacBook-Pro", ip = "192.168.1.31", d = 6800, u = 940 },
    { n = "小米电视",   ip = "192.168.1.44", d = 11200, u = 60 },
    { n = "iPad-Air",   ip = "192.168.1.52", d = 900,  u = 120 },
    { n = "笔记本-e14", ip = "192.168.1.66", d = 1500, u = 410 },
    { n = "摄像头-门厅", ip = "192.168.1.71", d = 260,  u = 30 },
  },
}

local tab = "ov"
local hist = {}                      -- 最近 12 次下行采样（KB/s）
local hist_u = {}                    -- 最近 12 次上行采样（KB/s）

math.randomseed(np.now())

local function rate(k)
  if k >= 1048576 then return string.format("%.2f GB/s", k / 1048576) end
  if k >= 1024 then return string.format("%.2f MB/s", k / 1024) end
  return string.format("%.0f KB/s", k)
end

local function bytes(k)
  if k >= 1048576 then return string.format("%.1f GB", k / 1048576) end
  if k >= 1024 then return string.format("%.1f MB", k / 1024) end
  return string.format("%.0f KB", k)
end

local function uptime(sec)
  local d = math.floor(sec / 86400)
  local h = math.floor(sec % 86400 / 3600)
  local m = math.floor(sec % 3600 / 60)
  if d > 0 then return string.format("%d天 %d:%02d", d, h, m) end
  return string.format("%d:%02d", h, m)
end

-- 每次 tick 让快照缓慢游走，形状接近真实网关（突发流量 + 缓慢漂移的 KPI）
local function step()
  local jitter = 0.72 + math.random() * 0.62
  if math.random() < 0.14 then jitter = jitter * (1.6 + math.random()) end
  S.down = math.max(40, math.min(900000, S.down * jitter))
  S.up = math.max(20, math.min(200000, S.up * (0.78 + math.random() * 0.5)))
  S.total = S.total + S.down + S.up
  if S.down > S.peak then S.peak = S.down end
  S.up_s = S.up_s + 1
  S.cpu = math.max(3, math.min(99, S.cpu + (math.random() - 0.5) * 6))
  S.mem = math.max(8, math.min(96, S.mem + (math.random() - 0.5) * 2))
  S.conns = math.max(30, S.conns + math.floor((math.random() - 0.5) * 40))
  if math.random() < 0.08 then
    S.online = math.max(3, math.min(64, S.online + (math.random() < 0.5 and -1 or 1)))
  end
  for _, c in ipairs(S.clients) do
    c.d = math.max(10, c.d * (0.7 + math.random() * 0.7))
    c.u = math.max(4, c.u * (0.7 + math.random() * 0.7))
  end
  hist[#hist + 1] = S.down
  while #hist > 12 do table.remove(hist, 1) end
  hist_u[#hist_u + 1] = S.up
  while #hist_u > 12 do table.remove(hist_u, 1) end
end

for _ = 1, 12 do step() end           -- 首帧就铺满 12 个采样，曲线不用等 12 秒

local BLOCKS = { "▁", "▂", "▃", "▄", "▅", "▆", "▇", "█" }

local function spark(series)
  local mx = 0
  for _, v in ipairs(series) do if v > mx then mx = v end end
  if mx <= 0 then mx = 1 end
  local out = {}
  for i, v in ipairs(series) do
    -- 开方压缩：峰值不压扁小值，曲线的起伏看得见
    local k = math.floor(math.sqrt(v / mx) * 7) + 1
    if k < 1 then k = 1 elseif k > 8 then k = 8 end
    out[i] = BLOCKS[k]
  end
  return table.concat(out)
end

local TABS = { { "ov", "概览" }, { "flow", "流量" }, { "cl", "终端" }, { "sys", "系统" } }

local function tabbar()
  local ch = {}
  for i, t in ipairs(TABS) do
    ch[i] = np.ui.btn{ text = t[2], action = "tab:" .. t[1], primary = (tab == t[1]) }
  end
  return np.ui.grid{ cols = 4, children = ch }
end

local function tile(label, value, color)
  return np.ui.card{ children = { np.ui.kv{ label = label, value = value, color = color } } }
end

local function page_ov()
  local pct = math.floor(math.min(100, S.down / 20480 * 100))   -- 满环 = 20 MB/s
  return {
    np.ui.arc{ value = pct, size = 176, text = rate(S.down), sub = "下行 · 满环 20 MB/s" },
    np.ui.grid{ cols = 2, children = {
      tile("CPU", string.format("%.0f%%", S.cpu), "acc"),
      tile("内存", string.format("%.0f%%", S.mem), "acc"),
      tile("在线终端", tostring(S.online) .. " 台", "t1"),
      tile("连接数", tostring(S.conns), "t1"),
    } },
    np.ui.card{ children = {
      np.ui.kv{ label = "上行", value = rate(S.up), color = "info" },
      np.ui.kv{ label = "峰值", value = rate(S.peak) },
      np.ui.kv{ label = "累计流量", value = bytes(S.total) },
    } },
    np.ui.label{ text = "WAN " .. S.wan .. " · 运行 " .. uptime(S.up_s) ..
                       " · " .. S.sig .. " dBm · " .. S.ver, size = 12, color = "t3" },
  }
end

local function page_flow()
  return {
    np.ui.card{ children = {
      np.ui.kv{ label = "实时下行", value = rate(S.down), color = "acc" },
      np.ui.kv{ label = "实时上行", value = rate(S.up), color = "info" },
      np.ui.kv{ label = "峰值", value = rate(S.peak) },
      np.ui.kv{ label = "累计流量", value = bytes(S.total) },
    } },
    np.ui.sect{ text = "最近 12 秒" },
    np.ui.card{ children = {
      np.ui.kv{ label = "下行", value = rate(S.down), color = "acc" },
      np.ui.label{ text = spark(hist), size = 20, color = "acc" },
      np.ui.kv{ label = "上行", value = rate(S.up), color = "info" },
      np.ui.label{ text = spark(hist_u), size = 20, color = "info" },
    } },
    np.ui.label{ text = "块高按窗口峰值开方归一，与真机 lv_chart 的 Y 轴自适应同一口径。",
                 size = 12, color = "t3" },
  }
end

local function page_cl()
  local rows = {}
  for i, c in ipairs(S.clients) do
    rows[i] = np.ui.row{ text = c.n,
      sub = c.ip .. " · ↓" .. rate(c.d) .. " ↑" .. rate(c.u) }
  end
  return {
    np.ui.sect{ text = "在线终端 " .. S.online .. " 台" },
    np.ui.card{ children = rows },
    np.ui.label{ text = "真机按 acct 接口拉全量，沙箱版只带 6 台样例。", size = 12, color = "t3" },
  }
end

local function page_sys()
  return {
    np.ui.card{ children = {
      np.ui.kv{ label = "型号", value = S.model },
      np.ui.kv{ label = "版本", value = S.ver },
      np.ui.kv{ label = "WAN", value = S.wan },
      np.ui.kv{ label = "运行时长", value = uptime(S.up_s) },
      np.ui.kv{ label = "信号", value = S.sig .. " dBm" },
      np.ui.kv{ label = "固件", value = "iKuai Vision 1.0" },
    } },
    np.ui.label{ text = "配置项（Wi-Fi / 令牌 / 刷新率）在真机走串口与 NVS，沙箱版只读展示。",
                 size = 12, color = "t3" },
  }
end

function view()
  local body
  if tab == "flow" then body = page_flow()
  elseif tab == "cl" then body = page_cl()
  elseif tab == "sys" then body = page_sys()
  else body = page_ov() end

  local kids = { tabbar() }
  for i, n in ipairs(body) do kids[#kids + 1] = n end
  return np.ui.frame{ children = kids }
end

function on_action(a)
  local t = string.match(a, "^tab:(%w+)$")
  if t then tab = t; np.refresh() end
end

np.every(1000, function()
  step()
  np.refresh()
end)
