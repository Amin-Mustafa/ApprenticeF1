## Background

You have taken over a 1 DOF arm controller in `App/Src/app_main.c`. It runs two FreeRTOS tasks:
- **`MotionTask` (100 Hz):** ramps the arm through `0° → +45° → +80° → -80° → 0°` on each press of **Button 0** (`PB0`), blinking the green LED (`led_0` / `PC13`) at 2 Hz.
- **`SafetyTask` (50 Hz):** independently monitors a hardware limit switch (`PB1`) mounted at the orange `±60°` markers, turns the red LED (`led_1` / `PA1`) ON while tripped, and pulls the arm back to `0°` while gating `MotionTask` with `s_safety_active`.

The `±80°` waypoints intentionally travel past the `±60°` limit switches. Do not change it.

---

## 0. Basic familiarity with the toolchain

Read about the following if you haven't already

1. The GDB debugger
2. The CMake build system
3. Unit tests
4. GitHub Actions
5. The MuJoCo simulator

## 1. Repository & Tooling Setup (Do This First)

*(Complete the steps in `README.md` before starting here.)*

1. **Fork** this repository to your own GitHub account.
2. **Add me as a collaborator** on your fork (`Settings → Collaborators`) so I can review your PRs.
3. Clone and verify that it builds
   ```bash
   cmake -B build -DCMAKE_BUILD_TYPE=Debug
   cmake --build build -j
   ctest --test-dir build --output-on-failure
   ```

---

## 2. Reproducing the Bug

1. Start the firmware under **GDB** (press **F5** in VS Code, or run `./build/sim_app`).
2. In a terminal, start the MuJoCo viewer:
   ```bash
   source .venv/bin/activate
   python3 Tools/sim/mujoco_runner.py --scene Tools/sim/scene_arm.xml --viewer viser --realtime
   ```
3. Open `http://localhost:8080` in your browser.
4. In another terminal, open the CLI:
   ```bash
   source .venv/bin/activate
   python3 Tools/sim/cli.py
   ```
5. Inside `cli.py`:
   - Run `tap 0`. the arm should ramp smoothly to `+45°` (inside the orange safe zone).
   - Run `tap 0` again. the arm should drive toward `+80°`, hits the `+60°` limit switch (`led_1` red), and **start tweaking**.

You can also run the automated checkoff script at any time to see the failure directly:
```bash
python3 Tools/sim/check_task1.py --spawn
```

---

## 3. Required Behavior

1. **Within limits (`±45°`):** `tap 0` ramps smoothly at `60°/s`; `led_0` blinks at 2 Hz; `led_1` stays OFF.
2. **Limit tripped (`|angle| >= 60°`):** `led_1` turns ON, and the arm retracts cleanly to `0°` with no bouncing or anything like that.
3. **After clearing the limit (`|angle| < 60°`):** `led_1` turns OFF, and the arm **stays safely at `0°`** until the next `tap 0`.
4. **Post-trip recovery:** pressing `tap 0` again after a trip moves the arm cleanly.

---

## 4. Constraints

Treat this like a real robot code — **do not rewrite the file from scratch**:

- Do **not** merge `SafetyTask` and `MotionTask` into one loop, and do **not** add or delete RTOS tasks.
- Do **not** modify `Sim/`, `App/Src/profiler.c`, or `Tools/sim/` (except adding the CI check below).
- Do **not** add a mutex around `Servo_SetAngle()` or `s_safety_active` to "arbitrate" writes.
- Do **not** add new mutable global command/state flags.
- **IPC budget:** at most one lightweight synchronization primitive (e.g., `osThreadFlags`, `osEventFlags`, or a small `osMessageQueue` of ≤ 4 items).
- Keep your diff minimal and readable.

---

## 5. GitHub & Debugging Workflow

I will immediately reject any PRs that skip these steps:

1. **Open a GitHub Issue on your fork *before* editing code:**
   - Exact `cli.py` steps to reproduce the failure and a `status` snapshot during the failure.
   - **GDB evidence** (from VS Code Debug Console or `gdb`): e.g., a breakpoint on `Servo_SetAngle` or watchpoint on `s_safety_active` showing the call stacks (`bt`) and state causing the bounce.
   - A short explanation of why `s_safety_active` seemed reasonable, why it still bounces, and why adding a mutex would not fix it.
1. **Create a branch** (do not commit directly to `main`):
   ```bash
   git checkout -b fix/safety-ownership
   ```
2. **Fix the bug** cleanly in `App/Src/app_main.c` and verify locally:
   ```bash
   cmake --build build -j
   ctest --test-dir build --output-on-failure
   python3 Tools/sim/check_task1.py --spawn
   ```
3. **Add the Task 1 check to CI:**
   In `.github/workflows/ci.yml` inside the `sim-smoke` job, add a step running:
   ```bash
   python3 Tools/sim/check_task1.py --spawn
   ```
   Push your branch and open a **Pull Request** targeting your fork's `main` branch (`Fixes #N` in the PR description), and assign me as **Reviewer**.
4. **In your PR description:** state which IPC primitive you chose and why, and wait for my approval (CI must be green) before merging into `main`.