package.path="src/?.lua;"..package.path
local Game=require("game")
local g=Game.new(); g:command("up"); assert(g.energy==48)
g:command("right"); assert(g.board[2][3]=="." and g.energy==47)
g:command("right"); g:command("right"); g:command("right")
assert(g.left==5)
-- Search for a route that collects the nearest gem, then reaches the exit.
local choices={{"up",0,-1},{"down",0,1},{"left",-1,0},{"right",1,0}}
local function distance_path(goal)
    local q={{g.x,g.y,{}}}; local h=1; local visited={[g.x..","..g.y]=true}
    while q[h] do
        local p=q[h]; h=h+1
        if g.board[p[2]][p[1]]==goal then return p[3] end
        for _,d in ipairs(choices) do
            local x,y=p[1]+d[2],p[2]+d[3]; local k=x..","..y
            local c=g.board[y] and g.board[y][x]
            if c and c~="#" and (c~="E" or goal=="E") and not visited[k] then
                visited[k]=true; local path={table.unpack(p[3])}; path[#path+1]=d[1]
                q[#q+1]={x,y,path}
            end
        end
    end
end
while g.left>0 and not g.done do for _,d in ipairs(assert(distance_path("G"))) do g:command(d) end end
for _,d in ipairs(assert(distance_path("E"))) do g:command(d) end
assert(g.done and g.left==0 and g.result=="All gems delivered!")

-- Generated sequences check renderer compatibility and stable terminal state.
local function verify(game)
    local board, status = game:state()
    assert(type(status)=="string" and #status>0)
    assert(#board==game.h and #board>0)
    for _, row in ipairs(board) do
        assert(type(row)=="string" and #row==game.w)
        assert(not row:find("[^%.#=~t PXOxoBG+!EH*VC]"))
    end
    return table.concat(board) .. status
end
math.randomseed(2026)
local options={"up","down","left","right","action","click"}
local checks=0
for _=1,50 do
    local game=Game.new()
    verify(game)
    for _=1,200 do
        local old=verify(game)
        local terminal=game.done
        game:command(options[math.random(#options)],math.random(game.w),math.random(game.h))
        game:tick()
        local new=verify(game)
        if terminal then assert(old==new,"Terminal state changed") end
        checks=checks+1
    end
end
print("All tests passed: "..checks.." generated command/tick checks.")
