-- 倒计时：预设时长 + 圆环进度 + 暂停继续，上次时长记忆
local total = tonumber(np.store.get("min") or "5") * 60
local left = total
local run = false

np.every(1000, function()
  if run and left > 0 then
    left = left - 1
    if left == 0 then run = false end
    np.refresh()
  end
end)

local function setmin(m)
  total = m * 60; left = total; run = false
  np.store.set("min", tostring(m))
end

function on_action(a)
  if a == "start" then
    if left == 0 then left = total end
    run = not run
  elseif a == "reset" then
    run = false; left = total
  elseif a:sub(1,1) == "m" then
    setmin(tonumber(a:sub(2)))
  end
  np.refresh()
end

function view()
  local pct = total > 0 and math.floor(left * 100 / total) or 0
  local mm = math.floor(left / 60)
  local ss = left % 60
  return np.ui.frame{ children = {
    np.ui.sect{ text = "倒计时" },
    np.ui.card{ children = {
      np.ui.arc{ value = pct, size = 150,
                 text = string.format("%02d:%02d", mm, ss),
                 sub = run and "进行中" or (left == 0 and "时间到" or "已暂停") },
    } },
    np.ui.grid{ cols = 4, children = {
      np.ui.btn{ text = "1 分", action = "m1" },
      np.ui.btn{ text = "5 分", action = "m5" },
      np.ui.btn{ text = "10 分", action = "m10" },
      np.ui.btn{ text = "25 分", action = "m25" },
    } },
    np.ui.btn{ text = run and "暂停" or "开始", action = "start", primary = true },
    np.ui.btn{ text = "重置", action = "reset" },
    np.ui.label{ text = "到点后屏幕停在「时间到」，按返回键退出。", size = 12, color = "t3" },
  } }
end
