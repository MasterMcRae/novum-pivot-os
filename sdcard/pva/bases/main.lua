-- 进制转换：十进制键盘输入，同屏显示 16 / 8 / 2 进制
local typed = "0"

local function val()
  local v = tonumber(typed)
  if not v then return 0 end
  if v > 4294967295 then v = 4294967295 end
  return math.floor(v)
end

function on_action(a)
  if a == "cl" then typed = "0"
  elseif a == "bs" then
    typed = typed:sub(1, #typed - 1)
    if typed == "" then typed = "0" end
  elseif a:sub(1,1) == "k" then
    local d = a:sub(2)
    if typed == "0" then typed = d else typed = typed .. d end
    if #typed > 10 then typed = typed:sub(1, 10) end
  end
  np.refresh()
end

function view()
  local v = val()
  local bin = ""
  if v == 0 then bin = "0" else
    local x = v
    while x > 0 do
      bin = tostring(x % 2) .. bin
      x = math.floor(x / 2)
    end
  end
  local keys = {}
  for i = 1, 9 do keys[i] = np.ui.btn{ text = tostring(i), action = "k" .. i } end
  keys[10] = np.ui.btn{ text = "清空", action = "cl" }
  keys[11] = np.ui.btn{ text = "0", action = "k0" }
  keys[12] = np.ui.btn{ text = "退格", action = "bs" }
  return np.ui.frame{ children = {
    np.ui.sect{ text = "进制转换" },
    np.ui.card{ children = {
      np.ui.label{ text = typed, size = 24, align = "right", color = "acc" },
      np.ui.kv{ label = "十六进制", value = "0x" .. string.format("%X", v) },
      np.ui.kv{ label = "八进制", value = "0" .. string.format("%o", v) },
      np.ui.kv{ label = "二进制", value = bin },
    } },
    np.ui.grid{ cols = 3, children = keys },
  } }
end
