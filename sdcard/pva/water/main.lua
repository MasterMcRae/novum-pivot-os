-- 喝水打卡：每天 8 杯，跨天自动归零
local GOAL = 8
local today = math.floor((np.now() + 8 * 3600) / 86400)
local day = tonumber(np.store.get("day") or "0") or 0
local cups = tonumber(np.store.get("cups") or "0") or 0

if day ~= today then
  cups = 0
  np.store.set("day", tostring(today))
  np.store.set("cups", "0")
end

local function save()
  np.store.set("cups", tostring(cups))
  np.store.set("day", tostring(today))
end

function on_action(a)
  if a == "add" then cups = math.min(GOAL, cups + 1)
  elseif a == "sub" then cups = math.max(0, cups - 1)
  elseif a == "reset" then cups = 0
  end
  save()
  np.refresh()
end

function view()
  local pct = math.floor(cups * 100 / GOAL)
  return np.ui.frame{ children = {
    np.ui.sect{ text = "喝水打卡" },
    np.ui.card{ children = {
      np.ui.arc{ value = pct, size = 150, text = cups .. " / " .. GOAL },
    } },
    np.ui.btn{ text = "喝了一杯", action = "add", primary = true },
    np.ui.grid{ cols = 2, children = {
      np.ui.btn{ text = "减一杯", action = "sub" },
      np.ui.btn{ text = "今日清零", action = "reset" },
    } },
    np.ui.label{ text = "每天零点自动归零，记录留在设备里。", size = 12, color = "t3" },
  } }
end
