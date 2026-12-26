-- 记忆卡：英文单词牌组，翻面 / 下一个 / 记住了
local DECK = {
  { "anchor", "锚；主播" }, { "bracket", "支架；括号" }, { "carve", "雕刻" },
  { "dwell", "居住；细想" }, { "ember", "余烬" }, { "fathom", "英寻；彻底理解" },
  { "gauge", "量规；估计" }, { "hinge", "铰链；关键" }, { "ivory", "象牙" },
  { "joist", "托梁" }, { "kettle", "水壶" }, { "lattice", "格构" },
}
local i = 1
local shown = false
local known = tonumber(np.store.get("k") or "0")

function on_action(a)
  if a == "flip" then shown = not shown
  elseif a == "next" then
    i = i % #DECK + 1
    shown = false
  elseif a == "prev" then
    i = i - 1
    if i < 1 then i = #DECK end
    shown = false
  elseif a == "know" then
    known = known + 1
    np.store.set("k", tostring(known))
    i = i % #DECK + 1
    shown = false
  end
  np.refresh()
end

function view()
  local c = DECK[i]
  return np.ui.frame{ children = {
    np.ui.sect{ text = "记忆卡" },
    np.ui.card{ children = {
      np.ui.label{ text = shown and c[2] or c[1], size = 28, align = "center", color = "acc" },
      np.ui.label{ text = (shown and "释义" or "单词") .. " / 第 " .. i .. " 张，共 " .. #DECK,
                   size = 12, align = "center", color = "t3" },
    } },
    np.ui.btn{ text = shown and "看单词" or "看释义", action = "flip", primary = true },
    np.ui.grid{ cols = 3, children = {
      np.ui.btn{ text = "上一张", action = "prev" },
      np.ui.btn{ text = "记住了", action = "know" },
      np.ui.btn{ text = "下一张", action = "next" },
    } },
    np.ui.kv{ label = "累计记住", value = tostring(known) .. " 张" },
  } }
end
