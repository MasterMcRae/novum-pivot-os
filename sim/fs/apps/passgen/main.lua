-- 随机密码：长度 8/12/16，字符集开关，生成即显示
math.randomseed(np.now())
local LOWER = "abcdefghijkmnpqrstuvwxyz"
local UPPER = "ABCDEFGHJKLMNPQRSTUVWXYZ"
local DIGIT = "23456789"
local SYM   = "!@#$%&*-_=+?"

local len = tonumber(np.store.get("len") or "12")
local useUpper = np.store.get("up") ~= "0"
local useSym = np.store.get("sym") ~= "0"
local out = "点「生成」"

local function gen()
  local pool = LOWER
  if useUpper then pool = pool .. UPPER end
  pool = pool .. DIGIT
  if useSym then pool = pool .. SYM end
  local t = {}
  for i = 1, len do
    local k = math.random(1, #pool)
    t[i] = pool:sub(k, k)
  end
  out = table.concat(t)
end

function on_action(a)
  if a == "gen" then gen()
  elseif a == "len8" then len = 8; np.store.set("len", "8"); gen()
  elseif a == "len12" then len = 12; np.store.set("len", "12"); gen()
  elseif a == "len16" then len = 16; np.store.set("len", "16"); gen()
  elseif a == "up" then
    useUpper = not useUpper
    np.store.set("up", useUpper and "1" or "0"); gen()
  elseif a == "sym" then
    useSym = not useSym
    np.store.set("sym", useSym and "1" or "0"); gen()
  end
  np.refresh()
end

function view()
  return np.ui.frame{ children = {
    np.ui.sect{ text = "随机密码" },
    np.ui.card{ children = {
      np.ui.label{ text = out, size = 20, align = "center", color = "acc" },
      np.ui.label{ text = "长度 " .. len .. " 位", size = 12, align = "center", color = "t3" },
    } },
    np.ui.grid{ cols = 3, children = {
      np.ui.btn{ text = "8 位", action = "len8" },
      np.ui.btn{ text = "12 位", action = "len12" },
      np.ui.btn{ text = "16 位", action = "len16" },
    } },
    np.ui.row{ text = "大写字母", sub = useUpper and "开" or "关", action = "up" },
    np.ui.row{ text = "符号", sub = useSym and "开" or "关", action = "sym" },
    np.ui.btn{ text = "生成一个", action = "gen", primary = true },
    np.ui.label{ text = "全部在本机生成，不联网、不落盘。", size = 12, color = "t3" },
  } }
end
