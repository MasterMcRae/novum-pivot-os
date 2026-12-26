-- 健康计算：身高预设 + 体重步进，给出 BMI 与区间
local HEIGHTS = { 160, 168, 172, 176, 180 }
local hi = tonumber(np.store.get("h") or "3")
local weight = tonumber(np.store.get("w") or "65")

local function band(b)
  if b < 18.5 then return "偏瘦", "warn" end
  if b < 24 then return "正常", "ok" end
  if b < 28 then return "超重", "warn" end
  return "肥胖", "err"
end

function on_action(a)
  if a == "w+" then weight = weight + 1
  elseif a == "w-" then weight = math.max(30, weight - 1)
  elseif a:sub(1,1) == "h" then hi = tonumber(a:sub(2)) or hi
  end
  np.store.set("w", tostring(weight))
  np.store.set("h", tostring(hi))
  np.refresh()
end

function view()
  local h = HEIGHTS[hi] / 100
  local b = weight / (h * h)
  local name, col = band(b)
  local kids = {
    np.ui.sect{ text = "BMI 计算" },
    np.ui.card{ children = {
      np.ui.label{ text = string.format("%.1f", b), size = 28, align = "center", color = col },
      np.ui.label{ text = name, size = 14, align = "center", color = col },
      np.ui.kv{ label = "身高", value = HEIGHTS[hi] .. " cm" },
      np.ui.kv{ label = "体重", value = weight .. " kg" },
      np.ui.kv{ label = "正常区间", value = "18.5 - 23.9" },
    } },
  }
  local hb = {}
  for i, v in ipairs(HEIGHTS) do hb[i] = np.ui.btn{ text = tostring(v), action = "h" .. i } end
  kids[#kids + 1] = np.ui.grid{ cols = 5, children = hb }
  kids[#kids + 1] = np.ui.grid{ cols = 2, children = {
    np.ui.btn{ text = "体重 -1", action = "w-" },
    np.ui.btn{ text = "体重 +1", action = "w+" },
  } }
  kids[#kids + 1] = np.ui.label{ text = "仅作参考，不替代医疗建议。", size = 12, color = "t3" }
  return np.ui.frame{ children = kids }
end
