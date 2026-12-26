-- 呼吸引导：示范 np.every 定时器与逐秒重绘
local PH = { { name = "吸气", sec = 4 }, { name = "屏住", sec = 7 }, { name = "呼气", sec = 8 } }
local phase, left, rounds, running = 1, PH[1].sec, 0, true

local function step()
  if not running then return end
  left = left - 1
  if left > 0 then np.refresh(); return end
  phase = phase + 1
  if phase > 3 then phase = 1; rounds = rounds + 1 end
  left = PH[phase].sec
  np.refresh()
end

np.every(1000, step)

function on_action(a)
  if a == "toggle" then running = not running
  elseif a == "reset" then phase, left, rounds = 1, PH[1].sec, 0 end
  np.refresh()
end

function view()
  local p = PH[phase]
  local pct = math.floor((p.sec - left) * 100 / p.sec)
  return np.ui.frame{
    children = {
      np.ui.sect{ text = "4-7-8 呼吸" },
      np.ui.arc{ value = pct, size = 150, text = tostring(left) .. "s", sub = p.name },
      np.ui.label{ text = "吸 4 秒 · 屏 7 秒 · 呼 8 秒", size = 12, align = "center", color = "t3" },
      np.ui.btn{ text = running and "暂停" or "继续", action = "toggle", primary = true },
      np.ui.card{
        children = {
          np.ui.kv{ label = "已完成轮次", value = tostring(rounds) },
          np.ui.kv{ label = "当前阶段", value = p.name },
        },
      },
      np.ui.btn{ text = "重新开始", action = "reset" },
    },
  }
end
