-- 迷你待办：示范字符串键值持久化与动态列表
local N = 5
local items = {}
for i = 1, N do
  items[i] = { text = np.store.get("t" .. i) or "", done = np.store.get("d" .. i) == "1" }
end

local function save()
  for i = 1, N do
    np.store.set("t" .. i, items[i].text)
    np.store.set("d" .. i, items[i].done and "1" or "0")
  end
end

local PRESET = { "喝水", "看 20 页书", "整理桌面", "走 3000 步", "早点睡" }

function on_action(a)
  local i = tonumber(a:match("^t(%d)$"))
  if i then
    if items[i].text == "" then
      items[i].text = PRESET[i]
    else
      items[i].done = not items[i].done
    end
    save()
  elseif a == "clear" then
    for k = 1, N do items[k] = { text = "", done = false } end
    save()
  end
  np.refresh()
end

function view()
  local rows = {}
  local leftn = 0
  for i = 1, N do
    local it = items[i]
    if it.text ~= "" and not it.done then leftn = leftn + 1 end
    rows[#rows + 1] = np.ui.row{
      text = it.text ~= "" and it.text or ("空位 " .. i),
      sub = it.text == "" and "点一下填入示例" or (it.done and "已完成" or "待完成"),
      color = it.done and "t3" or "t1",
      action = "t" .. i,
    }
  end
  local kids = {
    np.ui.sect{ text = "还剩 " .. leftn .. " 项" },
  }
  for _, r in ipairs(rows) do kids[#kids + 1] = r end
  kids[#kids + 1] = np.ui.btn{ text = "全部清空", action = "clear" }
  return np.ui.frame{ children = kids }
end
