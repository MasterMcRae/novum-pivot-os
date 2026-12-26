-- 节拍器：40-208 BPM，视觉打拍（屏幕闪一下），记录上次 BPM
local bpm = tonumber(np.store.get("bpm") or "90")
local run = false
local beats = 0
local acc = 0
local flash = false
local flashleft = 0

np.every(100, function()
  if flashleft > 0 then
    flashleft = flashleft - 1
    if flashleft == 0 then flash = false; np.refresh() end
  end
  if not run then return end
  acc = acc + 100
  local step = math.floor(60000 / bpm)
  if acc >= step then
    acc = acc - step
    beats = beats + 1
    flash = true
    flashleft = 2
    np.refresh()
  end
end)

local function bump(d)
  bpm = bpm + d
  if bpm < 40 then bpm = 40 end
  if bpm > 208 then bpm = 208 end
  np.store.set("bpm", tostring(bpm))
end

function on_action(a)
  if a == "up" then bump(4)
  elseif a == "down" then bump(-4)
  elseif a == "toggle" then run = not run; acc = 0; beats = 0 end
  np.refresh()
end

function view()
  return np.ui.frame{ children = {
    np.ui.sect{ text = "节拍器" },
    np.ui.card{ children = {
      np.ui.label{ text = tostring(bpm), size = 28, align = "center",
                   color = flash and "acc" or "t1" },
      np.ui.label{ text = "BPM", size = 12, align = "center", color = "t3" },
      np.ui.kv{ label = "已打拍", value = tostring(beats) },
    } },
    np.ui.grid{ cols = 2, children = {
      np.ui.btn{ text = "-4", action = "down" },
      np.ui.btn{ text = "+4", action = "up" },
    } },
    np.ui.btn{ text = run and "停止" or "开始", action = "toggle", primary = true },
    np.ui.label{ text = "无扬声器时以屏幕闪动示意拍点。", size = 12, color = "t3" },
  } }
end
