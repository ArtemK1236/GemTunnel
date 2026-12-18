-- A few grid operations; the game rules are below.
local function grid(w, h, fill)
    local result = {}
    for y = 1, h do
        result[y] = {}
        for x = 1, w do result[y][x] = fill or "." end
    end
    return result
end
local function rows(board)
    local result = {}
    for y, row in ipairs(board) do result[y] = table.concat(row) end
    return result
end
local function put(board, x, y, value)
    if board[y] and board[y][x] then board[y][x] = value end
end
local function copy(board)
    local b = {}
    for y, row in ipairs(board) do b[y] = {table.unpack(row)} end
    return b
end
local dir = {up={0,-1},down={0,1},left={-1,0},right={1,0}}
local function clamp(n, lo, hi) return math.max(lo, math.min(hi, n)) end
local function value(board,x,y) return board[y] and board[y][x] end
local Game = {}; Game.__index = Game
-- Dig through soil, collect six gemstones and reach the green exit.
-- A limited battery makes efficient routes important.
local level={
"#############",
"#PtttGtttttt#",
"#tt#ttt#tGtt#",
"#tGttttttttt#",
"#tttt##ttttt#",
"#ttttttttGtt#",
"#tGttttttttt#",
"#tttttGttttE#",
"#############"}
function Game.new()
    local s=setmetatable({w=13,h=9,x=2,y=2,energy=48,left=0,done=false},Game)
    s.board=grid(s.w,s.h)
    for y,row in ipairs(level) do for x=1,#row do
        local c=row:sub(x,x); s.board[y][x]=c=="P" and "." or c
        if c=="G" then s.left=s.left+1 end
    end end; return s
end
function Game:command(c)
    if self.done then return end
    local d=dir[c]; if not d then return end
    local x,y=self.x+d[1],self.y+d[2]; local t=value(self.board,x,y)
    if not t or t=="#" or (t=="E" and self.left>0) then return end
    self.x,self.y=x,y; self.energy=self.energy-1
    if t=="G" then self.left=self.left-1 end
    if t=="E" then self.done=true; self.result="All gems delivered!"
    else self.board[y][x]="."
        if self.energy<=0 then self.done=true; self.result="Battery empty" end
    end
end
function Game:tick() end
function Game:state()
    local b=copy(self.board); put(b,self.x,self.y,"P")
    return rows(b),(self.result or "Dig, collect gems, then exit").." | Gems left "..self.left.." | Energy "..self.energy
end
return Game
