-- 记账本：今日支出累加，昨日对比，按天自动归零
local today = math.floor((np.now() + 8 * 3600) / 86400)
local day = tonumber(np.store.get("day") or "0") or 0
local total = tonumber(np.store.get("sum") or "0") or 0
local yest = tonumber(np.store.get("y") or "0") or 0

if day ~= today then
  yest = total
  total = 0
  day = today
  np.store.set("y", tostring(yest))
  np.store.set("day", tostring(day))
  np.store.set("sum", "0")
end

local function add(v)
  total = total + v
  np.store.set("sum", tostring(total))
end

function on_action(a)
  if a == "a10" then add(10)
  elseif a == "a20" then add(20)
  elseif a == "a50" then add(50)
  elseif a == "a100" then add(100)
  elseif a == "undo" then
    if total >= 10 then add(-10) end
  elseif a == "reset" then
    total = 0; np.store.set("sum", "0")
  end
  np.refresh()
end

function view()
  local diff = total - yest
  local cmpline
  if yest == 0 then cmpline = "昨天没有记账"
  elseif diff > 0 then cmpline = "比昨天多 " .. diff .. " 元"
  elseif diff < 0 then cmpline = "比昨天少 " .. (-diff) .. " 元"
  else cmpline = "和昨天一样" end
  return np.ui.frame{ children = {
    np.ui.sect{ text = "记账本" },
    np.ui.card{ children = {
      np.ui.label{ text = total .. " 元", size = 28, align = "center", color = "acc" },
      np.ui.label{ text = "今日支出", size = 12, align = "center", color = "t3" },
      np.ui.kv{ label = "昨天", value = yest .. " 元" },
      np.ui.kv{ label = "对比", value = cmpline },
    } },
    np.ui.grid{ cols = 4, children = {
      np.ui.btn{ text = "+10", action = "a10" },
      np.ui.btn{ text = "+20", action = "a20" },
      np.ui.btn{ text = "+50", action = "a50" },
      np.ui.btn{ text = "+100", action = "a100" },
    } },
    np.ui.grid{ cols = 2, children = {
      np.ui.btn{ text = "撤回 10", action = "undo" },
      np.ui.btn{ text = "今日清零", action = "reset" },
    } },
    np.ui.label{ text = "记的是快速档位，金额改动看 main.lua 顶部。", size = 12, color = "t3" },
  } }
end
