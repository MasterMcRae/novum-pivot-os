-- 骰子：示范按钮、随机数、状态持久化、表格重绘
local n = 1                 -- 骰子个数
local last = { 6 }          -- 最近一次点数
local rolls = tonumber(np.store.get("rolls") or "0")
local best = tonumber(np.store.get("best") or "0")

local function roll()
  local sum = 0
  last = {}
  for i = 1, n do
    local v = math.random(1, 6)
    last[i] = v
    sum = sum + v
  end
  rolls = rolls + 1
  if sum > best then best = sum end
  np.store.set("rolls", tostring(rolls))
  np.store.set("best", tostring(best))
  np.log("roll", sum)
end

function on_action(a)
  if a == "roll" then
    roll()
  elseif a == "one" then n = 1; last = { 1 }
  elseif a == "two" then n = 2; last = { 1, 1 }
  elseif a == "three" then n = 3; last = { 1, 1, 1 }
  elseif a == "reset" then
    rolls, best = 0, 0
    np.store.set("rolls", "0")
    np.store.set("best", "0")
  end
  np.refresh()
end

function view()
  local kids = {
    np.ui.sect{ text = "骰子" },
    np.ui.card{
      children = {
        np.ui.label{ text = table.concat(last, "  "), size = 28, align = "center", color = "acc" },
        np.ui.label{ text = "本次点数", size = 12, align = "center", color = "t3" },
      },
    },
    np.ui.btn{ text = "掷骰子", action = "roll", primary = true },
    np.ui.grid{
      cols = 3,
      children = {
        np.ui.btn{ text = "1 颗", action = "one" },
        np.ui.btn{ text = "2 颗", action = "two" },
        np.ui.btn{ text = "3 颗", action = "three" },
      },
    },
    np.ui.card{
      children = {
        np.ui.kv{ label = "掷了几次", value = tostring(rolls) },
        np.ui.kv{ label = "最大点数和", value = tostring(best) },
      },
    },
    np.ui.label{ text = "长按返回键退出，数据会留在设备里。", size = 12, color = "t3" },
    np.ui.btn{ text = "清零记录", action = "reset" },
  }
  return np.ui.frame{ children = kids }
end

math.randomseed(np.now())
