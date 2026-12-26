-- 习惯打卡：三件事 x 七天格子，按周记 mask，显示连续天数
local HABITS = { "早起", "阅读 20 分钟", "运动" }
local pick = 1
local today = math.floor((np.now() + 8 * 3600) / 86400)

local function mask(i)
  return tonumber(np.store.get("h" .. i) or "0") or 0
end

local function setmask(i, v)
  -- 只保留最近 7 天：今天为最高位
  np.store.set("h" .. i, tostring(v % 128))
end

local function bit(i, dayago)
  -- dayago = 0 表示今天
  local m = mask(i)
  return math.floor(m / (2 ^ dayago)) % 2
end

local function toggle(i)
  local m = mask(i)
  local b = 2 ^ 0
  if math.floor(m / b) % 2 == 1 then m = m - b else m = m + b end
  setmask(i, m)
end

local function streak(i)
  local m = mask(i)
  local n = 0
  for d = 0, 6 do
    if math.floor(m / (2 ^ d)) % 2 == 1 then n = n + 1 else break end
  end
  return n
end

local function week(i)
  local m = mask(i)
  local n = 0
  for d = 0, 6 do
    if math.floor(m / (2 ^ d)) % 2 == 1 then n = n + 1 end
  end
  return n
end

function on_action(a)
  if a:sub(1,1) == "p" then
    pick = tonumber(a:sub(2)) or pick
  elseif a == "today" then
    toggle(pick)
  end
  np.refresh()
end

function view()
  local kids = { np.ui.sect{ text = "习惯打卡" } }
  for i, name in ipairs(HABITS) do
    kids[#kids + 1] = np.ui.row{ text = name,
      sub = "连续 " .. streak(i) .. " 天 / 本周 " .. week(i) .. " 天",
      action = "p" .. i }
  end
  local boxes = {}
  for d = 6, 0, -1 do
    local on = math.floor(mask(pick) / (2 ^ d)) % 2 == 1
    boxes[#boxes + 1] = np.ui.pill{ text = d == 0 and "今天" or ("-" .. d), color = on and "ok" or "t3" }
  end
  kids[#kids + 1] = np.ui.card{ children = {
    np.ui.label{ text = HABITS[pick], size = 16, color = "t1" },
    np.ui.grid{ cols = 7, children = boxes },
  } }
  kids[#kids + 1] = np.ui.btn{ text = bit(pick, 0) == 1 and "取消今天" or "今天打卡",
                               action = "today", primary = true }
  kids[#kids + 1] = np.ui.label{ text = "点上面三行切换习惯，格子显示最近七天。", size = 12, color = "t3" }
  return np.ui.frame{ children = kids }
end
