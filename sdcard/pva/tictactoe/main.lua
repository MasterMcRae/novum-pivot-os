-- 井字棋：9 格棋盘 + 简单机器对手 + 胜负统计
local b = { 0,0,0, 0,0,0, 0,0,0 }   -- 0 空 1 我 2 机器
local msg = "你执叉，先手"
local over = false
local wins = tonumber(np.store.get("w") or "0")
local loss = tonumber(np.store.get("l") or "0")

local LINES = { {1,2,3},{4,5,6},{7,8,9},{1,4,7},{2,5,8},{3,6,9},{1,5,9},{3,5,7} }

local function winner()
  for _, l in ipairs(LINES) do
    local a = b[l[1]]
    if a ~= 0 and a == b[l[2]] and a == b[l[3]] then return a end
  end
  return 0
end

local function full()
  for i = 1, 9 do if b[i] == 0 then return false end end
  return true
end

local function mark(i, who)
  b[i] = who
  local w = winner()
  if w == 1 then
    over = true; msg = "你赢了"
    wins = wins + 1; np.store.set("w", tostring(wins))
  elseif w == 2 then
    over = true; msg = "机器赢了"
    loss = loss + 1; np.store.set("l", tostring(loss))
  elseif full() then
    over = true; msg = "平局"
  end
end

local function machine()
  if over then return end
  for i = 1, 9 do if b[i] == 0 then mark(i, 2); break end end
end

function on_action(a)
  if a == "new" then
    b = { 0,0,0, 0,0,0, 0,0,0 }; over = false; msg = "你执叉，先手"
  elseif a:sub(1,1) == "c" and not over then
    local i = tonumber(a:sub(2))
    if i and b[i] == 0 then
      mark(i, 1)
      if not over then machine() end
    end
  end
  np.refresh()
end

function view()
  local cells = {}
  for i = 1, 9 do
    local t = "·"
    local c = "t1"
    if b[i] == 1 then t = "X"; c = "acc" elseif b[i] == 2 then t = "O"; c = "warn" end
    cells[i] = np.ui.btn{ text = t, action = "c" .. i }
  end
  return np.ui.frame{ children = {
    np.ui.sect{ text = "井字棋" },
    np.ui.card{ children = {
      np.ui.label{ text = msg, size = 16, align = "center", color = over and "ok" or "t2" },
      np.ui.kv{ label = "战绩", value = tostring(wins) .. " 胜 / " .. tostring(loss) .. " 负" },
    } },
    np.ui.grid{ cols = 3, children = cells },
    np.ui.btn{ text = "重开一局", action = "new", primary = true },
    np.ui.label{ text = "点空格落子，机器会立刻回应。", size = 12, color = "t3" },
  } }
end
