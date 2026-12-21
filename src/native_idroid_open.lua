-- The fresh, owned VR handset request is admitted by native_actions.cpp.
-- Retail still owns terminal availability and all tutorial progression.
local function off(value) return value == false or value == 0 end
local function on(value) return value == true or value == 1 end
local helicopter = false
if type(Player) == 'table' and type(Player.GetGameObjectIdIsRiddenToLocal) == 'function'
        and type(Tpp) == 'table' and type(Tpp.IsHelicopter) == 'function'
        and type(vars) == 'table' then
    local ridden = Player.GetGameObjectIdIsRiddenToLocal()
    helicopter = type(ridden) == 'number' and ridden ~= 65535
        and vars.playerVehicleGameObjectId == ridden and Tpp.IsHelicopter(ridden) == true
end
if type(TppUiCommand.StartMbDvcTerminal) == 'function'
        and off(TppUiCommand.IsMbDvcTerminalOpened())
        and off(TppUiCommand.IsShowPopup())
        and (TppUiCommand.IsShowBonusPopup == nil or (type(TppUiCommand.IsShowBonusPopup) == 'function'
            and off(TppUiCommand.IsShowBonusPopup())))
        and off(TppSave.IsSaving())
        and off(gvars.ini_isTitleMode) and off(DemoDaemon.IsDemoPlaying())
        and on(TppSequence.IsMissionPrepareFinished())
        and off(TppMission.IsHelicopterSpace(vars.missionCode))
        and vars.missionCode ~= 10010
        and TppSequence.GetCurrentSequenceName():match('^Seq_Game_')
        and (helicopter or on(PlayerInfo.AndCheckStatus{PlayerStatus.NORMAL_ACTION})
            or on(PlayerInfo.AndCheckStatus{PlayerStatus.ON_VEHICLE})
            or (PlayerStatus.ON_HORSE ~= nil
                and on(PlayerInfo.AndCheckStatus{PlayerStatus.ON_HORSE}))) then
    TppUiCommand.StartMbDvcTerminal()
    return helicopter and 'opened-flight' or 'opened'
end
return 'owner changed'
