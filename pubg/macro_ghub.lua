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
    local sensitivity = tonumber(nextVars.y_sensitive) or 1
    nextVars.y_sensitive = sensitivity > 0 and math.max(0.01, math.min(sensitivity, 2)) or 1
    config, vars = nextConfig, nextVars
    loaded = true
    lastLoadError = nil
    OutputLogMessage("Calvin launcher ready\n")
    return true
end

function OnEvent(event, arg)
    if event == "PROFILE_ACTIVATED" then
        EnablePrimaryMouseButtonEvents(true)
        loaded = false
        loadConfig()
        return
    end
    if event == "PROFILE_DEACTIVATED" then
        loaded = false
        return
    end
    if event ~= "MOUSE_BUTTON_PRESSED" and event ~= "MOUSE_BUTTON_RELEASED" then
        return
    end
    if not loadConfig() then
        return
    end

    for _, key in ipairs(config.keys) do
        local binding = config[key]
        if arg == binding.button then
            local matches = true
            for _, modifier in ipairs(binding.modifier) do
                if not IsModifierPressed(modifier) then
                    matches = false
                    break
                end
            end
            if matches then
                local callback = event == "MOUSE_BUTTON_PRESSED" and "funcPress" or "funcRelease"
                local handler = _G[binding[callback] or ""]
                if handler then
                    handler(vars)
                    return
                end
            end
        end
    end
end

loadConfig()
