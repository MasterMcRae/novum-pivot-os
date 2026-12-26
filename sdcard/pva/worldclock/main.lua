-- 世界时钟：固定五城，按 UTC 偏移换算，30 秒自刷
local CITIES = {
  { "成都", 8 }, { "东京", 9 }, { "伦敦", 0 }, { "纽约", -5 }, { "洛杉矶", -8 },
}

local function hhmm(off)
  local s = np.now() + off * 3600
  local h = math.floor(s % 86400 / 3600)
  local m = math.floor(s % 3600 / 60)
  return string.format("%02d:%02d", h, m)
end

local function daytag(off)
  local s = np.now() + off * 3600
  local d = math.floor(s / 86400)
  local loc = math.floor((np.now() + 8 * 3600) / 86400)
  if d == loc then return "今天" end
  return d > loc and "明天" or "昨天"
end

np.every(30000, function() np.refresh() end)

function view()
  local rows = {}
  for i, c in ipairs(CITIES) do
    rows[i] = np.ui.kv{ label = c[1], value = hhmm(c[2]) .. "  " .. daytag(c[2]),
                        color = i == 1 and "acc" or "t1" }
  end
  return np.ui.frame{ children = {
    np.ui.sect{ text = "世界时钟" },
    np.ui.card{ children = {
      np.ui.label{ text = hhmm(8), size = 28, align = "center", color = "acc" },
      np.ui.label{ text = "本地时间 / UTC+8", size = 12, align = "center", color = "t3" },
    } },
    np.ui.card{ children = rows },
    np.ui.label{ text = "时间为 UTC 偏移换算，不含夏令时。", size = 12, color = "t3" },
  } }
end
