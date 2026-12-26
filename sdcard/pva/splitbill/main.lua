-- 分账：人数 2-8，金额 10 元一档，小费 0/10/15%，算每人
local people = tonumber(np.store.get("n") or "4")
local total = tonumber(np.store.get("amt") or "200")
local tip = tonumber(np.store.get("tip") or "0")

local function save()
  np.store.set("n", tostring(people))
  np.store.set("amt", tostring(total))
  np.store.set("tip", tostring(tip))
end

function on_action(a)
  if a == "p+" then people = math.min(8, people + 1)
  elseif a == "p-" then people = math.max(2, people - 1)
  elseif a == "m+" then total = total + 10
  elseif a == "m-" then total = math.max(10, total - 10)
  elseif a == "t0" then tip = 0
  elseif a == "t10" then tip = 10
  elseif a == "t15" then tip = 15
  end
  save()
  np.refresh()
end

function view()
  local withTip = total * (100 + tip) / 100
  local each = withTip / people
  local eachText = string.format("%.1f", each)
  return np.ui.frame{ children = {
    np.ui.sect{ text = "分账" },
    np.ui.card{ children = {
      np.ui.label{ text = eachText .. " 元", size = 28, align = "center", color = "acc" },
      np.ui.label{ text = "每人应付 / 含 " .. tip .. "% 小费", size = 12, align = "center", color = "t3" },
      np.ui.kv{ label = "总额", value = total .. " 元" },
      np.ui.kv{ label = "含小费", value = string.format("%.0f", withTip) .. " 元" },
      np.ui.kv{ label = "人数", value = people .. " 人" },
    } },
    np.ui.grid{ cols = 2, children = {
      np.ui.btn{ text = "人数 -1", action = "p-" },
      np.ui.btn{ text = "人数 +1", action = "p+" },
      np.ui.btn{ text = "金额 -10", action = "m-" },
      np.ui.btn{ text = "金额 +10", action = "m+" },
    } },
    np.ui.grid{ cols = 3, children = {
      np.ui.btn{ text = "不付小费", action = "t0" },
      np.ui.btn{ text = "10%", action = "t10" },
      np.ui.btn{ text = "15%", action = "t15" },
    } },
  } }
end
