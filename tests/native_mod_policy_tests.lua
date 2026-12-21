return function(godSource, interruptionSource, openSource, stowSource)
    local checks = 0
    local function check(value, reason) assert(value, reason); checks = checks + 1 end
    local function run(source, env)
        local chunk = assert(loadstring(source))
        setfenv(chunk, env)
        return chunk()
    end
    local owners = {['TppDemo.lua'] = true}
    local env = {type = type, requested = true, vars = {missionCode = 10195},
        gvars = {ini_isTitleMode = false}, TppMission = {IsFOBMission = function() return false end},
        TppGameStatus = {
            Set = function(owner, status) check(status == 'S_DISABLE_PLAYER_DAMAGE', 'Only player damage is protected'); owners[owner] = true end,
            Reset = function(owner, status) check(status == 'S_DISABLE_PLAYER_DAMAGE', 'Only owned player-damage status is released'); owners[owner] = nil end}}
    check(run(godSource, env) == 'enabled' and owners.MGS5VR_GodMode, 'Single-player toggle applies native protection')
    env.requested = false
    check(run(godSource, env) == 'disabled' and not owners.MGS5VR_GodMode, 'Toggle Off releases its own protection')
    check(owners['TppDemo.lua'], 'Native cinematic protection remains')
    env.requested = true; env.TppMission.IsFOBMission = function() return true end
    check(run(godSource, env) == 'disabled' and not owners.MGS5VR_GodMode, 'FOB keeps retail damage policy')
    env.TppMission.IsFOBMission = function() return false end; env.gvars.ini_isTitleMode = true
    check(run(godSource, env) == 'disabled', 'Title cannot acquire protection')
    env.gvars.ini_isTitleMode = false; env.vars.missionCode = 10010
    check(run(godSource, env) == 'disabled', 'Hospital authored damage remains retail')
    env.vars.locationCode = 30; env.mvars = {doesPlayerVolginRide = true}
    local sequence = 'Seq_Game_VolginRide'
    env.TppSequence = {GetCurrentSequenceName = function() return sequence end}
    check(run(godSource, env) == 'enabled' and owners.MGS5VR_GodMode, 'Requested God mode protects the native horse escape')
    sequence = 'Seq_Game_GunTutorial'
    check(run(godSource, env) == 'disabled' and not owners.MGS5VR_GodMode, 'Returning to a hospital lesson releases only the mod owner')
    local open, stops, failure = true, 0, false
    local interruption = {type = type,
        TppMission = {IsGameOver = function() return failure end},
        TppUiCommand = {IsMbDvcTerminalOpened = function() return open end,
            StopMbDvcTerminal = function() stops = stops + 1; open = false end}}
    check(run(interruptionSource, interruption) == 'unchanged' and open and stops == 0, 'Ordinary iDroid is preserved')
    failure = true
    check(run(interruptionSource, interruption) == 'closed' and not open and stops == 1, 'Native mission failure stows the owned UI terminal')
    check(run(interruptionSource, interruption) == 'closed' and stops == 1, 'Repeated failure pump does not reopen or repeat Stop')
    interruption.TppMission.IsGameOver = nil
    check(run(interruptionSource, interruption) == 'unchanged' and stops == 1, 'Missing state cannot invent a mission failure')
    local ridden, vehicle, isHelicopter = 7168, 7168, true
    interruption.fieldHandset = true
    interruption.vars = {playerVehicleGameObjectId = vehicle}
    interruption.Player = {GetGameObjectIdIsRiddenToLocal = function() return ridden end}
    interruption.Tpp = {IsHelicopter = function(id) return id == vehicle and isHelicopter end}
    open = true
    check(run(interruptionSource, interruption) == 'boarding-closed' and not open and stops == 2,
        'Boarding the exact native helicopter stows a field-owned handset')
    open = true; interruption.fieldHandset = false
    check(run(interruptionSource, interruption) == 'unchanged' and open and stops == 2,
        'A fresh handset opened aboard remains available')
    interruption.PlayerStatus = {NORMAL_ACTION = 1}
    local onFoot = false
    interruption.PlayerInfo = {AndCheckStatus = function() return onFoot end}
    ridden = 65535; interruption.vars.playerVehicleGameObjectId = 65535
    check(run(interruptionSource, interruption) == 'unchanged' and open,
        'An incomplete exit animation cannot retire the on-board handset lease')
    onFoot = true
    check(run(interruptionSource, interruption) == 'returned-to-field' and open and stops == 2,
        'Completed on-foot exit returns ownership to the field without closing the handset')
    interruption.vars.playerVehicleGameObjectId = vehicle
    check(run(interruptionSource, interruption) == 'unchanged' and open,
        'A stale vehicle identity cannot complete the field ownership handoff')
    interruption.fieldHandset = true; ridden = vehicle
    check(run(interruptionSource, interruption) == 'boarding-closed' and not open and stops == 3,
        'A second pickup stows the handset after the field handoff')
    open = true
    interruption.fieldHandset = true; isHelicopter = false
    check(run(interruptionSource, interruption) == 'unchanged' and open,
        'Vehicle and horse rides do not acquire the helicopter stow policy')
    isHelicopter = true; ridden = 65535
    check(run(interruptionSource, interruption) == 'unchanged' and open,
        'A stale vehicle variable without a local passenger cannot stow the handset')
    ridden = vehicle + 1
    check(run(interruptionSource, interruption) == 'unchanged' and open,
        'Mismatched local passenger and vehicle identities cannot stow the handset')
    ridden = vehicle
    interruption.TppUiCommand.StopMbDvcTerminal = function() stops = stops + 1 end
    check(run(interruptionSource, interruption) == 'pending' and open,
        'Unacknowledged native Stop retains ownership for the next pump')
    local function opening(changes)
        local state = {posture = 'horse', sequence = 'Seq_Game_IDroidTutorial', mission = 10020,
            open = false, popup = false, saving = false, title = false, demo = false,
            prepared = true, helicopter = false, starts = 0}
        for key, value in pairs(changes or {}) do state[key] = value end
        local openingEnv = {type = type, vars = {missionCode = state.mission},
            gvars = {ini_isTitleMode = state.title},
            PlayerStatus = {NORMAL_ACTION = 'normal', ON_VEHICLE = 'vehicle', ON_HORSE = 'horse'},
            PlayerInfo = {AndCheckStatus = function(status) return status[1] == state.posture end},
            TppSave = {IsSaving = function() return state.saving end},
            DemoDaemon = {IsDemoPlaying = function() return state.demo end},
            TppMission = {IsHelicopterSpace = function(code)
                check(code == state.mission, 'Availability uses the actual mission'); return state.helicopter end},
            TppSequence = {IsMissionPrepareFinished = function() return state.prepared end,
                GetCurrentSequenceName = function() return state.sequence end},
            TppUiCommand = {IsMbDvcTerminalOpened = function() return state.open end,
                IsShowPopup = function() return state.popup end,
                StartMbDvcTerminal = function() state.starts = state.starts + 1; state.open = true end}}
        if state.unregisteredHorse then openingEnv.PlayerStatus.ON_HORSE = nil end
        if state.riddenHelicopter then
            openingEnv.vars.playerVehicleGameObjectId = 7168
            openingEnv.Player = {GetGameObjectIdIsRiddenToLocal = function()
                return state.mismatchedPassenger and 7169 or 7168 end}
            openingEnv.Tpp = {IsHelicopter = function(id) return id == 7168 end}
        end
        if state.missingStart then openingEnv.TppUiCommand.StartMbDvcTerminal = nil end
        if state.bonus then openingEnv.TppUiCommand.IsShowBonusPopup = function() return state.bonus end end
        if state.failedRead then openingEnv.TppUiCommand.IsShowPopup = function() return nil end end
        local expectedSequence = state.sequence
        local result = run(openSource, openingEnv)
        check(openingEnv.vars.missionCode == state.mission and state.sequence == expectedSequence,
            'Opening cannot advance mission or tutorial state')
        return result, state
    end
    for _, posture in ipairs{'normal', 'vehicle', 'horse'} do
        local result, state = opening{posture = posture}
        check(result == 'opened' and state.open and state.starts == 1,
            'Normal, vehicle and native horse states admit the owned handset request')
    end
    local flightResult, flightState = opening{posture = 'other', riddenHelicopter = true}
    check(flightResult == 'opened-flight' and flightState.open and flightState.starts == 1,
        'A fresh request aboard the exact field helicopter opens a new handset lease')
    local numeric, numericState = opening{title = 0, popup = 0, prepared = 1, open = 0, helicopter = 0}
    check(numeric == 'opened' and numericState.starts == 1, 'Numeric native flags admit a verified field opening')
    for _, changes in ipairs{{posture = 'other'}, {popup = true}, {saving = true}, {title = true},
            {failedRead = true}, {prepared = 0}, {bonus = 1}, {bonus = true},
            {demo = true}, {prepared = false}, {helicopter = true}, {mission = 10010},
            {sequence = 'Seq_Demo_ArrivalInAfghanistan'}, {unregisteredHorse = true},
            {missingStart = true}, {open = true},
            {posture = 'other', riddenHelicopter = true, mismatchedPassenger = true},
            {posture = 'other', riddenHelicopter = true, demo = true},
            {posture = 'other', riddenHelicopter = true, helicopter = true}} do
        local result, state = opening(changes)
        check(result == 'owner changed' and state.starts == 0,
            'Unavailable or changed native owner never starts the handset')
    end
    local function stow(options)
        local calls = {}
        local state = {
            type = type, stowAction = options.action, playerIndex = options.player,
            requireCabin = options.cabin, completedGuideEligible = options.eligible,
            vars = {missionCode = 40010}, gvars = {trm_fobTutorialState = options.fob},
            mvars = {heliSpace_nowMissionListGuidance = options.guidance},
            TppSequence = {GetCurrentSequenceName = function() return options.sequence or 'Seq_Game_MainGame' end},
            TppMission = {IsHelicopterSpace = function() return options.heli end},
            PlayerStatus = {SUBJECT = 56},
            PlayerInfo = {GetLocalPlayerIndex = function() return 0 end,
                AndCheckStatus = function(status) check(status[1] == 56, 'Read only the SUBJECT status'); return options.subject end},
            TppUiCommand = {
                IsMbDvcTerminalOpened = function() return options.open end,
                IsShowPopup = function() return options.popup end,
                CloseMbDvcTerminal = function() calls[#calls+1] = 'close' end,
                StopMbDvcTerminal = function() calls[#calls+1] = 'stop' end,
                SetTutorialMode = function(value) check(value == false, 'Release only'); calls[#calls+1] = 'release' end
            }}
        if options.bonus ~= nil then state.TppUiCommand.IsShowBonusPopup = function() return options.bonus end end
        if options.missingStop then state.TppUiCommand.StopMbDvcTerminal = nil end
        local reply = run(stowSource, state)
        check(state.gvars.trm_fobTutorialState == options.fob, 'Stow never edits the saved lesson state')
        return reply, table.concat(calls, ',')
    end
    local function expectStow(options, expected, expectedCalls)
        local reply, calls = stow(options)
        check(reply == expected and calls == expectedCalls, 'Stow result ' .. reply .. ' calls ' .. calls)
    end
    local acc = {action = 'close', player = 0, heli = 1, open = 1, popup = 0, subject = true}
    expectStow(acc, 'requested', 'close')
    acc.action = 'stop'
    expectStow(acc, 'waiting player owner', '')
    acc.subject = false
    expectStow(acc, 'requested', 'stop')
    acc.subject = nil
    expectStow(acc, 'unknown owner', '')
    acc.player = 1
    expectStow(acc, 'different owner', '')
    local guide = {action = 'guide', eligible = true, heli = true, open = true, popup = false, fob = 127}
    expectStow(guide, 'released', 'release')
    guide.action = 'stop'
    expectStow(guide, 'completed guide closed', 'release,stop')
    for _, changed in ipairs{{fob = 126}, {guidance = true}, {eligible = false}} do
        local lesson = {}
        for k,v in pairs(guide) do lesson[k] = v end
        for k,v in pairs(changed) do lesson[k] = v end
        expectStow(lesson, 'requested', 'stop')
        lesson.action = 'guide'
        expectStow(lesson, 'active guide', '')
    end
    guide.missingStop = true
    expectStow(guide, 'unavailable', '')
    guide.missingStop = false
    guide.heli = 0
    expectStow(guide, 'different owner', '')
    guide.heli = true
    guide.sequence = 'Seq_Game_WeaponCustomize'
    expectStow(guide, 'different owner', '')
    guide.sequence = nil
    for _, action in ipairs{'guide', 'close', 'stop'} do
        guide.action = action
        guide.bonus = 1
        expectStow(guide, 'already closed or overlay', '')
        guide.bonus = false
        guide.popup = nil
        expectStow(guide, 'already closed or overlay', '')
        guide.popup = 1
        expectStow(guide, 'already closed or overlay', '')
        guide.popup = false
        guide.open = 0
        expectStow(guide, 'already closed or overlay', '')
        guide.open = true
    end
    expectStow({action = 'close', open = true, popup = false}, 'requested', 'close')
    return 'Native mod policy contracts passed: ' .. checks
end
