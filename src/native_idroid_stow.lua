-- Native stow and completed FOB guide recovery share the same modal checks.
-- C++ supplies the requested operation and any verified ACC player index.
-- Only a matching completed-guide lease permits releasing tutorial mode.
local ui = TppUiCommand
local function off(value) return value == false or value == 0 end
local function on(value) return value == true or value == 1 end
if type(ui) ~= 'table' or type(ui.IsMbDvcTerminalOpened) ~= 'function'
        or not on(ui.IsMbDvcTerminalOpened())
        or type(ui.IsShowPopup) ~= 'function' or not off(ui.IsShowPopup())
        or (ui.IsShowBonusPopup ~= nil and (type(ui.IsShowBonusPopup) ~= 'function'
            or not off(ui.IsShowBonusPopup()))) then
    return 'already closed or overlay'
end

if requireCabin or playerIndex ~= nil or completedGuideEligible then
    if type(TppMission) ~= 'table' or type(TppMission.IsHelicopterSpace) ~= 'function'
            or type(vars) ~= 'table' or type(vars.missionCode) ~= 'number'
            or not on(TppMission.IsHelicopterSpace(vars.missionCode))
            or type(TppSequence) ~= 'table' or type(TppSequence.GetCurrentSequenceName) ~= 'function'
            or TppSequence.GetCurrentSequenceName() ~= 'Seq_Game_MainGame' then
        return 'different owner'
    end
end

-- AndCheckStatus also returns false if the local player is unavailable.
-- Require the exact index from the typed native player and skin transaction.
if playerIndex ~= nil then
    if type(PlayerInfo) ~= 'table' or type(PlayerInfo.GetLocalPlayerIndex) ~= 'function'
            or type(PlayerInfo.AndCheckStatus) ~= 'function' or type(PlayerStatus) ~= 'table'
            or type(PlayerStatus.SUBJECT) ~= 'number' then return 'unknown owner' end
    if PlayerInfo.GetLocalPlayerIndex() ~= playerIndex then return 'different owner' end
    local subject = PlayerInfo.AndCheckStatus{PlayerStatus.SUBJECT}
    if type(subject) ~= 'boolean' then return 'unknown owner' end
    if stowAction == 'stop' and subject then return 'waiting player owner' end
end

local completed = completedGuideEligible == true
    and type(gvars) == 'table' and gvars.trm_fobTutorialState == 127
    and type(mvars) == 'table' and not mvars.heliSpace_nowMissionListGuidance
    and type(ui.SetTutorialMode) == 'function'
if stowAction == 'guide' then
    if not completed then return 'active guide' end
    ui.SetTutorialMode(false)
    return 'released'
end
local close
if stowAction == 'close' then close = ui.CloseMbDvcTerminal
elseif stowAction == 'stop' then close = ui.StopMbDvcTerminal end
if type(close) ~= 'function' then return 'unavailable' end
if completed then ui.SetTutorialMode(false) end
close()
return completed and 'completed guide closed' or 'requested'
