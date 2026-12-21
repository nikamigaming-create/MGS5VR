"""Local Windows adapters: native read-only observation and semantic OpenXR input."""
from __future__ import annotations

import base64
import hashlib
import importlib.util
import io
import json
import math
import os
import pathlib
import re
import subprocess
import time

from .core import ActionPrerequisiteChanged, BlankCompositorFrame, BotFault, atomic_json, matches, scene
from .operator_recovery import CapturePairInvalidated, CaptureRecoveryResult, recover_capture_once
from .semantic_action import execute_action
from .startup_evidence import StartupEvidence
from .input_evidence import (
    ControlSampleUnavailable, authoritative_context, authoritative_controls,
    channel, finite_number, fresh_control_observation,
    held_input_evidence, released_cinematic_pause_return, released_field_state,
    released_startup_observation, require_presentation_transition, reviewed_action_packet,
    sampled_release_keys, scripted_horse_fire_owner, static_grip_capture_allowed,
    vehicle_weapon_test_drawn, vehicle_weapon_test_owner, vehicle_weapon_test_ready,
    vehicle_wheel_test_owner,
)

ROOT = pathlib.Path(__file__).resolve().parents[2]


def load_tool(name, filename):
    spec = importlib.util.spec_from_file_location(name, ROOT / "tools" / filename)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def digest(path):
    with pathlib.Path(path).open("rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()


def game_identity(game):
    game = pathlib.Path(game).resolve()
    if (game / 'MgsGroundZeroes.exe').is_file():
        from .ground_zeroes import game_identity as gz_identity
        return gz_identity(game)
    # Exact executable path and process creation time prevent PID reuse. This
    # is read-only process inventory, never Windows keyboard/focus automation.
    script = ("Get-CimInstance Win32_Process -Filter \"Name='mgsvtpp.exe'\" | "
              "Where-Object { $mgsProcess=Get-Process -Id $_.ProcessId -ErrorAction SilentlyContinue; $mgsProcess -and !$mgsProcess.HasExited } | "
              "Select-Object ProcessId,ExecutablePath,CreationDate | ConvertTo-Json -Compress")
    result = subprocess.run(["powershell.exe", "-NoProfile", "-NonInteractive", "-Command", script],
                            capture_output=True, text=True, check=True, timeout=10,
                            creationflags=subprocess.CREATE_NO_WINDOW)
    rows = json.loads(result.stdout or "null") or []
    if isinstance(rows, dict):
        rows = [rows]
    rows = [r for r in rows if r.get("ExecutablePath") and
            pathlib.Path(r["ExecutablePath"]).resolve() == game / "mgsvtpp.exe"]
    if len(rows) != 1:
        raise BotFault("Expected one live MGSV process at the configured game directory")
    return {"game": "tpp", "process": rows[0],
            "exe_sha256": digest(game / "mgsvtpp.exe"),
            "dll_sha256": digest(game / "dinput8.dll"),
            "controls_sha256": digest(game / "mgs5vr-controls.ini"),
            "config_sha256": digest(game / "mgs5vr.ini")}


class InputLease:
    def __init__(self):
        self.stream = None

    def __enter__(self):
        import msvcrt
        path = pathlib.Path(os.environ["LOCALAPPDATA"]) / "MGS5VR" / "gameplay-bot.lock"
        path.parent.mkdir(parents=True, exist_ok=True)
        self.stream = path.open("a+b")
        self.stream.seek(0, 2)
        if self.stream.tell() == 0:
            self.stream.write(b"0")
            self.stream.flush()
        self.stream.seek(0)
        try:
            msvcrt.locking(self.stream.fileno(), msvcrt.LK_NBLCK, 1)
        except OSError as error:
            self.stream.close()
            self.stream = None
            raise BotFault("Another maintained bot owns the input lease") from error
        # Older private tools do not participate in this lease. Refuse known
        # legacy input owners rather than pretending they have been excluded.
        script = "Get-CimInstance Win32_Process -Filter \"Name='python.exe'\" | Where-Object { $_.CommandLine -match 'gameplay-runner\\.py' } | Select-Object -ExpandProperty ProcessId"
        try:
            result = subprocess.run(["powershell.exe", "-NoProfile", "-Command", script],
                                    capture_output=True, text=True, check=True, timeout=10,
                                    creationflags=subprocess.CREATE_NO_WINDOW)
            if result.stdout.strip():
                raise BotFault("Legacy gameplay runner is active; release that owner first")
        except BaseException:
            self.__exit__(None, None, None)
            raise
        return self

    def __exit__(self, *_):
        if self.stream:
            import msvcrt
            self.stream.seek(0)
            msvcrt.locking(self.stream.fileno(), msvcrt.LK_UNLCK, 1)
            self.stream.close()
            self.stream = None


class NativeReader:
    def __init__(self, timeout=2.):
        self.module = load_tool("mgs5vr_native_reader", "native-actions.py")
        self.timeout = timeout
        self._readonly_scripts = frozenset(("inspect-bot-state",
            (ROOT / "tools/scenario-state.lua").read_text(encoding="utf-8")))

    def read(self, script):
        # Each request is fully correlated; an ambiguous response is never
        # replayed as an action. Callers submit authored observations or named
        # render diagnostics from an explicitly selected bounded test case.
        return self._read(script, self.timeout)

    def read_startup_observation(self, script):
        # A retail title load can stall the Lua queue beyond its ordinary 2 s
        # budget. Extend only the response deadline of this ONE correlated
        # authored observation; never resubmit a timed-out request. Unrecognized
        # Lua, input:* and diagnostics mutations cannot enter this path.
        if script not in self._readonly_scripts:
            raise BotFault("Startup observation requires an exact known read-only script")
        return self._read(script, 8., readonly_startup=True)

    def _read(self, script, response_timeout, *, readonly_startup=False):
        native = self.module
        request = time.time_ns()
        payload = script.encode("utf-8")
        started = time.monotonic()
        with native.connect(self.timeout) as pipe:
            pipe.write(native.REQUEST.pack(request, len(payload)) + payload)
            deadline = time.monotonic() + response_timeout
            try:
                response, status, length, queued, execution = native.RESPONSE.unpack(
                    native.read_exact(pipe, native.RESPONSE.size, deadline))
                if response != request or length > native.MAX_SCRIPT:
                    raise BotFault("Native response identity/size mismatch")
                body = native.read_exact(pipe, length, deadline).decode("utf-8")
            except RuntimeError as error:
                if readonly_startup and str(error) == "native action response timed out; action completion is unknown":
                    raise BotFault("Native read-only startup observation timed out after 8 seconds; request not replayed") from error
                raise
        if status:
            raise BotFault(f"Native observation rejected: {status}: {body}")
        return json.loads(body), {"seconds": time.monotonic()-started,
                                  "queued_ms": queued, "execution_us": execution,
                                  "response_timeout_seconds": response_timeout,
                                  "readonly_startup": readonly_startup}


def rotate(q, v):
    x, y, z, w = q
    a, b, c = v
    t = [2*(y*c-z*b), 2*(z*a-x*c), 2*(x*b-y*a)]
    return [a+w*t[0]+y*t[2]-z*t[1], b+w*t[1]+z*t[0]-x*t[2], c+w*t[2]+x*t[1]-y*t[0]]


class Live:
    def __init__(self, proxy, game, bindings, events, *, operator=None):
        self.events, self.game, self.bindings = events, pathlib.Path(game), bindings
        self.native = NativeReader()
        self._operator_factory = None
        if operator is None:
            operator_type = load_tool("mgs5vr_operator", "record-simulator.py").Operator
            proxy_path = pathlib.Path(proxy)
            self._operator_factory = lambda: operator_type(proxy_path)
            self.operator = self._operator_factory()
        else:
            self.operator = operator
        self._capture_recovery_used = False
        self.held = {}
        self.transport_error = None
        self.last_tick = None
        self.lua_script = (ROOT / "tools/scenario-state.lua").read_text(encoding="utf-8")
        self.identity = game_identity(game)
        self.startup_evidence = StartupEvidence(self.game / "mgs5vr.log", self.identity["process"]["CreationDate"])
        self.background_check = None
        self.pose_recording = False
        self.opened_menu = None
        from .presentation import PresentationGuard
        self.presentation_guard = PresentationGuard()
        self.process_handle = None
        import ctypes
        from ctypes import wintypes
        self.kernel = ctypes.WinDLL("kernel32", use_last_error=True)
        self.kernel.OpenProcess.argtypes = [wintypes.DWORD, wintypes.BOOL, wintypes.DWORD]
        self.kernel.OpenProcess.restype = wintypes.HANDLE
        self.kernel.WaitForSingleObject.argtypes = [wintypes.HANDLE, wintypes.DWORD]
        self.kernel.CloseHandle.argtypes = [wintypes.HANDLE]
        self.process_handle = self.kernel.OpenProcess(0x100000, False, self.identity["process"]["ProcessId"])
        if not self.process_handle:
            self.operator.close()
            raise BotFault("Cannot retain the game process generation")

    @staticmethod
    def text_result(result):
        return json.loads(next(block["text"] for block in result.get("content", []) if block.get("type") == "text"))

    def ready(self, timeout=60.):
        deadline = time.monotonic() + timeout
        last_error = None
        while True:
            try:
                state = self.text_result(self.call("get_session_info", {}))
                if state.get("state", {}).get("name") == "XR_SESSION_STATE_FOCUSED":
                    break
            except (RuntimeError, TimeoutError, json.JSONDecodeError) as error:
                # An exited owner and an uncertain transport cannot become
                # ready by sleeping. Do not spend sixty seconds rediscovering it.
                if (getattr(self, 'transport_error', None)
                        or (getattr(self, 'process_handle', None)
                            and self.kernel.WaitForSingleObject(self.process_handle, 0) != 258)):
                    raise
                last_error = str(error)
            if time.monotonic() >= deadline:
                raise BotFault("XR readiness deadline: " + str(last_error))
            time.sleep(.25)
        head = self.text_result(self.call("get_head_pose", {"base_space": "local"}))
        flags = head.get("flags", {})
        if not (flags.get("position_valid") and flags.get("orientation_valid")):
            # A newly installed simulator can start without tracked devices.
            # Explicit simulated poses establish tracking; never label an
            # invalid-pose black compositor capture a successful baseline.
            self.call("set_head_pose", {"base_space": "local", "position": [0., 1.6, 0.], "orientation": [0., 0., 0., 1.]})
            for hand, x in (("left", -.2), ("right", .2)):
                for kind in ("grip", "aim"):
                    self.call("set_controller_pose", {"hand": hand, "pose_type": kind, "base_space": "view",
                                                       "position": [x, -.25, -.45], "orientation": [0., 0., 0., 1.]})
        self.events.emit("runtime_ready", state=state, initialized_simulated_tracking=not flags.get("position_valid"))
        # XR focus can precede the retail game's Lua initialization. Only the
        # native fast read is safe here; a full scenario query would queue on
        # Lua and consume the short observation deadline during normal startup.
        while True:
            startup, timing = self.native.read("inspect-bot-state")
            if startup.get("lua_ready", True) is True:
                self.events.emit("native_ready", state=startup, transport=timing)
                break
            if time.monotonic() >= deadline:
                raise BotFault("Native Lua readiness deadline; no gameplay input sent")
            time.sleep(min(.25, max(0., deadline-time.monotonic())))

    def call(self, suffix, args):
        if self.transport_error:
            raise BotFault("Operator transport needs recovery after: " + self.transport_error)
        if self.kernel.WaitForSingleObject(self.process_handle, 0) != 258:
            raise BotFault("Game process exited; refuse input in another session")
        started = time.monotonic()
        self.events.emit("rpc_started", tool=suffix, arguments=args)
        try:
            # Loading can delay an otherwise neutral release acknowledgement.
            # Give release-only RPCs the normal transport budget. Nonzero
            # actions retain their short deadline and independent input expiry;
            # no timed-out request is replayed or followed by queued actions.
            input_action = suffix == "set_controller_input" and args.get("value") != 0
            latest = getattr(self, 'latest_state', {})
            fast_field = latest.get('scene') == 'gameplay' and latest.get('menu') is False
            result = self.operator.call("openxr_" + suffix, args,
                                        timeout=2. if input_action or fast_field else 15.)
        except TimeoutError as error:
            # A timed-out capture can leave the serialized transport blocked.
            # Never queue a chain of releases/actions behind unknown work. Each
            # nonzero channel also has its own operator-side expiry.
            self.transport_error = str(error)
            self.events.emit("operator_transport_failed", tool=suffix, error=self.transport_error)
            factory = getattr(self, "_operator_factory", None)
            if factory is None:
                raise
            result = recover_capture_once(self, suffix, args, error, make_operator=factory)
        # Binary captures are stored separately, never duplicated in JSONL.
        self.events.emit("rpc_completed", tool=suffix, seconds=time.monotonic()-started)
        return result

    def observe(self, native=False, *, fast_only=False):
        if native and fast_only:
            raise BotFault("Fast-only observation cannot request a Lua snapshot")
        if self.background_check:
            self.background_check()
        if self.kernel.WaitForSingleObject(self.process_handle, 0) != 258:
            raise BotFault("Original game process exited")
        state, timing = self.native.read("inspect-bot-state")
        tick = state["now_ms"]
        if self.last_tick is not None and tick <= self.last_tick:
            raise BotFault("Native state is stale or the session clock changed")
        self.last_tick = tick
        state["scene"] = scene(state)
        state["transport"] = timing
        if state.get("title") is True or state.get("title_cabin") is True:
            state.update(self.startup_evidence.read())
        controls = state.get("controls") or {}
        native_presentation = state.get("camera_active") is False and all(
            state.get(key) is False for key in ("loading", "title", "menu", "demo"))
        if (native or native_presentation) and not fast_only:
            if released_startup_observation(state, getattr(self, "held", {})):
                state["native"], state["lua_transport"] = self.native.read_startup_observation(self.lua_script)
                if state["lua_transport"]["seconds"] > self.native.timeout:
                    self.events.emit("startup_observation_wait", native_tick=tick,
                                     transport=state["lua_transport"], request_replayed=False)
            else:
                state["native"], state["lua_transport"] = self.native.read(self.lua_script)
            state["scene"] = scene(state)
        editor=state.get("controls_editor")
        if isinstance(editor,dict) and editor.get("visible"):
            # VR off has no native first-person publication. The editor still
            # has its own current spatial surface; expose that diagnostic to
            # UI inspections without inventing a skin, head or hand sample.
            state["rendered"]=state.get("rendered") or {}
            state["rendered"]["controls_editor"]=editor
        self.events.emit("observation", state=state)
        self.latest_state = state
        observer = getattr(self, 'state_observer', None)
        if observer is not None:
            observer(state)
        return state

    def capture(self, label, *, static_grips=False):
        if self.held and not static_grips:
            raise BotFault("Release input before a blocking compositor capture")
        recording = getattr(self, "held_action_recording", None)
        if self.held and static_grips and recording is not None:
            state = self.observe(native=True)
            if not static_grip_capture_allowed(self.held, state, self.bindings):
                raise BotFault("Recorded held inspection still requires sampled ready/support grips only")
            recording.check()
            # Actual run 163607 blocked the compositor backend for 15 seconds
            # during a held inspection. The continuous native eye take records
            # this action without that RPC. This checkpoint is NOT a still,
            # stereo pass, or final-compositor observation.
            self.events.emit("action_video_checkpoint", label=label, state=state,
                             source="native_source_eye_before_runtime_composition",
                             video=str(recording.segments[-1]["video"]),
                             final_compositor_captured=False, visual_acceptance="pending_recorded_frame_review")
            return []
        deadline = time.monotonic() + 2.
        while True:
            state = self.observe(native=True)
            if self.held and not static_grip_capture_allowed(self.held, state, self.bindings):
                raise BotFault("Only sampled stationary weapon-ready/support grips permit an optic inspection capture")
            try:
                captures = self._capture_once(label, static_grip_state=state if static_grips else None)
            except CapturePairInvalidated as error:
                self.events.emit("capture_pair_restart", label=label,
                                 partial_captures=error.captures,
                                 native_tick=error.state.get("now_ms"))
                # Reobserve both the native state and both eyes. Keep the
                # existing presentation deadline and guard unchanged.
                continue
            except BlankCompositorFrame as error:
                error.state = state
                raise
            if self.presentation_guard.admit(captures, state):
                return captures
            if time.monotonic() >= deadline:
                self.events.emit("presentation_failed", label=label, captures=captures,
                                 reason="A compositor eye froze during live gameplay or across a native scene/menu/hand change")
                raise BotFault("Stale compositor view: an eye stopped updating; stop the test loop")
            time.sleep(.1)

    def _capture_once(self, label, *, static_grip_state=None):
        if self.held and (static_grip_state is None or not static_grip_capture_allowed(self.held, static_grip_state, self.bindings)):
            raise BotFault("Release input before a blocking compositor capture")
        if not re.fullmatch(r"[a-zA-Z0-9_-]{1,100}", label):
            raise BotFault("Invalid evidence label")
        if self.pose_recording:
            self.pose_snapshot(label)
        captures = []
        for eye in ("left", "right"):
            if self.held and static_grip_state is not None:
                sampled = self.observe(native=True)
                if not static_grip_capture_allowed(self.held, sampled, self.bindings):
                    raise BotFault("Static grip expired or gameplay input changed during optic capture")
            result = self.call("capture_composited_image", {"eye": eye})
            recovered = result if isinstance(result, CaptureRecoveryResult) else None
            if recovered is not None:
                result = recovered.mcp_result
            block = next((b for b in result.get("content", []) if b.get("type") == "image"), None)
            if not block:
                raise BotFault("Compositor returned no image")
            pixels = base64.b64decode(block["data"], validate=True)
            stamp = time.time_ns()
            while True:
                path = self.events.output / f"{label}-{stamp}-{eye}.png"
                try:
                    output = path.open("xb")
                except FileExistsError:
                    # Wall-clock resolution/recovery can repeat a timestamp.
                    # Keep every prior capture immutable, including rejected pairs.
                    stamp += 1
                    continue
                with output:
                    output.write(pixels)
                break
            captures.append(str(path))
            from PIL import Image, ImageStat
            with Image.open(io.BytesIO(pixels)) as frame:
                gray = frame.convert("L")
                maximum = gray.getextrema()[1]
                deviation = ImageStat.Stat(gray).stddev[0]
                metrics = {"size": list(frame.size), "maximum": maximum, "luma_stddev": deviation}
            self.events.emit("capture", eye=eye, path=str(path), sha256=digest(path), source="final_compositor", metrics=metrics,
                             recovered_partial=recovered is not None)
            if maximum <= 3 or deviation < .5:
                raise BlankCompositorFrame(f"Blank/uniform {eye} compositor frame retained at {path}; readiness not proven")
            if recovered is not None:
                self.events.emit("capture_pair_invalidated", label=label, eye=eye,
                                 partial_captures=captures, reason="operator_capture_recovery")
                raise CapturePairInvalidated(captures, recovered.state)
        return captures

    def pose_snapshot(self, label):
        """Save readback for teaching diagrams, with each query timed separately.

        These are operator pose observations, not one atomic rendered-frame
        snapshot. Gameplay zooms must still come from the matching real footage.
        """
        values = []
        queries = [("get_head_pose", {"base_space": "local"})]
        queries += [("get_controller_pose", {"hand": hand, "pose_type": kind, "base_space": "view"})
                    for hand in ("left", "right") for kind in ("grip", "aim")]
        for tool, arguments in queries:
            started = self.events.emit("pose_query_started", label=label, tool=tool, arguments=arguments)
            result = self.text_result(self.call(tool, arguments))
            event = self.events.emit("tracked_pose", label=label, tool=tool, arguments=arguments,
                                     result=result, query_started_qpc_100ns=started.get("qpc_100ns"),
                                     source="operator_readback")
            values.append(event)
        return values

    def input(self, values, duration, *, lease_seconds=None):
        if not .03 <= duration <= 5:
            raise BotFault("Input must have a bounded 0.03..5 second hold")
        lease = duration if lease_seconds is None else lease_seconds
        if not .03 <= lease <= 5:
            raise BotFault("Input expiry must be within 0.03..5 seconds")
        # The operator accepts one channel per RPC. Canonical binding order
        # puts face buttons before their modifiers, leaking an interaction
        # edge while a chord is being formed. Establish Menu, then grip
        # modifiers, before face/stick controls. This is not an atomic API.
        priority = {"Menu": 0, "Grip": 1}
        ordered = sorted(values, key=lambda item: priority.get(item["component"], 2))
        deadline = time.monotonic() + lease
        for value in ordered:
            remaining = deadline - time.monotonic()
            if remaining <= 0:
                raise BotFault("Input expiry elapsed while forming chord")
            key = (value["hand"], value["component"], value.get("sub_component"))
            self.held[key] = value
            # The backend timer is independent of a blocked capture or a dead
            # runner. Chord children expire before their modifiers. Ordinary
            # completion still explicitly releases all channels first.
            modifier_tail = .15 if len(ordered) > 1 and value["component"] in priority else 0.
            self.call("set_controller_input", {**value, "auto_release": True,
                                                "hold_duration": min(5., remaining + modifier_tail)})

    def release(self, *, keep=()):
        # The first release clears every channel retained by an earlier runner.
        # Subsequently a fresh native sample can avoid redundant idle RPCs;
        # owned leases and every observed nonzero channel must still be cleared.
        # A missing/stale audit falls back to full neutralization.
        errors = []
        values = [channel(t) for t in ("a", "b", "x", "y", "left_grip", "right_grip",
                   "left_trigger", "right_trigger", "left_stick_click", "right_stick_click",
                   "left_stick_up", "left_stick_left", "right_stick_up", "right_stick_left", "menu")]
        # Release held face/axis channels before clearing idle channels.
        # Otherwise a moving stick keeps driving Snake while twelve unrelated
        # face/trigger RPCs finish. Still clear every chord child
        # before grip/Menu modifiers to avoid exposing an unmodified action.
        priority = {"Menu": 2, "Grip": 1}
        held = set(self.held)
        required = None
        sampled_tick = None
        released_count = 0
        if getattr(self, '_released_once', False) and not getattr(self, 'transport_error', None):
            try:
                sampled = self.observe()
                active = sampled_release_keys(sampled)
                if active is not None:
                    required = held | active
                    sampled_tick = sampled['controls']['sample_ms']
            except Exception as error:
                self.events.emit('release_audit_unavailable', error=str(error))
        def release_order(item):
            key = (item["hand"], item["component"], item.get("sub_component"))
            return (priority.get(item["component"], 0), key not in held)
        for value in sorted(values, key=release_order):
            key = (value["hand"], value["component"], value.get("sub_component"))
            if key in keep or (required is not None and key not in required):
                continue
            try:
                self._release_channel(value)
                self.held.pop((value["hand"], value["component"], value.get("sub_component")), None)
                released_count += 1
            except Exception as error:
                errors.append(str(error))
        if not errors and required is not None and released_count:
            # Removing idle RPCs also removes their accidental settling delay.
            # Wait for an XR sample made AFTER the releases before another
            # action can resolve its context (e.g. equipment -> gameplay).
            try:
                deadline = time.monotonic() + 1.
                after_release = self.observe()['now_ms']
                while True:
                    sampled = self.observe()
                    active = sampled_release_keys(sampled)
                    if (active is not None and sampled['controls']['sample_ms'] > after_release
                            and not active.difference(keep)):
                        self.events.emit('release_sample_verified', state=sampled)
                        break
                    if time.monotonic() >= deadline:
                        raise BotFault('Released channels did not reach a fresh neutral XR sample')
                    time.sleep(.01)
            except Exception as error:
                errors.append(str(error))
        self.events.emit("neutralized", errors=errors, sampled_tick=sampled_tick,
                         release_scope='full' if required is None else 'held_and_sampled_active')
        if errors:
            self._released_once = False
            raise BotFault("Input release failed: " + errors[0])
        self._released_once = True

    def _release_channel(self, value):
        # v207.1 can explicitly reject a neutral write while the previous
        # independently expiring gesture finishes. That is a known rejection,
        # not an ambiguous completion. Retry only this idempotent zero; never
        # replay a nonzero action or a timed-out/otherwise failed request.
        arguments = {**value, "value": 0, "auto_release": False}
        deadline = time.monotonic() + .5
        attempts = 0
        while True:
            try:
                self.call("set_controller_input", arguments)
                return
            except RuntimeError as error:
                if (str(error) != "Error: Another input gesture is already in progress for this session."
                        or time.monotonic() >= deadline):
                    raise
                attempts += 1
                self.events.emit('release_gesture_busy', channel=arguments, attempt=attempts,
                                 action_replayed=False)
                time.sleep(min(.025, max(0., deadline-time.monotonic())))

    def equipment_select(self, step):
        """Use the real wrist picker, with one independently expiring modifier."""
        category = step.get("category")
        card = step.get("card")
        if category not in ("primary", "secondary", "support", "items") or card not in ("up", "down", "left", "right"):
            raise BotFault("Equipment selection needs a named category and cardinal card")
        actions = {a["name"]: a for a in self.bindings["actions"]}
        modifier, action = actions.get("equipment.open"), actions.get("equipment." + category)
        if not modifier or not modifier.get("modifier") or not modifier.get("bindings") or not action or not action.get("bindings"):
            raise BotFault("The effective wrist picker bindings are unavailable")
        opening, selecting = modifier["bindings"][0], action["bindings"][0]
        if opening["gesture"] != "level" or selecting["gesture"] != "level":
            raise BotFault("Wrist selection requires the established held modifier and category bindings")
        axis = next((a for a in self.bindings["axes"] if a["name"] == "axes.equipment"), None)
        if not axis or axis["source"] != "right_stick":
            raise BotFault("This bounded picker inspection requires the right-stick equipment axis")
        # Resolve every input before dispatch. Unsupported capacitive simulation
        # or an invalid binding cannot partially open the picker.
        held = [channel(t) for t in opening["inputs"]]
        choose = [channel(t) for t in selecting["inputs"]]
        browse = channel(axis["source"] + "_" + card)
        state, controls = fresh_control_observation(self.observe)
        if controls["context"] != "gameplay" or state.get("menu") is not False or state.get("camera_active") is not True:
            raise BotFault("Wrist inspection requires fresh ordinary gameplay")
        self.release()
        deadline = time.monotonic() + 5.
        keep = {(v["hand"], v["component"], v.get("sub_component")) for v in held}
        def sampled(tokens, seconds, context):
            first = None
            while time.monotonic() < deadline:
                current = self.observe()
                sample = held_input_evidence(current, tokens)
                if sample and sample["sampled_context"] == context:
                    first = sample["sample_ms"] if first is None else first
                    if sample["sample_ms"] - first >= math.ceil(seconds * 1000):
                        self.events.emit('equipment_input_checkpoint',tokens=tokens,state=current,
                                         first_sample_ms=first,last_sample_ms=sample['sample_ms'])
                        return current
                else:
                    first = None
                time.sleep(.025)
            raise BotFault("Wrist picker did not establish its sampled input/context before expiry")
        try:
            self.events.emit("semantic_equipment_selection", category=category, card=card,
                             opening=opening, selecting=selecting, axis=axis)
            self.input(held, .2, lease_seconds=5.)
            sampled(opening["inputs"], .2, "equipment")
            self.input(choose, .3, lease_seconds=max(.03, deadline-time.monotonic()))
            sampled(opening["inputs"] + selecting["inputs"], .3, "equipment")
            self.release(keep=keep)
            sampled(opening["inputs"], .3, "equipment")
            self.input([browse], .3, lease_seconds=max(.03, deadline-time.monotonic()))
            sampled(opening["inputs"] + [axis["source"] + "_" + card], .3, "equipment")
        finally:
            self.release()
        return self.observe()

    def execute(self, step):
        if step.get('op') == 'field_pull_dropped_weapon':
            from .field_collection import pull_dropped_weapon
            return pull_dropped_weapon(self,step['equipment'],step['position'])
        if step.get('op') == 'field_pull_golden_crescent':
            from .field_collection import pull_golden_crescent
            return pull_golden_crescent(self)
        if step.get('op') == 'field_hand_throw':
            from .hand_throw import field_throw
            return field_throw(self)
        if step.get('op') == 'rocket_arm_flight':
            from .rocket_arm import inspect_flight
            return inspect_flight(self)
        if step.get('op') == 'commands_select':
            from .commands import select
            return select(self, step)
        if step.get('op') == 'menu_focus_sequence':
            from .menus import focus_sequence
            return focus_sequence(self, step)
        name = step.get('name', '')
        menu_action = step.get('op') == 'action' and (name.startswith('menus.') or name.startswith('idroid.'))
        menu_navigation = step.get('op') == 'menu_navigate' and step.get('owner', 'idroid') == 'idroid'
        if not menu_action and not menu_navigation:
            return self._execute(step)
        state, controls = fresh_control_observation(self.observe, native=True)
        route = (state.get('idroid') is True and state.get('idroid_handheld') is True
                 and state.get('pause') is False
                 and state.get('idroid_menu_routing_available') is True)
        if not route:
            return self._execute(step)
        if step.get('reviewed_action_only') is True:
            # This contract admits one physical face channel. A new modifier
            # requires a separately authored/reviewed case, not an implicit edge.
            raise BotFault('Reviewed handheld menu case requires explicit grip-focus ownership')
        focus = next((a for a in self.bindings['actions'] if a['name'] == 'system.idroid_focus'), None)
        if (not focus or not focus.get('modifier') or len(focus.get('bindings', [])) != 1
                or focus['bindings'][0]['gesture'] != 'level'):
            raise BotFault('Handheld menu action needs one effective held focus modifier')
        native = state.get('native', {})
        if (state.get('gamepad') is not False or native.get('popup') is not False
                or native.get('saving') is not False or state.get('loading') is not False):
            raise BotFault('Handheld menu focus lost its native input owner')
        if float(step.get('seconds', .12)) > 3.:
            raise BotFault('Handheld menu action exceeds its independently bounded focus lease')
        recipe = ({**step, 'name': 'idroid.previous_tab' if name == 'menus.previous_tab' else name}
                  if menu_action else dict(step))
        try:
            focus_channels = [channel(t) for t in focus['bindings'][0]['inputs']]
            self.input(focus_channels, .2, lease_seconds=5.)
            deadline = time.monotonic() + .8
            while True:
                focused, current = fresh_control_observation(self.observe, native=True)
                if (focused.get('idroid') is not True or focused.get('gamepad') is not False
                        or focused['native'].get('popup') is not False):
                    raise BotFault('Handheld focus owner changed before menu action')
                # A forced guide is already in menus before the simulated
                # grip arrives. Its preceding native acknowledgement must
                # not stand in for the newly requested physical focus.
                if (current['context'] == 'menus' and focused.get('idroid_menu_input_ready') is True
                        and focused.get('idroid_menu_control') == 2
                        and held_input_evidence(focused, focus['bindings'][0]['inputs'],
                                                after_sample_ms=controls['sample_ms'])):
                    self.events.emit('handheld_menu_focus_acquired', state=focused)
                    break
                if time.monotonic() >= deadline:
                    raise BotFault('Native handheld grip focus was not acknowledged; menu action not sent')
                time.sleep(.025)
            self._menu_focus_keep = tuple((c['hand'], c['component'], c.get('sub_component'))
                                          for c in focus_channels)
            return self._execute(recipe)
        finally:
            self._menu_focus_keep = ()
            self.release()

    def _execute(self, step):
        if step.get('op') == 'await_state':
            from .core import Behaviors
            seconds,predicate=step.get('seconds',8.),step.get('state')
            if (self.held or type(seconds) not in (int,float) or not math.isfinite(seconds)
                    or not 0<seconds<=60 or not isinstance(predicate,dict) or not predicate):
                raise BotFault('Phase wait requires released input, explicit state and a bounded deadline')
            return Behaviors(self,self.events).wait_for(predicate,seconds,'explicit-phase-wait',stable=2)
        if step.get('op') == 'advance_startup':
            from .startup import advance_startup
            seconds=step.get('seconds',60.)
            if type(seconds) not in (int,float) or not math.isfinite(seconds) or not 0<seconds<=90:
                raise BotFault('Startup observation requires a bounded 0..90 second window')
            return advance_startup(self,timeout=seconds)
        if step.get('op') == 'observe_interval':
            from .interval import observe_interval
            return observe_interval(self, step)
        if step.get('op') == 'hospital_follow':
            from .hospital import follow_rail
            return follow_rail(self,step.get('seconds',30.))
        if step.get('op') == 'hospital_follow_ishmael':
            from .hospital import follow_rail
            return follow_rail(self,step.get('seconds',30.),ishmael=True,waypoints=step.get('waypoints'),
                               sequence=step.get('sequence','Seq_Game_EnterSmokeRoom'),
                               stop_at_last_waypoint=step.get('stop_at_last_waypoint',False))
        if step.get('op') == 'hospital_navigate_event':
            from .hospital import follow_rail
            return follow_rail(self,step.get('seconds',45.),ishmael=True,
                               sequence=step['sequence'],event_manifest=step['manifest'],event=step['event'])
        if step.get('op') == 'hospital_stick_probe':
            from .hospital import probe_stick
            return probe_stick(self,step['axis'],step['value'],step.get('seconds',.6))
        if step.get('op') == 'hospital_shoot_extinguisher':
            from .hospital import shoot_extinguisher
            return shoot_extinguisher(self)
        if step.get('op') == 'hospital_horse_chase':
            from .hospital import horse_chase
            return horse_chase(self,step.get('seconds',90.))
        if step.get('op') == 'hospital_corridor_cue':
            from .hospital import corridor_cue
            return corridor_cue(self,step['sequence'],step.get('seconds',.6))
        if step.get('op') == 'hospital_crawl':
            from .locomotion import crawl_hospital
            return crawl_hospital(self,step.get('seconds',2.),step.get('direction','forward'),
                                  witnessed_smoke_corridor=step.get('witnessed_smoke_corridor',False),
                                  witnessed_under_bed=step.get('witnessed_under_bed',False))
        if step.get('op') == 'action' and 'wheel_sweep_degrees' in step:
            from .vehicle_wheel import sweep
            return sweep(self, step)
        if step["op"] == "walk_local":
            from .locomotion import move_local
            return move_local(self, target_distance=step.get("distance", .35),
                              max_displacement=1., max_seconds=5.,
                              brake_magnitude=.35, pulse_seconds=.1,
                              direction=step.get("direction", "up"))
        if step["op"] == "motion":
            from .motion import move
            return move(self, step)
        if step["op"] in ("tracking_loss", "head_tracking_loss"):
            head_loss = step["op"] == "head_tracking_loss"
            mask, milliseconds = step.get("mask"), step.get("milliseconds")
            if (type(mask) is not int or not 0 <= mask <= (3 if head_loss else 15)
                    or type(milliseconds) is not int or not 100 <= milliseconds <= 8000
                    or (self.held and (head_loss or step.get('static_grips') is not True))):
                raise BotFault("Tracking-loss fixture requires released input or verified static grips and a bounded valid mask")
            state = self.observe()
            if self.held and (head_loss or step.get('static_grips') is not True
                              or not static_grip_capture_allowed(self.held,state,self.bindings)):
                raise BotFault("Tracking-loss fixture requires released input or explicitly verified static grips")
            playable = state.get("scene") in ("gameplay", "cabin") or (
                state.get("idroid") and not any(state.get(k) for k in ("pause", "title", "loading", "demo")))
            if (not playable or not state.get("camera_active")
                    or state.get("camera_suspended") or not state.get("rendered", {}).get("rig_sequence")):
                raise BotFault("Tracking-loss fixture requires a current accepted playable rig")
            target = "head" if head_loss else "controller"
            response, timing = self.native.read(f"diagnostics:{target}-tracking-loss:{mask}:{milliseconds}")
            if not response.get("armed") or not response.get("enabled") or response.get("mask") != mask:
                raise BotFault("Explicit local tracking-loss diagnostic was not armed")
            if head_loss and mask:
                self.presentation_guard.expect_head_tracking_loss(mask, milliseconds)
            self.events.emit("synthetic_tracking_loss", target=target, mask=mask, milliseconds=milliseconds,
                             response=response, transport=timing,
                             evidence_limit="Synthetic raw tracking loss in the actual game; not physical Quest 3 inactivity")
            return
        if step["op"] == "menu_observe":
            from .menus import observe
            return observe(self, step)
        if step["op"] == "menu_navigate":
            from .menus import navigate
            return navigate(self, step)
        if step["op"] == "equipment_select":
            return self.equipment_select(step)
        if step["op"] == "pose":
            from .motion import set_controller_pose
            return set_controller_pose(self, step)
        if step["op"] != "action":
            raise BotFault("Only effective-binding semantic actions are accepted in cases")
        return execute_action(self, step)

    def _finish_menu_cleanup(self, state):
        # A cleared terminal bit can coexist with a retained tutorial pause.
        # Require the live camera/control owner to return, not just menu=false.
        deadline = time.monotonic() + 3
        stable = 0
        while True:
            controls = state.get("controls")
            native = state.get("native")
            # An audit can expire during the native stow transition. Missing
            # observations are pending evidence, never a playable state.
            playable = (state.get("menu") is False
                        and state.get("scene") in ("gameplay", "cabin")
                        and state.get("camera_active") is True
                        and state.get("camera_suspended") is False
                        and state.get("camera_awaiting_player") is False
                        and isinstance(controls, dict) and controls.get("rig_input") is True
                        and isinstance(native, dict) and native.get("popup") is False)
            cinematic = released_cinematic_pause_return(state, self.opened_menu)
            stable = stable + 1 if playable or cinematic else 0
            if stable >= 3:
                self.opened_menu = None
                self.events.emit("test_menu_cleanup", status="closed", camera_restored=True,
                                 return_owner="cinematic" if cinematic else "player")
                return
            if time.monotonic() >= deadline:
                raise BotFault("Test menu closed without restoring the live VR camera; session cleanup required")
            time.sleep(.1)
            state = self.observe(native=True)

    def cleanup_menus(self):
        if not getattr(self, "opened_menu", None):
            return
        self.release()
        # ACC Development and field Pause -> Options -> Control Type can have
        # several levels to unwind. Keep ordinary Back bounded, with fresh ownership before each
        # edge; never force terminal closure or acknowledge an unknown popup.
        for _ in range(4):
            state = self.observe(native=True)
            if state.get("menu") is False:
                self._finish_menu_cleanup(state)
                return
            native = state.get("native", {})
            if (state.get("menu") is not True or native.get("popup") is not False
                    or native.get("tutorial_pause") is not False
                    or state.get("idroid") is not (self.opened_menu == "idroid")
                    or (self.opened_menu == "idroid" and state.get("pause") is not False)):
                raise BotFault("Test menu cleanup needs review; refusing an unknown prompt or menu")
            self.execute({"op": "action", "name": "menus.back",
                          "state_before": {"menu": True, "idroid": self.opened_menu == "idroid",
                                           "pause": self.opened_menu != "idroid"},
                          "native_before": {"popup": False, "tutorial_pause": False}})
            time.sleep(.3)
        state = self.observe(native=True)
        if state.get("menu") is not False:
            raise BotFault("Test-opened menu did not close")
        self._finish_menu_cleanup(state)

    def close(self, *, cleanup=True):
        try:
            self.release()
            if cleanup:
                self.cleanup_menus()
            # Preserve field progress after an unsuccessful action. This is a
            # fresh release receipt, never an action pass or a menu bypass.
            output = getattr(self.events, 'output', None)
            if cleanup and isinstance(output, pathlib.Path):
                try:
                    until = time.monotonic() + .75
                    while True:
                        state = self.observe(native=True)
                        if released_field_state(state) or time.monotonic() >= until:
                            break
                        time.sleep(.025)
                    atomic_json(output / 'released-session.json', {
                        'schema': 1, 'unix_ns': time.time_ns(), 'identity': self.identity,
                        'status': 'released_field' if cleanup and not self.held and released_field_state(state)
                                  else 'needs_cleanup', 'state': state})
                except Exception as error:
                    atomic_json(output / 'released-session.json', {
                        'schema': 1, 'unix_ns': time.time_ns(), 'status': 'needs_cleanup',
                        'error': str(error)})
        finally:
            self.operator.close()
            if self.process_handle:
                self.kernel.CloseHandle(self.process_handle)
                self.process_handle = None
