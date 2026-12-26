-- 待办清单：六项固定条目，勾选状态存 KV
local ITEMS = { "充电器", "数据线", "读卡器", "耳机", "笔记本", "门禁卡" }
local m = tonumber(np.store.get("m") or "0") or 0

local function has(i) return math.floor(m / (2 ^ (i - 1))) % 2 == 1 end

function on_action(a)
  if a:sub(1,1) == "t" then
    local i = tonumber(a:sub(2))
    local b = 2 ^ (i - 1)
    if has(i) then m = m - b else m = m + b end
    np.store.set("m", tostring(m))
  elseif a == "clear" then
    m = 0; np.store.set("m", "0")
  end
  np.refresh()
end

function view()
  local done = 0
  local kids = { np.ui.sect{ text = "出门清单" } }
  for i, name in ipairs(ITEMS) do
    local on = has(i)
    if on then done = done + 1 end
    kids[#kids + 1] = np.ui.row{ text = (on and "√ " or "· ") .. name,
                                 sub = on and "已完成" or "待办", action = "t" .. i }
  end
  kids[#kids + 1] = np.ui.card{ children = {
    np.ui.kv{ label = "完成进度", value = tostring(done) .. " / " .. #ITEMS },
    np.ui.kv{ label = "状态", value = done == #ITEMS and "全部带齐" or "还差 " .. (#ITEMS - done) .. " 项" },
  } }
  kids[#kids + 1] = np.ui.btn{ text = "全部清空", action = "clear" }
  return np.ui.frame{ children = kids }
end
