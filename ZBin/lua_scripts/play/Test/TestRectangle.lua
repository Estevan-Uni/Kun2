-- wang lijie write
-- go rectangle and avoid restricted zone to test ground
local testPos = {
    CGeoPoint:new_local(6000,4500),
    CGeoPoint:new_local(6000,1950),
    CGeoPoint:new_local(4050,1950),
    CGeoPoint:new_local(4050,-1950),
    CGeoPoint:new_local(6000,-1950),
    CGeoPoint:new_local(6000,-4500),
    CGeoPoint:new_local(-6000,-4500),
    CGeoPoint:new_local(-6000,-1950),
    CGeoPoint:new_local(-4050,-1950),
    CGeoPoint:new_local(-4050,1850),
    CGeoPoint:new_local(-6000,1850),
    CGeoPoint:new_local(-6000,4500)
}

gPlayTable.CreatePlay{      

    firstState = "pos1",
    
    ["pos1"] = {
        switch = function()
            if bufcnt(player.toTargetDist('Goalie')<10, 10) then
                return "pos2"
            end
        end,

        Goalie = task.goCmuRush(testPos[1],0),
        match = ""
    },
    
    ["pos2"] = {
        switch = function()
            if bufcnt(player.toTargetDist('Goalie')<10, 10) then
                return "pos3"
            end
        end,
        Goalie = task.goCmuRush(testPos[2],0),
        match = ""
    },
    
    ["pos3"] = {
        switch = function()
            if bufcnt(player.toTargetDist('Goalie')<10, 10) then
                return "pos4"
            end
        end,
        Goalie = task.goCmuRush(testPos[3],0),
        match = ""
    },

    ["pos4"] = {
        switch = function()
            if bufcnt(player.toTargetDist('Goalie')<10, 10) then
                return "pos5"
            end
        end,
        Goalie = task.goCmuRush(testPos[4],0),
        match = ""
    },

    ["pos5"] = {
        switch = function()
            if bufcnt(player.toTargetDist('Goalie')<10, 10) then
                return "pos6"
            end
        end,
        Goalie = task.goCmuRush(testPos[5],0),
        match = ""
    },

    ["pos6"] = {
        switch = function()
            if bufcnt(player.toTargetDist('Goalie')<10, 10) then
                return "pos7"
            end
        end,
        Goalie = task.goCmuRush(testPos[6],0),
        match = ""
    },

    ["pos7"] = {
        switch = function()
            if bufcnt(player.toTargetDist('Goalie')<10, 10) then
                return "pos8"
            end
        end,
        Goalie = task.goCmuRush(testPos[7],0),
        match = ""
    },

    ["pos8"] = {
        switch = function()
            if bufcnt(player.toTargetDist('Goalie')<10, 10) then
                return "pos9"
            end
        end,
        Goalie = task.goCmuRush(testPos[8],0),
        match = ""
    },

    ["pos9"] = {
        switch = function()
            if bufcnt(player.toTargetDist('Goalie')<10, 10) then
                return "pos10"
            end
        end,
        Goalie = task.goCmuRush(testPos[9],0),
        match = ""
    },

    ["pos10"] = {
        switch = function()
            if bufcnt(player.toTargetDist('Goalie')<10, 10) then
                return "pos11"
            end
        end,
        Goalie = task.goCmuRush(testPos[10],0),
        match = ""
    },

    ["pos11"] = {
        switch = function()
            if bufcnt(player.toTargetDist('Goalie')<10, 10) then
                return "pos12"
            end
        end,
        Goalie = task.goCmuRush(testPos[11],0),
        match = ""
    },

    ["pos12"] = {
        switch = function()
            if bufcnt(player.toTargetDist('Goalie')<10, 10) then
                return "pos1"
            end
        end,
        Goalie = task.goCmuRush(testPos[12],0),
        match = ""
    },
    name = "TestRectangle",
    applicable ={
        exp = "a",
        a = true
    },
    attribute = "attack",
    timeout = 99999
    }


 
