-- 口算练习：60 秒，四选一，最高分记忆
math.randomseed(np.now())
local left = 60
local score = 0
local run = false
local q, ans, opts = "", 0, {}

local function make()
  local op = math.random(1, 3)
  local a, b = math.random(2, 19), math.random(2, 19)
  if op == 1 then
    q = a .. " + " .. b; ans = a + b
  elseif op == 2 then
    if b > a then a, b = b, a end
    q = a .. " - " .. b; ans = a - b
  else
    local x, y = math.random(2, 9), math.random(2, 9)
    q = x .. " × " .. y
    ans = x * y
  end
  opts = { ans }
  while #opts < 4 do
    local v = ans + math.random(-9, 9)
    if v ~= ans and v >= 0 then
      local dup = false
      for _, o in ipairs(opts) do if o == v then dup = true end end
      if not dup then opts[#opts + 1] = v end
    end
  end
  for i = #opts, 2, -1 do
    local j = math.random(1, i)
    opts[i], opts[j] = opts[j], opts[i]
  end
end

local function reset()
  left = 60; score = 0; run = false; make()
end

np.every(1000, function()
  if not run then return end
  left = left - 1
  if left <= 0 then
    left = 0; run = false
    local best = tonumber(np.store.get("best") or "0")
    if score > best then np.store.set("best", tostring(score)) end
  end
  np.refresh()
end)

function on_action(a)
  if a == "go" then
    if not run then reset(); run = true end
  elseif a:sub(1,1) == "a" then
    if run then
      if tonumber(a:sub(2)) == ans then score = score + 1 end
      make()
    end
  end
  np.refresh()
end

make()

function view()
  local best = tonumber(np.store.get("best") or "0")
  local kids = {
    np.ui.sect{ text = "口算练习" },
    np.ui.card{ children = {
      np.ui.label{ text = run and q or "准备好了吗", size = 24, align = "center", color = "acc" },
      np.ui.label{ text = "剩余 " .. left .. " 秒 / 答对 " .. score,
                   size = 12, align = "center", color = "t3" },
    } },
  }
  if run then
    local btns = {}
    for i = 1, 4 do btns[i] = np.ui.btn{ text = tostring(opts[i]), action = "a" .. opts[i] } end
    kids[#kids + 1] = np.ui.grid{ cols = 2, children = btns }
  else
    kids[#kids + 1] = np.ui.btn{ text = "开始 60 秒", action = "go", primary = true }
  end
  kids[#kids + 1] = np.ui.kv{ label = "最高分", value = tostring(best) }
  return np.ui.frame{ children = kids }
end
