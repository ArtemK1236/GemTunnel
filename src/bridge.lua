local Game = require("game")
local game = Game.new()
local started, paused = false, false

function game_command(command, x, y)
    if command == "restart" then
        game = Game.new()
        started, paused = false, false
    elseif command == "pause" then
        paused = not paused
    elseif not paused and not game.done then
        started = true
        game:command(command, x, y)
    end
end

function game_tick()
    if started and not paused and not game.done then game:tick() end
end

function game_state()
    local rows, status = game:state()
    if paused then status = status .. " | PAUSED"
    elseif not started then status = status .. " | Press a key to start" end
    return rows, status
end
