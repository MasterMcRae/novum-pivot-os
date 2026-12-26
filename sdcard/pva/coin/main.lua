-- 抛硬币：正反统计，存进 KV
math.randomseed(np.now())
local side = "点一下开始"
local h = tonumber(np.store.get("h") or "0")
local t = tonumber(np.store.get("t") or "0")

function on_action(a)
  if a == "flip" then
    if math.random(1, 2) == 1 then
      side = "正面"; h = h + 1
      np.store.set("h", tostring(h))
    else
      side = "反面"; t = t + 1
      np.store.set("t", tostring(t))
    end
  elseif a == "reset" then
    side = "点一下开始"; h, t = 0, 0
    np.store.set("h", "0"); np.store.set("t", "0")
  end
  np.refresh()
end

function view()
  return np.ui.frame{ children = {
    np.ui.sect{ text = "抛硬币" },
    np.ui.card{ children = {
      np.ui.label{ text = side, size = 28, align = "center", color = "acc" },
      np.ui.kv{ label = "正面", value = tostring(h) },
      np.ui.kv{ label = "反面", value = tostring(t) },
    } },
    np.ui.btn{ text = "抛一次", action = "flip", primary = true },
    np.ui.btn{ text = "清零", action = "reset" },
  } }
end
