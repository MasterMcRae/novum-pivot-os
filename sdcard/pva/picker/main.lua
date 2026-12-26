-- 随机点名：固定名单，等概率抽一个
math.randomseed(np.now())
local NAMES = { "张工", "李工", "王工", "赵工", "陈工", "刘工", "周工", "吴工" }
local who = "—"
local hits = tonumber(np.store.get("n") or "0")

function on_action(a)
  if a == "pick" then
    who = NAMES[math.random(1, #NAMES)]
    hits = hits + 1
    np.store.set("n", tostring(hits))
  elseif a == "reset" then
    who = "—"; hits = 0; np.store.set("n", "0")
  end
  np.refresh()
end

function view()
  return np.ui.frame{ children = {
    np.ui.sect{ text = "随机点名" },
    np.ui.card{ children = {
      np.ui.label{ text = who, size = 28, align = "center", color = "acc" },
      np.ui.label{ text = "名单共 " .. #NAMES .. " 人", size = 12, align = "center", color = "t3" },
      np.ui.kv{ label = "抽了几次", value = tostring(hits) },
    } },
    np.ui.btn{ text = "抽一个", action = "pick", primary = true },
    np.ui.btn{ text = "清零", action = "reset" },
    np.ui.label{ text = "名单写死在 main.lua 里，改一行即可换人。", size = 12, color = "t3" },
  } }
end
