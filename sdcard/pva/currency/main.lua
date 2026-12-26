-- 汇率换算：固定牌价（离线），人民币基准
local RATES = {
  { "人民币", 1.0 }, { "美元", 0.14 }, { "欧元", 0.13 },
  { "日元", 21.5 }, { "港币", 1.09 },
}
local amount = tonumber(np.store.get("amt") or "1000")

function on_action(a)
  if a == "up" then amount = amount + 100
  elseif a == "down" then amount = math.max(100, amount - 100)
  end
  np.store.set("amt", tostring(amount))
  np.refresh()
end

function view()
  local rows = {}
  for i, r in ipairs(RATES) do
    rows[i] = np.ui.kv{ label = r[1], value = string.format("%.2f", amount * r[2]) }
  end
  return np.ui.frame{ children = {
    np.ui.sect{ text = "汇率换算" },
    np.ui.card{ children = {
      np.ui.label{ text = amount .. " 元", size = 24, align = "center", color = "acc" },
      np.ui.label{ text = "按人民币基准换算", size = 12, align = "center", color = "t3" },
    } },
    np.ui.card{ children = rows },
    np.ui.grid{ cols = 2, children = {
      np.ui.btn{ text = "-100", action = "down" },
      np.ui.btn{ text = "+100", action = "up" },
    } },
    np.ui.label{ text = "牌价为包内常量，需要实时汇率请接 AI 网关。", size = 12, color = "t3" },
  } }
end
