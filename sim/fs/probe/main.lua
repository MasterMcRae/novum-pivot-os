local closed = (os == nil) and (io == nil) and (require == nil) and (load == nil) and (dofile == nil) and (debug == nil)
local spins, hogs = 0, 0
function view()
  return np.ui.frame{ children = {
    np.ui.label{ text = closed and 'locked' or 'leaky' },
    np.ui.label{ text = tostring(spins) .. '/' .. tostring(hogs) },
  } }
end
function on_action(a)
  if a == 'spin' then spins = spins + 1; while true do end end
  if a == 'hog' then hogs = hogs + 1; local t = {}; for i = 1, 40 do t[i] = string.rep('x', 128 * 1024) end end
  if a == 'touch' then spins = spins + 1 end
end
