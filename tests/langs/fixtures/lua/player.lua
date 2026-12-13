local Player = {}
Player.__index = Player

--[[
function Player.ghost()
end
]]

function Player.new(name)
  local self = setmetatable({}, Player)
  self.name = name
  return self
end

function Player:greet()
  if self.name then
    print("function fake() end")
  end
  for i = 1, 3 do
    print(i)
  end
end

local function clamp(value, low, high)
  if value < low then return low end
  return math.min(value, high)
end

function Player:update(dt) self.time = dt end

return Player
