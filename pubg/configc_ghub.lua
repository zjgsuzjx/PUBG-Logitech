configc_path = "%1"
rec_path = "%2"
weapon_path = "%3"
weapons = weapons or {}

function round(n)
    return math.floor(n+0.5)
end

function parse_bullets(t, count)
    if count <= 0 then
        return {}
    end
    local t1 = {}
    local t2 = {}
    for i=1, count do
        local movey = 0
        for index,value in ipairs(t) do
            if i >= value[1] and not (index==#t) and i < t[index+1][1] then
                movey = value[2] 
                break
            elseif index==#t and i >= value[1] then
                movey = value[2]
            end
        end
        t1[i] = movey
    end
    t2[1] = t1[1]
    for i=2, #t1 do
        t2[i] = t2[i-1] + t1[i]
    end
    return t2
end

local function parse_weapons()
    local previous = weapons
    weapons = {}
    local ok, err = pcall(function()
        dofile(weapon_path)
        for _, weapon in pairs(weapons) do
            weapon.ballistic = parse_bullets(weapon.ballistic, weapon.max)
        end
    end)
    if not ok then
        weapons = previous
        error(err)
    end
end

function reloadconfig()
    local nextConfig, nextVars = {}, {}
    local ok, err = pcall(function()
        dofile(configc_path)
        bindkeys(nextConfig, nextVars)
    end)
    if ok then
        config, vars = nextConfig, nextVars
    else
        OutputLogMessage("Configuration reload failed: %s\n", tostring(err))
    end
end

local function read_recognition(vars)
    if not pcall(dofile, rec_path) then
        return false
    end
    vars.weapon = rweapon
    vars.pose = rpose
    vars.scope = rscope
    vars.a1 = ra1
    vars.a2 = ra2
    vars.a4 = ra4
    return true
end

function leftbutton(vars)
    vars.left = true
    if vars.autorecognize and not read_recognition(vars) then
        return
    end

    vars.start_time = GetRunningTime()
    vars.current_time = vars.start_time
    if ads(vars) and weapons[vars.weapon] and vars.pose > 0 then
        shooting(vars)
    end
end

function leftbutton_release(vars)
    vars.left = false
end

function rightbutton(vars)
    vars.right = true
end

function rightbutton_release(vars)
    if vars.autorecognize then
        read_recognition(vars)
    end
    vars.right = false
end

function ads(vars)
    if vars.adsmode == "HOLD" then
        return vars.right
    else
        return true
    end
end

function shooting(vars)
    vars.ycounter = 0
    repeat
        if not dorecoil(vars) then break end
    until not IsMouseButtonPressed(1)
end

local function multiplier(values, index)
    return values and tonumber(values[index]) or 1
end

function get_realY(vars, y)
    local weapon = weapons[vars.weapon]
    local realy = y * multiplier(weapon.scope_sensitive, vars.scope + 1)
                    * multiplier(weapon.pose_sensitive, vars.pose)
                    * multiplier(weapon.a1_sensitive, vars.a1 + 1)
                    * multiplier(weapon.a2_sensitive, vars.a2 + 1)
                    * multiplier(weapon.a4_sensitive, vars.a4 + 1)
    return round(realy / vars.y_sensitive)
end

function dorecoil(vars)
    if vars.debug then
        OutputLogMessage("---Recoil---\n")
    end

    if vars.current_time and vars.debug then
        OutputLogMessage("Loading: " .. GetRunningTime() - vars.current_time .. "\n")
    end

    vars.current_time = GetRunningTime()

    local movex = 0
    local movey = 0
    if vars.debug then
        movex = vars.xbase
    end
    if vars.autorecognize then
        if not pcall(dofile, rec_path) or rweapon ~= vars.weapon then
            return false
        end
        if rpose > 0 then
            vars.pose = rpose
        end
    end

    local weapon = weapons[vars.weapon]
    if not weapon or weapon.speed <= 0 then
        return false
    end

    local elapsed = vars.current_time - vars.start_time
    local step = math.ceil(math.max(1, elapsed) / weapon.speed)
    if step > weapon.max or not weapon.ballistic[step] then
        if vars.debug then
            OutputLogMessage("Finished\n")
        end
        return false
    end

    movey = round(elapsed / (weapon.speed * step) * weapon.ballistic[step]) - vars.ycounter
    local realy = get_realY(vars, movey)

    if vars.autorecognize and step > 3 then
        realy = realy + ry
        movex = rx + movex
    end

    movex = round(movex)
    realy = round(realy)

    if vars.debug then
        OutputLogMessage("AutoRecognize: " .. tostring(vars.autorecognize) .. "\n")
        OutputLogMessage("Weapon: " .. vars.weapon .. "\n")
        OutputLogMessage("Scope: " .. vars.scope .. "\n")
        OutputLogMessage("Pose: " .. vars.pose .. "\n")
        OutputLogMessage("Attachment 1: " .. vars.a1 .. "\n")
        OutputLogMessage("Attachment 2: " .. vars.a2 .. "\n")
        OutputLogMessage("Step: " .. step .. "\n")
        OutputLogMessage("Move: " .. movex .. ":" .. movey .. "realY:" .. realy .. "\n")
        OutputLogMessage("rx: " .. rx .. "\n")
        OutputLogMessage("ry: " .. ry .. "\n")
    end
 
    MoveMouseRelative(movex, realy)
    vars.ycounter = vars.ycounter + movey
    Sleep(%4)
    --SetMKeyState(3)
    return true
end

function bindkeys(config,vars)
    config["lctrl,lshift,lalt+6"] = {
        button = 6,
        modifier = {"lctrl","lshift","lalt"},
        funcPress = "reloadconfig",
    }
    config["+1"] = {
        button = 1,
        modifier = {},
        funcPress = "leftbutton",
        funcRelease = "leftbutton_release",
    }
    config["+2"] = {
        button = 2,
        modifier = {},
        funcPress = "rightbutton",
        funcRelease = "rightbutton_release",
    }
    config["keys"]={"+1","+2","lctrl,lshift,lalt+6"}
    vars["left"]=false
    vars["right"]=false
    vars["ycounter"]=0
    vars["autorecognize"]=1
    vars["adsmode"]="%5"
    vars["weapon"]="none"
    vars["scope"]=1
    vars["a1"]=1
    vars["a2"]=1
    vars["a4"]=1
    vars["pose"]=1
    vars["scope_sensitive"]=%6
    vars["y_sensitive"]=math.max(0.01, math.min(%7, 2))
    vars["debug"]=%8
    vars["xbase"]=%9
    parse_weapons()
end
