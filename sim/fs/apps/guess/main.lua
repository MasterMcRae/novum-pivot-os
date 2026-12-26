-- 猜数字：1-100，键盘输入，提示偏大偏小，记录最少次数
math.randomseed(np.now())
local secret = math.random(1, 100)
local typed = ""
local msg = "输入 1-100 的数字"
local tries = 0
local best = tonumber(np.store.get("best") or "0")

local function newgame()
  secret = math.random(1, 100)
  typed = ""; tries = 0; msg = "输入 1-100 的数字"
end

local function submit()
  local v = tonumber(typed)
  if not v or v < 1 or v > 100 then msg = "请输入 1-100"; typed = ""; return end
  tries = tries + 1
  if v == secret then
    msg = "猜对了，用了 " .. tries .. " 次"
    if best == 0 or tries < best then best = tries; np.store.set("best", tostring(best)) end
  elseif v < secret then msg = v .. " 小了，再大一点"
  else msg = v .. " 大了，再小一点" end
  typed = ""
end

function on_action(a)
  if a == "new" then newgame()
  elseif a == "ok" then submit()
  elseif a == "cl" then typed = ""
  elseif a:sub(1,1) == "k" then
    if #typed < 3 then typed = typed .. a:sub(2) end
  end
  np.refresh()
end

function view()
  local keys = {}
  for i = 1, 9 do keys[i] = np.ui.btn{ text = tostring(i), action = "k" .. i } end
  keys[10] = np.ui.btn{ text = "0", action = "k0" }
  keys[11] = np.ui.btn{ text = "清空", action = "cl" }
  keys[12] = np.ui.btn{ text = "确定", action = "ok", primary = true }
  return np.ui.frame{ children = {
    np.ui.sect{ text = "猜数字" },
    np.ui.card{ children = {
      np.ui.label{ text = typed == "" and "—" or typed, size = 28, align = "center", color = "acc" },
      np.ui.label{ text = msg, size = 14, align = "center", color = "t2" },
    } },
    np.ui.grid{ cols = 3, children = keys },
    np.ui.kv{ label = "已猜次数", value = tostring(tries) },
    np.ui.kv{ label = "最少次数", value = best == 0 and "—" or tostring(best) },
    np.ui.btn{ text = "换一个数", action = "new" },
  } }
end
