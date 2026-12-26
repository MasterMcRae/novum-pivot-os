-- 纪念日：四个固定日期，用纯算术换算到今天还差几天
local EVENTS = {
  { "元旦", 1, 1 }, { "劳动节", 5, 1 }, { "国庆", 10, 1 }, { "圣诞", 12, 25 },
}
local pick = 1

local function civil(z)                       -- 天数 -> 年 / 月 / 日
  z = z + 719468
  local era = math.floor(z / 146097)
  local doe = z - era * 146097
  local yoe = math.floor((doe - math.floor(doe / 1460) + math.floor(doe / 36524)
                          - math.floor(doe / 146096)) / 365)
  local y = yoe + era * 400
  local doy = doe - (365 * yoe + math.floor(yoe / 4) - math.floor(yoe / 100))
  local mp = math.floor((5 * doy + 2) / 153)
  local d = doy - math.floor((153 * mp + 2) / 5) + 1
  local m = mp + (mp < 10 and 3 or -9)
  if m <= 2 then y = y + 1 end
  return y, m, d
end

local function ordinal(y, m, d)               -- 年 / 月 / 日 -> 天数
  if m <= 2 then y = y - 1 end
  local era = math.floor(y / 400)
  local yoe = y - era * 400
  local mp = m + (m > 2 and -3 or 9)
  local doy = math.floor((153 * mp + 2) / 5) + d - 1
  local doe = yoe * 365 + math.floor(yoe / 4) - math.floor(yoe / 100) + doy
  return era * 146097 + doe - 719468
end

local function days_to(mon, day)
  local today = math.floor((np.now() + 8 * 3600) / 86400)
  local y = civil(today)
  local t = ordinal(y, mon, day)
  if t < today then t = ordinal(y + 1, mon, day) end
  return t - today
end

function on_action(a)
  if a:sub(1,1) == "e" then pick = tonumber(a:sub(2)) or pick end
  np.refresh()
end

function view()
  local kids = { np.ui.sect{ text = "纪念日" } }
  for i, e in ipairs(EVENTS) do
    kids[#kids + 1] = np.ui.row{ text = e[1],
      sub = e[2] .. " 月 " .. e[3] .. " 日 / 还有 " .. days_to(e[2], e[3]) .. " 天",
      action = "e" .. i }
  end
  kids[#kids + 1] = np.ui.card{ children = {
    np.ui.label{ text = days_to(EVENTS[pick][2], EVENTS[pick][3]) .. " 天",
                 size = 28, align = "center", color = "acc" },
    np.ui.label{ text = EVENTS[pick][1] .. " 倒计时", size = 12, align = "center", color = "t3" },
  } }
  kids[#kids + 1] = np.ui.label{ text = "日期写在包内，跨年自动顺延到下一次。", size = 12, color = "t3" }
  return np.ui.frame{ children = kids }
end
