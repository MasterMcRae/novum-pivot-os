-- 文本统计：字符 / 汉字 / 词 / 行，内置三段样例
local SAMPLES = {
  "开源掌上系统，应用与硬件解耦，按 320×480 原生设计。",
  "The quick brown fox jumps over the lazy dog. Pack my box with five dozen jugs.",
  "第一行：结构清晰。\n第二行：排版克制。\n第三行：留白优先。",
}
local pick = 1

local function stats(s)
  local chars = utf8.len(s) or #s
  local cjk, words, lines = 0, 0, 1
  for _, cp in utf8.codes(s) do
    if cp >= 0x4E00 and cp <= 0x9FFF then cjk = cjk + 1 end
    if cp == 10 then lines = lines + 1 end
  end
  local latin = 0
  for w in s:gmatch("[%a%d']+") do latin = latin + 1 end
  return chars, cjk, latin, lines
end

function on_action(a)
  if a:sub(1,1) == "s" then pick = tonumber(a:sub(2)) or pick end
  np.refresh()
end

function view()
  local s = SAMPLES[pick]
  local c, cjk, w, l = stats(s)
  return np.ui.frame{ children = {
    np.ui.sect{ text = "文本统计" },
    np.ui.card{ children = { np.ui.label{ text = s, size = 14, color = "t2" } } },
    np.ui.grid{ cols = 3, children = {
      np.ui.btn{ text = "样例 1", action = "s1" },
      np.ui.btn{ text = "样例 2", action = "s2" },
      np.ui.btn{ text = "样例 3", action = "s3" },
    } },
    np.ui.card{ children = {
      np.ui.kv{ label = "字符数", value = tostring(c) },
      np.ui.kv{ label = "汉字数", value = tostring(cjk) },
      np.ui.kv{ label = "英文词", value = tostring(w) },
      np.ui.kv{ label = "行数", value = tostring(l) },
    } },
  } }
end
