/*
MIT License

Copyright (c) 2026 Patoke

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
*/

#include "INP_Main.h"
#include <cstdio>

namespace
{
    static bool s_bSDLInitialised = false;

    // throttle pad scanning to every 30 ticks to avoid excessive CPU usage
    constexpr int kPadScanIntervalTicks = 30;
    static int s_iPadScanCounters[MAX_JOYPADS] = {0};

    inline unsigned char ToTriggerValue(Sint16 axis)
    {
        if (axis <= 0)
            return 0;
        if (axis >= 32767)
            return 0xFF;
        return static_cast<unsigned char>(axis >> 7);
    }

    inline void ReleasePadDevice(CInput::JOYPAD &pad)
    {
        if (pad.m_pGamepad != nullptr)
        {
            SDL_CloseGamepad(pad.m_pGamepad);
            pad.m_pGamepad = nullptr;
        }

        if (pad.m_pJoystick != nullptr)
        {
            SDL_CloseJoystick(pad.m_pJoystick);
            pad.m_pJoystick = nullptr;
        }
    }

    inline void OpenPadDevice(CInput::JOYPAD &pad, int padIndex)
    {
        if (pad.m_pGamepad != nullptr || pad.m_pJoystick != nullptr)
        {
            return;
        }

        if (padIndex >= 0 && padIndex < MAX_JOYPADS)
        {
            if (s_iPadScanCounters[padIndex] != 0)
            {
                s_iPadScanCounters[padIndex]--;
                return;
            }
            s_iPadScanCounters[padIndex] = kPadScanIntervalTicks;
        }

        int gamepadCount = 0;
        SDL_JoystickID *gamepads = SDL_GetGamepads(&gamepadCount);

        if (gamepadCount > padIndex)
        {
            pad.m_pGamepad = SDL_OpenGamepad(gamepads[padIndex]);
        }
        SDL_free(gamepads);

        if (pad.m_pGamepad != nullptr)
            return;

        int joystickCount = 0;
        SDL_JoystickID *joysticks = SDL_GetJoysticks(&joystickCount);

        if (joystickCount > padIndex)
        {
            pad.m_pJoystick = SDL_OpenJoystick(joysticks[padIndex]);
        }
        SDL_free(joysticks);
    }
}

CInput InternalInputManager;

CInput::CInput()
{
    m_ForceFeedback = CForceFeedback();
    m_Keyboard = CKeyboard();

    m_uiSigninJoypadMask = 0;
    for (int i = 0; i < 4; ++i)
        m_bIsMenuDisplayed[i] = 0;

    InitTime();

    m_fRepeatDelaySecs = 0.5f;
    m_fRepeatRateSecs = 0.8f;
    m_sDebugSequenceName = 0;
    m_uiDebugSequenceIndex = 0;
    m_pDebugSequenceFn = 0;

    ZeroMemory(m_bSwapEnabled, sizeof(m_bSwapEnabled));
    ZeroMemory(m_iSwapEntryCount, sizeof(m_iSwapEntryCount));
    ZeroMemory(m_SwapTable, sizeof(m_SwapTable));
}

void CInput::Initialise(int iInputStateC, unsigned char ucMapC, unsigned char ucActionC, unsigned char ucMenuActionC)
{
    assert(iInputStateC > 0);
    assert(ucMapC > 0);
    assert(ucActionC > 0);

    ZeroMemory(m_Joypads, sizeof(m_Joypads));

    m_ucInputStateC = iInputStateC;

    m_iDeadzone = 0x2710;
    m_iMovementRangeMax = 0x7FFF;

    m_iEffectiveRange = m_iMovementRangeMax - m_iDeadzone;
    m_iHalfRange = m_iEffectiveRange / 2;
    m_fEffectiveRange = (float)m_iEffectiveRange;

    if (!s_bSDLInitialised)
    {
        if (SDL_Init(SDL_INIT_GAMEPAD | SDL_INIT_JOYSTICK | SDL_INIT_EVENTS) != 0)
        {
            SDL_Log("SDL input init failed: %s", SDL_GetError());
        }
        s_bSDLInitialised = true;
    }

    for (int i = 0; i < MAX_JOYPADS; i++)
    {
        m_Joypads[i].m_pInputStates = new SDLInputState[m_ucInputStateC];
        m_Joypads[i].m_ucInputStateIndex = 0;
        m_Joypads[i].m_pGamepad = nullptr;
        m_Joypads[i].m_pJoystick = nullptr;
        m_Joypads[i].m_pfLeftThumbXAxisMap = &m_Joypads[i].m_fNormalizedLeftThumbX;
        m_Joypads[i].m_pfLeftThumbYAxisMap = &m_Joypads[i].m_fNormalizedLeftThumbY;
        m_Joypads[i].m_pfRightThumbXAxisMap = &m_Joypads[i].m_fNormalizedRightThumbX;
        m_Joypads[i].m_pfRightThumbYAxisMap = &m_Joypads[i].m_fNormalizedRightThumbY;
        m_Joypads[i].m_pucLeftTriggerAxisMap = &m_Joypads[i].m_ucLeftTriggerState;
        m_Joypads[i].m_pucRightTriggerAxisMap = &m_Joypads[i].m_ucRightTriggerState;
        m_Joypads[i].m_fSensitivity = 1.0f;
    }

    m_JoypadMap = (unsigned int **)operator new[](ucMapC * sizeof(int *));
    for (int i = 0; i < ucMapC; i++)
    {
        m_JoypadMap[i] = (unsigned int *)operator new[](ucActionC * sizeof(int));
    }

    m_ucJoypadMapC = ucMapC;
    m_ucJoypadMapActionC = ucActionC;
    m_ucMenuActionC = ucMenuActionC;
    m_bJoypadMapArrayIsSetup = false;

    m_ForceFeedback.Initialise(iInputStateC, ucMapC, ucActionC, ucMenuActionC);
}

void CInput::Tick(void)
{
    UpdateJoypads();
    m_ForceFeedback.Tick();
    m_Keyboard.Tick();
}

void CInput::SetJoypadValues(JOYPAD *pThisPad)
{
    SDLInputState *pState = &pThisPad->m_pInputStates[pThisPad->m_ucInputStateIndex];

    if (!pThisPad->m_pGamepad)
    {
        pState->m_bConnected = false;
        return;
    }

    pState->m_bConnected = true;
    if (pThisPad->m_pGamepad != nullptr)
    {
        pState->m_bButtons[SDL_GAMEPAD_BUTTON_SOUTH] = SDL_GetGamepadButton(pThisPad->m_pGamepad, SDL_GAMEPAD_BUTTON_SOUTH) != 0;
        pState->m_bButtons[SDL_GAMEPAD_BUTTON_EAST] = SDL_GetGamepadButton(pThisPad->m_pGamepad, SDL_GAMEPAD_BUTTON_EAST) != 0;
        pState->m_bButtons[SDL_GAMEPAD_BUTTON_WEST] = SDL_GetGamepadButton(pThisPad->m_pGamepad, SDL_GAMEPAD_BUTTON_WEST) != 0;
        pState->m_bButtons[SDL_GAMEPAD_BUTTON_NORTH] = SDL_GetGamepadButton(pThisPad->m_pGamepad, SDL_GAMEPAD_BUTTON_NORTH) != 0;
        pState->m_bButtons[SDL_GAMEPAD_BUTTON_START] = SDL_GetGamepadButton(pThisPad->m_pGamepad, SDL_GAMEPAD_BUTTON_START) != 0;
        pState->m_bButtons[SDL_GAMEPAD_BUTTON_BACK] = SDL_GetGamepadButton(pThisPad->m_pGamepad, SDL_GAMEPAD_BUTTON_BACK) != 0;
        pState->m_bButtons[SDL_GAMEPAD_BUTTON_LEFT_SHOULDER] = SDL_GetGamepadButton(pThisPad->m_pGamepad, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER) != 0;
        pState->m_bButtons[SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER] = SDL_GetGamepadButton(pThisPad->m_pGamepad, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER) != 0;
        pState->m_bButtons[SDL_GAMEPAD_BUTTON_LEFT_STICK] = SDL_GetGamepadButton(pThisPad->m_pGamepad, SDL_GAMEPAD_BUTTON_LEFT_STICK) != 0;
        pState->m_bButtons[SDL_GAMEPAD_BUTTON_RIGHT_STICK] = SDL_GetGamepadButton(pThisPad->m_pGamepad, SDL_GAMEPAD_BUTTON_RIGHT_STICK) != 0;
        pState->m_bButtons[SDL_GAMEPAD_BUTTON_DPAD_UP] = SDL_GetGamepadButton(pThisPad->m_pGamepad, SDL_GAMEPAD_BUTTON_DPAD_UP) != 0;
        pState->m_bButtons[SDL_GAMEPAD_BUTTON_DPAD_DOWN] = SDL_GetGamepadButton(pThisPad->m_pGamepad, SDL_GAMEPAD_BUTTON_DPAD_DOWN) != 0;
        pState->m_bButtons[SDL_GAMEPAD_BUTTON_DPAD_LEFT] = SDL_GetGamepadButton(pThisPad->m_pGamepad, SDL_GAMEPAD_BUTTON_DPAD_LEFT) != 0;
        pState->m_bButtons[SDL_GAMEPAD_BUTTON_DPAD_RIGHT] = SDL_GetGamepadButton(pThisPad->m_pGamepad, SDL_GAMEPAD_BUTTON_DPAD_RIGHT) != 0;

        pState->m_iAxis[SDL_GAMEPAD_AXIS_LEFTX] = SDL_GetGamepadAxis(pThisPad->m_pGamepad, SDL_GAMEPAD_AXIS_LEFTX);
        pState->m_iAxis[SDL_GAMEPAD_AXIS_LEFTY] = SDL_GetGamepadAxis(pThisPad->m_pGamepad, SDL_GAMEPAD_AXIS_LEFTY);
        pState->m_iAxis[SDL_GAMEPAD_AXIS_RIGHTX] = SDL_GetGamepadAxis(pThisPad->m_pGamepad, SDL_GAMEPAD_AXIS_RIGHTX);
        pState->m_iAxis[SDL_GAMEPAD_AXIS_RIGHTY] = SDL_GetGamepadAxis(pThisPad->m_pGamepad, SDL_GAMEPAD_AXIS_RIGHTY);
        pState->m_iAxis[SDL_GAMEPAD_AXIS_LEFT_TRIGGER] = SDL_GetGamepadAxis(pThisPad->m_pGamepad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER);
        pState->m_iAxis[SDL_GAMEPAD_AXIS_RIGHT_TRIGGER] = SDL_GetGamepadAxis(pThisPad->m_pGamepad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER);
    }
    else if (pThisPad->m_pJoystick != nullptr)
    {
        pState->m_bButtons[SDL_GAMEPAD_BUTTON_SOUTH] = SDL_GetJoystickButton(pThisPad->m_pJoystick, 3); // saw
        pState->m_bButtons[SDL_GAMEPAD_BUTTON_EAST] = SDL_GetJoystickButton(pThisPad->m_pJoystick, 1);
        pState->m_bButtons[SDL_GAMEPAD_BUTTON_WEST] = SDL_GetJoystickButton(pThisPad->m_pJoystick, 2);
        pState->m_bButtons[SDL_GAMEPAD_BUTTON_NORTH] = SDL_GetJoystickButton(pThisPad->m_pJoystick, 0);
        pState->m_bButtons[SDL_GAMEPAD_BUTTON_LEFT_SHOULDER] = SDL_GetJoystickButton(pThisPad->m_pJoystick, 4);
        pState->m_bButtons[SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER] = SDL_GetJoystickButton(pThisPad->m_pJoystick, 5);
        pState->m_bButtons[SDL_GAMEPAD_BUTTON_BACK] = SDL_GetJoystickButton(pThisPad->m_pJoystick, 6);
        pState->m_bButtons[SDL_GAMEPAD_BUTTON_START] = SDL_GetJoystickButton(pThisPad->m_pJoystick, 7);
        pState->m_bButtons[SDL_GAMEPAD_BUTTON_LEFT_STICK] = SDL_GetJoystickButton(pThisPad->m_pJoystick, 8);
        pState->m_bButtons[SDL_GAMEPAD_BUTTON_RIGHT_STICK] = SDL_GetJoystickButton(pThisPad->m_pJoystick, 9);

        Uint8 hatState = SDL_GetJoystickHat(pThisPad->m_pJoystick, 0);
        pState->m_bButtons[SDL_GAMEPAD_BUTTON_DPAD_UP] = (hatState & SDL_HAT_UP) != 0;
        pState->m_bButtons[SDL_GAMEPAD_BUTTON_DPAD_DOWN] = (hatState & SDL_HAT_DOWN) != 0;
        pState->m_bButtons[SDL_GAMEPAD_BUTTON_DPAD_LEFT] = (hatState & SDL_HAT_LEFT) != 0;
        pState->m_bButtons[SDL_GAMEPAD_BUTTON_DPAD_RIGHT] = (hatState & SDL_HAT_RIGHT) != 0;

        pState->m_iAxis[SDL_GAMEPAD_AXIS_LEFTX] = SDL_GetJoystickAxis(pThisPad->m_pJoystick, 0);
        pState->m_iAxis[SDL_GAMEPAD_AXIS_LEFTY] = SDL_GetJoystickAxis(pThisPad->m_pJoystick, 1);
        pState->m_iAxis[SDL_GAMEPAD_AXIS_RIGHTX] = SDL_GetJoystickAxis(pThisPad->m_pJoystick, 2);
        pState->m_iAxis[SDL_GAMEPAD_AXIS_RIGHTY] = SDL_GetJoystickAxis(pThisPad->m_pJoystick, 3);
        pState->m_iAxis[SDL_GAMEPAD_AXIS_LEFT_TRIGGER] = SDL_GetJoystickAxis(pThisPad->m_pJoystick, 4);
        pState->m_iAxis[SDL_GAMEPAD_AXIS_RIGHT_TRIGGER] = SDL_GetJoystickAxis(pThisPad->m_pJoystick, 5);
    }
    else
    {
        for (int button = 0; button < SDL_GAMEPAD_BUTTON_COUNT; ++button)
            pState->m_bButtons[button] = false;
        for (int axis = 0; axis < SDL_GAMEPAD_AXIS_COUNT; ++axis)
            pState->m_iAxis[axis] = 0;
    }

    if (pState->m_iAxis[SDL_GAMEPAD_AXIS_LEFT_TRIGGER] > 0x7Fu)
    {
        pThisPad->m_uiButtons |= _360_JOY_BUTTON_LT;
    }
    if (pState->m_iAxis[SDL_GAMEPAD_AXIS_RIGHT_TRIGGER] > 0x7Fu)
    {
        pThisPad->m_uiButtons |= _360_JOY_BUTTON_RT;
    }

    if (pState->m_bButtons[SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER])
    {
        pThisPad->m_uiButtons |= _360_JOY_BUTTON_RB;
    }
    if (pState->m_bButtons[SDL_GAMEPAD_BUTTON_LEFT_SHOULDER])
    {
        pThisPad->m_uiButtons |= _360_JOY_BUTTON_LB;
    }

    if (pState->m_bButtons[SDL_GAMEPAD_BUTTON_SOUTH])
    {
        pThisPad->m_uiButtons |= _360_JOY_BUTTON_A;
    }
    if (pState->m_bButtons[SDL_GAMEPAD_BUTTON_EAST])
    {
        pThisPad->m_uiButtons |= _360_JOY_BUTTON_B;
    }

    if (pState->m_bButtons[SDL_GAMEPAD_BUTTON_WEST])
    {
        pThisPad->m_uiButtons |= _360_JOY_BUTTON_X;
    }
    if (pState->m_bButtons[SDL_GAMEPAD_BUTTON_NORTH])
    {
        pThisPad->m_uiButtons |= _360_JOY_BUTTON_Y;
    }

    if (pState->m_bButtons[SDL_GAMEPAD_BUTTON_START])
    {
        pThisPad->m_uiButtons |= _360_JOY_BUTTON_START;
    }
    if (pState->m_bButtons[SDL_GAMEPAD_BUTTON_BACK])
    {
        pThisPad->m_uiButtons |= _360_JOY_BUTTON_BACK;
    }

    if (pState->m_bButtons[SDL_GAMEPAD_BUTTON_LEFT_STICK])
    {
        pThisPad->m_uiButtons |= _360_JOY_BUTTON_LTHUMB;
    }
    if (pState->m_bButtons[SDL_GAMEPAD_BUTTON_RIGHT_STICK])
    {
        pThisPad->m_uiButtons |= _360_JOY_BUTTON_RTHUMB;
    }

    if (pState->m_bButtons[SDL_GAMEPAD_BUTTON_DPAD_UP])
    {
        pThisPad->m_uiButtons |= _360_JOY_BUTTON_DPAD_UP;
    }
    if (pState->m_bButtons[SDL_GAMEPAD_BUTTON_DPAD_DOWN])
    {
        pThisPad->m_uiButtons |= _360_JOY_BUTTON_DPAD_DOWN;
    }
    if (pState->m_bButtons[SDL_GAMEPAD_BUTTON_DPAD_LEFT])
    {
        pThisPad->m_uiButtons |= _360_JOY_BUTTON_DPAD_LEFT;
    }
    if (pState->m_bButtons[SDL_GAMEPAD_BUTTON_DPAD_RIGHT])
    {
        pThisPad->m_uiButtons |= _360_JOY_BUTTON_DPAD_RIGHT;
    }

    if (pState->m_iAxis[SDL_GAMEPAD_AXIS_LEFTX] > m_iHalfRange + m_iDeadzone)
    {
        pThisPad->m_uiButtons |= _360_JOY_BUTTON_LSTICK_RIGHT;
    }
    if (pState->m_iAxis[SDL_GAMEPAD_AXIS_LEFTX] < -m_iDeadzone - m_iHalfRange)
    {
        pThisPad->m_uiButtons |= _360_JOY_BUTTON_LSTICK_LEFT;
    }

    if (pState->m_iAxis[SDL_GAMEPAD_AXIS_RIGHTY] < -m_iDeadzone - m_iHalfRange)
    {
        pThisPad->m_uiButtons |= _360_JOY_BUTTON_RSTICK_UP; // flipped
    }
    if (pState->m_iAxis[SDL_GAMEPAD_AXIS_RIGHTY] > m_iHalfRange + m_iDeadzone)
    {
        pThisPad->m_uiButtons |= _360_JOY_BUTTON_RSTICK_DOWN; // flipped
    }
    if (pState->m_iAxis[SDL_GAMEPAD_AXIS_RIGHTX] > m_iHalfRange + m_iDeadzone)
    {
        pThisPad->m_uiButtons |= _360_JOY_BUTTON_RSTICK_RIGHT;
    }
    if (pState->m_iAxis[SDL_GAMEPAD_AXIS_RIGHTX] < -m_iDeadzone - m_iHalfRange)
    {
        pThisPad->m_uiButtons |= _360_JOY_BUTTON_RSTICK_LEFT;
    }

    if (pState->m_iAxis[SDL_GAMEPAD_AXIS_LEFTY] < -m_iDeadzone - m_iHalfRange)
    {
        pThisPad->m_uiButtons |= _360_JOY_BUTTON_LSTICK_UP; // flipped
    }
    if (pState->m_iAxis[SDL_GAMEPAD_AXIS_LEFTY] > m_iHalfRange + m_iDeadzone)
    {
        pThisPad->m_uiButtons |= _360_JOY_BUTTON_LSTICK_DOWN; // flipped
    }

    pThisPad->m_ucLeftTriggerState = ToTriggerValue(pState->m_iAxis[SDL_GAMEPAD_AXIS_LEFT_TRIGGER]);
    pThisPad->m_ucRightTriggerState = ToTriggerValue(pState->m_iAxis[SDL_GAMEPAD_AXIS_RIGHT_TRIGGER]);

    if (pState->m_iAxis[SDL_GAMEPAD_AXIS_RIGHTX] <= m_iDeadzone)
    {
        if (pState->m_iAxis[SDL_GAMEPAD_AXIS_RIGHTX] >= -m_iDeadzone)
            pThisPad->m_iRightThumbX = 0;
        else
            pThisPad->m_iRightThumbX = m_iDeadzone + pState->m_iAxis[SDL_GAMEPAD_AXIS_RIGHTX];
    }
    else
    {
        pThisPad->m_iRightThumbX = pState->m_iAxis[SDL_GAMEPAD_AXIS_RIGHTX] - m_iDeadzone;
    }
    if (pState->m_iAxis[SDL_GAMEPAD_AXIS_RIGHTY] <= m_iDeadzone)
    {
        if (pState->m_iAxis[SDL_GAMEPAD_AXIS_RIGHTY] >= -m_iDeadzone)
            pThisPad->m_iRightThumbY = 0;
        else
            pThisPad->m_iRightThumbY = m_iDeadzone + pState->m_iAxis[SDL_GAMEPAD_AXIS_RIGHTY];
    }
    else
    {
        pThisPad->m_iRightThumbY = pState->m_iAxis[SDL_GAMEPAD_AXIS_RIGHTY] - m_iDeadzone;
    }
    if (pState->m_iAxis[SDL_GAMEPAD_AXIS_LEFTX] <= m_iDeadzone)
    {
        if (pState->m_iAxis[SDL_GAMEPAD_AXIS_LEFTX] >= -m_iDeadzone)
            pThisPad->m_iLeftThumbX = 0;
        else
            pThisPad->m_iLeftThumbX = m_iDeadzone + pState->m_iAxis[SDL_GAMEPAD_AXIS_LEFTX];
    }
    else
    {
        pThisPad->m_iLeftThumbX = pState->m_iAxis[SDL_GAMEPAD_AXIS_LEFTX] - m_iDeadzone;
    }
    if (pState->m_iAxis[SDL_GAMEPAD_AXIS_LEFTY] <= m_iDeadzone)
    {
        if (pState->m_iAxis[SDL_GAMEPAD_AXIS_LEFTY] >= -m_iDeadzone)
            pThisPad->m_iLeftThumbY = 0;
        else
            pThisPad->m_iLeftThumbY = m_iDeadzone + pState->m_iAxis[SDL_GAMEPAD_AXIS_LEFTY];
    }
    else
    {
        pThisPad->m_iLeftThumbY = pState->m_iAxis[SDL_GAMEPAD_AXIS_LEFTY] - m_iDeadzone;
    }

    pThisPad->m_iNormalizedLeftThumbX = pThisPad->m_iLeftThumbX / m_iEffectiveRange;
    pThisPad->m_iNormalizedLeftThumbY = -(pThisPad->m_iLeftThumbY / m_iEffectiveRange); // flipped
    pThisPad->m_iNormalizedRightThumbX = pThisPad->m_iRightThumbX / m_iEffectiveRange;
    pThisPad->m_iNormalizedRightThumbY = -(pThisPad->m_iRightThumbY / m_iEffectiveRange); // flipped

    pThisPad->m_fNormalizedLeftThumbX = pThisPad->m_iLeftThumbX / m_fEffectiveRange;
    pThisPad->m_fNormalizedLeftThumbY = -(pThisPad->m_iLeftThumbY / m_fEffectiveRange); // flipped
    pThisPad->m_fNormalizedRightThumbX = pThisPad->m_iRightThumbX / m_fEffectiveRange;
    pThisPad->m_fNormalizedRightThumbY = -(pThisPad->m_iRightThumbY / m_fEffectiveRange); // flipped
}

void CInput::SetDeadzoneAndMovementRange(unsigned int uiDeadzone, unsigned int uiMovementRangeMax)
{
    m_iDeadzone = uiDeadzone;
    m_iMovementRangeMax = uiMovementRangeMax;
    m_iEffectiveRange = uiMovementRangeMax - uiDeadzone;
    m_iHalfRange = m_iEffectiveRange / 2;
}

void CInput::SetJoypadSensitivity(int iPad, float fSensitivity)
{
    m_Joypads[iPad].m_fSensitivity = fSensitivity;
}

void CInput::SetGameJoypadMaps(unsigned char ucMap, unsigned char ucAction, unsigned int uiActionVal)
{
    assert(ucMap < m_ucJoypadMapC);
    assert(ucAction < m_ucJoypadMapActionC);

    m_JoypadMap[ucMap][ucAction] = uiActionVal;
}

unsigned int CInput::GetGameJoypadMaps(unsigned char ucMap, unsigned char ucAction)
{
    assert(ucMap < m_ucJoypadMapC);
    assert(ucAction < m_ucJoypadMapActionC);

    unsigned int uiVal = m_JoypadMap[ucMap][ucAction];
    return ApplyButtonSwap(0, uiVal);
}

unsigned int CInput::GetGameJoypadMapsRaw(unsigned char ucMap, unsigned char ucAction)
{
    assert(ucMap < m_ucJoypadMapC);
    assert(ucAction < m_ucJoypadMapActionC);

    return m_JoypadMap[ucMap][ucAction];
}

unsigned int CInput::GetRawButtons(int iPad)
{
    if (iPad < 0 || iPad >= MAX_JOYPADS) return 0;
    return m_Joypads[iPad].m_uiButtons;
}

unsigned int CInput::GetRawButtonsPressed(int iPad)
{
    if (iPad < 0 || iPad >= MAX_JOYPADS) return 0;
    return (unsigned int)m_Joypads[iPad].m_uiButtonsPressed;
}

void CInput::SetJoypadMapVal(int iPad, unsigned char ucMap)
{
    m_bJoypadMapArrayIsSetup = true;
    m_Joypads[iPad].m_ucMappingValue = ucMap;
}

unsigned char CInput::GetJoypadMapVal(int iPad)
{
    return m_Joypads[iPad].m_ucMappingValue;
}

void CInput::SetJoypadStickAxisMap(int iPad, unsigned int uiFrom, unsigned int uiTo)
{
    float *pfTo = nullptr;

    switch (uiTo)
    {
    case AXIS_MAP_LX:
        pfTo = &m_Joypads[iPad].m_fNormalizedLeftThumbX;
        break;
    case AXIS_MAP_LY:
        pfTo = &m_Joypads[iPad].m_fNormalizedLeftThumbY;
        break;
    case AXIS_MAP_RX:
        pfTo = &m_Joypads[iPad].m_fNormalizedRightThumbX;
        break;
    case AXIS_MAP_RY:
        pfTo = &m_Joypads[iPad].m_fNormalizedRightThumbY;
        break;
    }

    switch (uiFrom)
    {
    case AXIS_MAP_LX:
        m_Joypads[iPad].m_pfLeftThumbXAxisMap = pfTo;
        break;
    case AXIS_MAP_LY:
        m_Joypads[iPad].m_pfLeftThumbYAxisMap = pfTo;
        break;
    case AXIS_MAP_RX:
        m_Joypads[iPad].m_pfRightThumbXAxisMap = pfTo;
        break;
    case AXIS_MAP_RY:
        m_Joypads[iPad].m_pfRightThumbYAxisMap = pfTo;
        break;
    }
}

void CInput::SetJoypadStickTriggerMap(int iPad, unsigned int uiFrom, unsigned int uiTo)
{
    unsigned char *pucTo = nullptr;

    switch (uiTo)
    {
    case TRIGGER_MAP_0:
        pucTo = &m_Joypads[iPad].m_ucRightTriggerState;
        break;
    case TRIGGER_MAP_1:
        pucTo = &m_Joypads[iPad].m_ucLeftTriggerState;
        break;
    }

    switch (uiFrom)
    {
    case TRIGGER_MAP_0:
        m_Joypads[iPad].m_pucRightTriggerAxisMap = pucTo;
        break;
    case TRIGGER_MAP_1:
        m_Joypads[iPad].m_pucLeftTriggerAxisMap = pucTo;
        break;
    }
}

bool CInput::IsPadConnected(int iPad)
{
    return m_Joypads[iPad].m_bIsConnected;
}

void CInput::SetSigninJoypadMask(unsigned int mask)
{
    m_uiSigninJoypadMask = mask;
}

unsigned int CInput::GetValue(int iPad, unsigned char ucAction, bool bRepeat)
{
    if (m_bIsMenuDisplayed[iPad] && ucAction > this->m_ucMenuActionC)
    {
        return 0;
    }

    unsigned char ucMap = this->m_Joypads[iPad].m_ucMappingValue;
    unsigned int uiMapping = this->m_JoypadMap[ucMap][ucAction];

    if (ucAction > m_ucMenuActionC)
        uiMapping = ApplyButtonSwap(iPad, uiMapping);

    unsigned int uiVal = uiMapping & this->m_Joypads[iPad].m_uiButtons;
    if (!uiVal || !bRepeat)
    {
        return uiVal;
    }

    int iKeyVal = 0;
    for (int iKey = this->m_JoypadMap[ucMap][ucAction]; (iKey & 1) == 0; iKey >>= 1)
    {
        iKeyVal++;
    }

    if (m_fRepeatDelaySecs <= m_Timers[iPad][iKeyVal].m_fTotalHoldTime || m_Timers[iPad][iKeyVal].m_bInitialPressHandled)
    {
        if (m_Timers[iPad][iKeyVal].m_fTotalHoldTime < m_fRepeatDelaySecs)
        {
            return 0;
        }
        else if (m_Timers[iPad][iKeyVal].m_fLastRepeatTime == 0.0f)
        {
            m_Timers[iPad][iKeyVal].m_fLastRepeatTime = m_fRepeatDelaySecs;
            return uiVal;
        }
        else if ((m_Timers[iPad][iKeyVal].m_fTotalHoldTime - m_Timers[iPad][iKeyVal].m_fLastRepeatTime) <= m_fRepeatRateSecs)
        {
            return 0;
        }
        else
        {
            m_Timers[iPad][iKeyVal].m_fLastRepeatTime = m_Timers[iPad][iKeyVal].m_fLastRepeatTime + m_fRepeatRateSecs;
            return uiVal;
        }
    }
    else
    {
        m_Timers[iPad][iKeyVal].m_bInitialPressHandled = true;
        return uiVal;
    }
}

bool CInput::IsSet(int iPad, unsigned char ucAction)
{
    if (m_bIsMenuDisplayed[iPad] && ucAction > m_ucMenuActionC)
        return false;

    unsigned int uiRaw = m_JoypadMap[m_Joypads[iPad].m_ucMappingValue][ucAction];
    unsigned int uiSwapped = (ucAction > m_ucMenuActionC) ? ApplyButtonSwap(iPad, uiRaw) : uiRaw;
    return (uiSwapped & m_Joypads[iPad].m_uiButtons) != 0;
}

bool CInput::ButtonPressed(int iPad, unsigned char ucAction)
{
    if (ucAction == 255)
    {
        return m_Joypads[iPad].m_uiButtonsPressed != 0;
    }

    if (m_bIsMenuDisplayed[iPad] && ucAction > m_ucMenuActionC)
    {
        return 0;
    }

    unsigned int uiRaw = m_JoypadMap[m_Joypads[iPad].m_ucMappingValue][ucAction];
    unsigned int uiSwapped = (ucAction > m_ucMenuActionC) ? ApplyButtonSwap(iPad, uiRaw) : uiRaw;
    return (uiSwapped & m_Joypads[iPad].m_uiButtonsPressed) != 0;
}

bool CInput::ButtonReleased(int iPad, unsigned char ucAction)
{
    if (m_bIsMenuDisplayed[iPad] && ucAction > m_ucMenuActionC)
        return false;

    unsigned int uiRaw = m_JoypadMap[m_Joypads[iPad].m_ucMappingValue][ucAction];
    unsigned int uiSwapped = (ucAction > m_ucMenuActionC) ? ApplyButtonSwap(iPad, uiRaw) : uiRaw;
    return (uiSwapped & m_Joypads[iPad].m_uiButtonsReleased) != 0;
}

bool CInput::ButtonDown(int iPad, unsigned char ucAction)
{
    if (ucAction == 255)
    {
        return m_Joypads[iPad].m_uiButtons != 0;
    }

    if (m_bIsMenuDisplayed[iPad] && ucAction > m_ucMenuActionC)
    {
        return 0;
    }

    unsigned int uiRaw = m_JoypadMap[m_Joypads[iPad].m_ucMappingValue][ucAction];
    unsigned int uiSwapped = (ucAction > m_ucMenuActionC) ? ApplyButtonSwap(iPad, uiRaw) : uiRaw;
    return (uiSwapped & m_Joypads[iPad].m_uiButtons) != 0;
}

float CInput::GetJoypadStick_Menu_LX(unsigned char ucPad)
{
    return m_Joypads[ucPad].m_iNormalizedLeftThumbX;
}

float CInput::GetJoypadStick_Menu_LY(unsigned char ucPad)
{
    return m_Joypads[ucPad].m_iNormalizedLeftThumbY;
}

float CInput::GetJoypadStick_Menu_RX(unsigned char ucPad)
{
    return m_Joypads[ucPad].m_iNormalizedRightThumbX;
}

float CInput::GetJoypadStick_Menu_RY(unsigned char ucPad)
{
    return m_Joypads[ucPad].m_iNormalizedRightThumbY;
}

unsigned char CInput::GetJoypadLTrigger_Menu(unsigned char ucPad)
{
    return m_Joypads[ucPad].m_ucLeftTriggerState;
}

unsigned char CInput::GetJoypadRTrigger_Menu(unsigned char ucPad)
{
    return m_Joypads[ucPad].m_ucRightTriggerState;
}

float CInput::GetJoypadStick_LX(int iPad, bool bCheckMenuDisplay)
{
    if (bCheckMenuDisplay && m_bIsMenuDisplayed[iPad])
    {
        return 0.0f;
    }

    return *m_Joypads[iPad].m_pfLeftThumbXAxisMap * m_Joypads[iPad].m_fSensitivity;
}

float CInput::GetJoypadStick_LY(int iPad, bool bCheckMenuDisplay)
{
    if (bCheckMenuDisplay && m_bIsMenuDisplayed[iPad])
    {
        return 0.0f;
    }

    return *m_Joypads[iPad].m_pfLeftThumbYAxisMap * m_Joypads[iPad].m_fSensitivity;
}

float CInput::GetJoypadStick_RX(int iPad, bool bCheckMenuDisplay)
{
    if (bCheckMenuDisplay && m_bIsMenuDisplayed[iPad])
    {
        return 0.0f;
    }

    return *m_Joypads[iPad].m_pfRightThumbXAxisMap * m_Joypads[iPad].m_fSensitivity;
}

float CInput::GetJoypadStick_RY(int iPad, bool bCheckMenuDisplay)
{
    if (bCheckMenuDisplay && m_bIsMenuDisplayed[iPad])
    {
        return 0.0f;
    }

    return *m_Joypads[iPad].m_pfRightThumbYAxisMap * m_Joypads[iPad].m_fSensitivity;
}

unsigned char CInput::GetJoypadLTrigger(int iPad, bool bCheckMenuDisplay)
{
    if (bCheckMenuDisplay && m_bIsMenuDisplayed[iPad])
    {
        return 0;
    }

    return *m_Joypads[iPad].m_pucLeftTriggerAxisMap;
}

unsigned char CInput::GetJoypadRTrigger(int iPad, bool bCheckMenuDisplay)
{
    if (bCheckMenuDisplay && m_bIsMenuDisplayed[iPad])
    {
        return 0;
    }

    return *m_Joypads[iPad].m_pucRightTriggerAxisMap;
}

void CInput::SetMenuDisplayed(int iPad, bool bVal)
{
    m_bIsMenuDisplayed[iPad] = bVal;
}

void CInput::SetKeyRepeatRate(float fRepeatDelaySecs, float fRepeatRateSecs)
{
    m_fRepeatDelaySecs = fRepeatDelaySecs;
    m_fRepeatRateSecs = fRepeatRateSecs;
}

void CInput::SetDebugSequence(const char *chSequenceA, int (*Func)(LPVOID), LPVOID lpParam)
{
    int iLen = strlen(chSequenceA);

    m_sDebugSequenceName = (char *)operator new[](iLen);
    strcpy(m_sDebugSequenceName, chSequenceA);

    m_pDebugSequenceFn = Func;
    m_pDebugSequenceParam = lpParam;
}

FLOAT CInput::GetIdleSeconds(int iPad)
{
    LARGE_INTEGER qwDeltaTime;
    QueryPerformanceCounter(&qwDeltaTime);

    LARGE_INTEGER fElapsedTime = this->m_LastActivityTime[iPad];
    uint64_t qwNewTime = qwDeltaTime.QuadPart - fElapsedTime.QuadPart;

    return this->m_fTickToSeconds * (qwDeltaTime.LowPart - fElapsedTime.LowPart);
}

bool CInput::UpdateJoypads()
{
    assert(m_bJoypadMapArrayIsSetup);

    SDL_PumpEvents();
    for (int i = 0; i < MAX_JOYPADS; i++)
    {
        JOYPAD *pThisPad = &m_Joypads[i];

        pThisPad->m_uiOldButtons = pThisPad->m_uiButtons;
        pThisPad->m_uiButtons = 0;
        pThisPad->m_iRightThumbY = 0;
        pThisPad->m_iRightThumbX = 0;
        pThisPad->m_iLeftThumbY = 0;
        pThisPad->m_iLeftThumbX = 0;
        pThisPad->m_ucLeftTriggerState = 0;
        pThisPad->m_ucRightTriggerState = 0;
    }

    for (int i = 0; i < MAX_JOYPADS; i++)
    {
        if (!m_Joypads[i].m_bIsDisabled)
        {
            JOYPAD *pThisPad = &m_Joypads[i];

            bool bOldIsConnected = pThisPad->m_bIsConnected;

            pThisPad->m_ucInputStateIndex = (pThisPad->m_ucInputStateIndex + 1) % m_ucInputStateC;

            bool bIsConnected = false;
            if (pThisPad->m_pGamepad != nullptr)
            {
                bIsConnected = SDL_GamepadConnected(pThisPad->m_pGamepad);
                if (!bIsConnected)
                {
                    SDL_CloseGamepad(pThisPad->m_pGamepad);
                    pThisPad->m_pGamepad = nullptr;
                }
            }

            if (!bIsConnected && pThisPad->m_pJoystick != nullptr)
            {
                bIsConnected = SDL_JoystickConnected(pThisPad->m_pJoystick);
                if (!bIsConnected)
                {
                    SDL_CloseJoystick(pThisPad->m_pJoystick);
                    pThisPad->m_pJoystick = nullptr;
                }
            }

            if (!bIsConnected)
            {
                OpenPadDevice(*pThisPad, i);
                if (pThisPad->m_pGamepad != nullptr)
                {
                    bIsConnected = SDL_GamepadConnected(pThisPad->m_pGamepad);
                }
                else if (pThisPad->m_pJoystick != nullptr)
                {
                    bIsConnected = SDL_JoystickConnected(pThisPad->m_pJoystick);
                }
            }

            pThisPad->m_bIsConnected = bIsConnected;

            bool bWasConnected = bOldIsConnected && !pThisPad->m_bIsConnected;
            pThisPad->m_bWasConnected = bWasConnected;

            bool bHasConnected = !bOldIsConnected && pThisPad->m_bIsConnected;
            pThisPad->m_bHasConnected = bHasConnected;

            if (pThisPad->m_bIsConnected)
            {
                SetJoypadValues(pThisPad);

                pThisPad->m_uiButtonsPressed = ~pThisPad->m_uiOldButtons & pThisPad->m_uiButtons;
                pThisPad->m_uiButtonsReleased = ~pThisPad->m_uiButtons & pThisPad->m_uiOldButtons;

                for (int bit = 0; bit < 24; ++bit)
                {
                    if ((pThisPad->m_uiButtonsPressed & (1 << bit)) != 0)
                    {
                        GetStartTime(i, bit);
                    }
                    else if ((pThisPad->m_uiButtons & (1 << bit)) != 0)
                    {
                        UpdateTime(i, bit);
                    }
                }
            }
            else if (pThisPad->m_bWasConnected)
            {
                ClearJoypadValues(pThisPad);
            }

            if (m_pDebugSequenceFn && (pThisPad->m_uiButtonsPressed & (_360_JOY_BUTTON_A | _360_JOY_BUTTON_B | _360_JOY_BUTTON_X | _360_JOY_BUTTON_Y |
                                                                       _360_JOY_BUTTON_RB | _360_JOY_BUTTON_LB)) != 0)
            {
                char chSeq;

                if ((pThisPad->m_uiButtonsPressed & _360_JOY_BUTTON_A) == _360_JOY_BUTTON_A)
                {
                    chSeq = 'A';
                }
                else if ((pThisPad->m_uiButtonsPressed & _360_JOY_BUTTON_B) == _360_JOY_BUTTON_B)
                {
                    chSeq = 'B';
                }
                else if ((pThisPad->m_uiButtonsPressed & _360_JOY_BUTTON_X) == _360_JOY_BUTTON_X)
                {
                    chSeq = 'X';
                }
                else if ((pThisPad->m_uiButtonsPressed & _360_JOY_BUTTON_Y) == _360_JOY_BUTTON_Y)
                {
                    chSeq = 'Y';
                }
                else if ((pThisPad->m_uiButtonsPressed & _360_JOY_BUTTON_LB) == _360_JOY_BUTTON_LB)
                {
                    chSeq = 'L';
                }
                else if ((pThisPad->m_uiButtonsPressed & _360_JOY_BUTTON_RB) == _360_JOY_BUTTON_RB)
                {
                    chSeq = 'R';
                }

                if (m_sDebugSequenceName[m_uiDebugSequenceIndex] == chSeq)
                {
                    if (!m_sDebugSequenceName[m_uiDebugSequenceIndex++])
                    {
                        m_uiDebugSequenceIndex = 0;
                        (m_pDebugSequenceFn)(m_pDebugSequenceParam);
                    }
                }
                else
                {
                    m_uiDebugSequenceIndex = 0;
                }
            }
        }
    }

    return true;
}

void CInput::ClearJoypadValues(JOYPAD *pThisPad)
{
    pThisPad->m_uiButtonsPressed = 0;
    pThisPad->m_uiButtonsReleased = 0;
    pThisPad->m_uiButtons = 0;
    pThisPad->m_ucLeftTriggerState = 0;
    pThisPad->m_ucRightTriggerState = 0;
    pThisPad->m_iRightThumbX = 0;
    pThisPad->m_iRightThumbY = 0;
    pThisPad->m_iLeftThumbX = 0;
    pThisPad->m_iLeftThumbY = 0;
    pThisPad->m_iNormalizedLeftThumbX = 0;
    pThisPad->m_iNormalizedLeftThumbY = 0;
    pThisPad->m_iNormalizedRightThumbX = 0;
    pThisPad->m_iNormalizedRightThumbY = 0;
    pThisPad->m_fNormalizedLeftThumbX = 0.0f;
    pThisPad->m_fNormalizedLeftThumbY = 0.0f;
    pThisPad->m_fNormalizedRightThumbX = 0.0f;
    pThisPad->m_fNormalizedRightThumbY = 0.0f;
}

void CInput::InitTime(void)
{
    LARGE_INTEGER qwTicksPerSec;
    QueryPerformanceFrequency(&qwTicksPerSec);

    m_fTickToSeconds = 1.0 / (float)(int)qwTicksPerSec.LowPart;
    for (int i = 0; i < MAX_JOYPADS; i++)
    {
        m_LastActivityTime[i].QuadPart = 0;
    }
}

void CInput::GetStartTime(int iPad, int iKey)
{
    QueryPerformanceCounter(&m_Timers[iPad][iKey].m_qwStartTime);

    m_Timers[iPad][iKey].m_qwTotalHoldTicks.QuadPart = 0;
    m_Timers[iPad][iKey].m_fTotalHoldTime = 0;
    m_Timers[iPad][iKey].m_fLastRepeatTime = 0;
    m_Timers[iPad][iKey].m_bInitialPressHandled = false;

    m_LastActivityTime[iPad].QuadPart = m_Timers[iPad][iKey].m_qwStartTime.QuadPart;
}

void CInput::SetButtonSwapEnabled(int iPad, int iSlot, bool bEnabled)
{
    if (iPad < 0 || iPad >= MAX_JOYPADS) return;
    if (iSlot < 0 || iSlot >= MAX_SWAP_SLOTS) return;
    m_bSwapEnabled[iPad][iSlot] = bEnabled;
}

void CInput::AddMapButtonSwap(int iPad, int iSlot, int iEntry, unsigned int uiBtnFrom, unsigned int uiBtnTo)
{
    if (iPad < 0 || iPad >= MAX_JOYPADS) return;
    if (iSlot < 0 || iSlot >= MAX_SWAP_SLOTS) return;
    if (iEntry < 0 || iEntry >= MAX_SWAP_ENTRIES) return;
    m_SwapTable[iPad][iSlot][iEntry].btnFrom = uiBtnFrom;
    m_SwapTable[iPad][iSlot][iEntry].btnTo = uiBtnTo;
    if (iEntry >= m_iSwapEntryCount[iPad][iSlot])
        m_iSwapEntryCount[iPad][iSlot] = iEntry + 1;
}

unsigned int CInput::ApplyButtonSwap(int iPad, unsigned int uiInput)
{
    if (iPad < 0 || iPad >= MAX_JOYPADS) return uiInput;

    for (int iSlot = 0; iSlot < MAX_SWAP_SLOTS; iSlot++)
    {
        if (!m_bSwapEnabled[iPad][iSlot]) continue;

        for (int iEntry = 0; iEntry < m_iSwapEntryCount[iPad][iSlot]; iEntry++)
        {
            unsigned int btnFrom = m_SwapTable[iPad][iSlot][iEntry].btnFrom;
            unsigned int btnTo = m_SwapTable[iPad][iSlot][iEntry].btnTo;

            if (uiInput & btnFrom)
            {
                uiInput = (uiInput & ~btnFrom) | btnTo;
            }
            else if (uiInput & btnTo)
            {
                uiInput = (uiInput & ~btnTo) | btnFrom;
            }
        }
    }
    return uiInput;
}

void CInput::UpdateTime(int iPad, int iKey)
{
    LARGE_INTEGER qwDeltaTime;
    QueryPerformanceCounter(&qwDeltaTime);

    uint64_t qwNewTime = qwDeltaTime.QuadPart - m_Timers[iPad][iKey].m_qwStartTime.QuadPart;
    m_Timers[iPad][iKey].m_qwTotalHoldTicks.QuadPart += qwNewTime;

    m_Timers[iPad][iKey].m_qwStartTime = qwDeltaTime;
    m_Timers[iPad][iKey].m_fTotalHoldTime = m_Timers[iPad][iKey].m_fTotalHoldTime + (m_fTickToSeconds * qwNewTime);

    m_LastActivityTime[iPad].QuadPart = m_Timers[iPad][iKey].m_qwStartTime.QuadPart;
}
