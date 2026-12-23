-- ESR - ZoneRanking Integration Bridge: thin UE4SS Lua loader wrapper.
-- All native logic lives in ESRZoneRankingBridgeCore.dll.

local function try_load()
    if not package or type(package.loadlib) ~= "function" then
        return false, "package.loadlib is not available in this UE4SS Lua build"
    end
    local candidates = {
        "ESRZoneRankingBridgeCore.dll",
        ".\\ESRZoneRankingBridgeCore.dll",
    }
    local errors = {}
    for _, path in ipairs(candidates) do
        local fn, err = package.loadlib(path, "luaopen_esrbridge")
        if fn then
            local ok, callErr = pcall(fn)
            if ok then return true, path end
            return false, "bridge entry failed: " .. tostring(callErr)
        end
        errors[#errors + 1] = path .. ": " .. tostring(err)
    end
    return false, table.concat(errors, "; ")
end

local ok, info = try_load()
if ok then
    print("[ESRZR] ESR-ZoneRanking-Bridge core requested (" .. tostring(info) .. ")\n")
else
    print("[ESRZR] ESR-ZoneRanking-Bridge loader failed: " .. tostring(info) .. "\n")
end
