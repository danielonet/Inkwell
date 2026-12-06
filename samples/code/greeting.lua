-- A small Lua sample for trying out the colors.
--[[ Counts the greetings it has given. ]]
local Greeter = {}
Greeter.__index = Greeter

function Greeter.new(name)
  return setmetatable({ name = name, count = 0 }, Greeter)
end

function Greeter:greet(loud)
  self.count = self.count + 1
  local text = string.format("Hello, %s! (greeting number %d)", self.name, self.count)
  if loud then
    return text:upper()
  end
  return text
end

local greeter = Greeter.new("Haiku")
for _, word in ipairs({ "one", "two", "three" }) do
  print(greeter:greet(#word > 3))
end
local nothing = nil
print(nothing == nil and 'no greeting' or 0x10)
