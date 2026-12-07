EnablePrimaryMouseButtonEvents(true)
config = {}
vars = {}

local configPath = "%1"
local loaded = false
local lastLoadError

local function loadConfig()
    if loaded then
        return true
    end

    local nextConfig, nextVars = {}, {}
    local ok, err = pcall(function()
        dofile(configPath)
        dofile(rec_path)
        bindkeys(nextConfig, nextVars)
    end)
    if not ok then
        if err ~= lastLoadError then
            OutputLogMessage("Calvin waiting for configuration: " .. tostring(err) .. "\n")
            lastLoadError = err
        end
        return false
    end

    -- Older settings files can contain a value above the desktop editor's maximum.
    if nextVars.y_sensitive > 2 then
        nextVars.y_sensitive = 2
    end
    config, vars = nextConfig, nextVars
    loaded = true
    lastLoadError = nil
    OutputLogMessage("Calvin launcher ready\n")
    return true
end

function OnEvent(event, arg)
    if event == "PROFILE_ACTIVATED" then
        EnablePrimaryMouseButtonEvents(true)
        loadConfig()
        return
    end
    if event ~= "MOUSE_BUTTON_PRESSED" and event ~= "MOUSE_BUTTON_RELEASED" then
        return
    end
    if not loadConfig() then
        return
    end

    for _,key in pairs(config["keys"]) do
        buttonconfig = config[key]
        if arg == buttonconfig["button"] then
            match = true
            for _,modifier in pairs(buttonconfig["modifier"]) do
                if not IsModifierPressed(modifier) then
                    match = false
                end
            end
            if match then
                local func = _G[buttonconfig["funcPress"]]
                if func and event=="MOUSE_BUTTON_PRESSED" then
                    func(vars)
                    return
                else
                    func = _G[buttonconfig["funcRelease"]]
                    if func then
                        func(vars)
                        return
                    end
                end
            end
        end
    end
end

loadConfig()
