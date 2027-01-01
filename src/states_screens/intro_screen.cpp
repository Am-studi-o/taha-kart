//
//  Taha Kart - a SuperTuxKart fork
//  Copyright (C) 2026 AM Studios
//
//  The original SuperTuxKart code this file is built on is Copyright (C)
//  2005-2025 SuperTuxKart contributors, licensed under the GNU General Public
//  License version 3 or later. See the CREDITS and COPYING files.
//
//  This program is free software; you can redistribute it and/or
//  modify it under the terms of the GNU General Public License
//  as published by the Free Software Foundation; either version 3
//  of the License, or (at your option) any later version.

#include "states_screens/intro_screen.hpp"

#include <algorithm>

#include "audio/sfx_base.hpp"
#include "audio/sfx_buffer.hpp"
#include "audio/sfx_manager.hpp"
#include "graphics/2dutils.hpp"
#include "graphics/irr_driver.hpp"
#include "guiengine/engine.hpp"
#include "io/file_manager.hpp"
#include "states_screens/main_menu_screen.hpp"
#include "states_screens/state_manager.hpp"
#include "utils/log.hpp"

#include <IVideoDriver.h>
#include <ITexture.h>

using namespace irr;
using namespace GUIEngine;

const float IntroScreen::RISE_END = 2.6f;
const float IntroScreen::HOLD_END = 3.4f;
const float IntroScreen::TOTAL    = 4.0f;

bool IntroScreen::m_played = false;

// ----------------------------------------------------------------------------
IntroScreen::IntroScreen() : Screen("intro.stkgui")
{
    m_time  = 0.0f;
    m_done  = false;
    m_logo  = NULL;
    m_voice = NULL;
}   // IntroScreen

// ----------------------------------------------------------------------------
void IntroScreen::init()
{
    Screen::init();

    m_time = 0.0f;
    m_done = false;

    m_logo = irr_driver->getTexture(FileManager::GUI_ICON, "am_logo.png");
    if (m_logo == NULL)
        Log::warn("IntroScreen", "No studio mark to show.");

    // The sound the mark lands on. A missing file just means a silent intro.
    SFXManager *sfx_manager = SFXManager::get();
    if (sfx_manager != NULL)
    {
        const std::string path = file_manager->getAsset("intro/am_intro.ogg");
        if (!path.empty() && file_manager->fileExists(path))
        {
            SFXBuffer *buffer = sfx_manager->addSingleSfx("am_intro", path,
                                                          false, 0.0f, 0.0f, 1.0f);
            if (buffer != NULL)
            {
                m_voice = sfx_manager->createSoundSource(buffer);
                if (m_voice != NULL) m_voice->play();
            }
        }
    }
}   // init

// ----------------------------------------------------------------------------
void IntroScreen::tearDown()
{
    if (m_voice != NULL)
    {
        m_voice->stop();
        m_voice->deleteSFX();
        m_voice = NULL;
    }
    Screen::tearDown();
}   // tearDown

// ----------------------------------------------------------------------------
/** Leaves the intro for the menu. It replaces the intro rather than sitting on
 *  top of it, so Back from the menu does not come back here. */
void IntroScreen::finish()
{
    if (m_done) return;
    m_done   = true;
    m_played = true;
    StateManager::get()->replaceTopMostScreen(MainMenuScreen::getInstance());
}   // finish

// ----------------------------------------------------------------------------
void IntroScreen::onUpdate(float dt)
{
    if (m_done) return;
    m_time += dt;
    if (m_time >= TOTAL) finish();
}   // onUpdate

// ----------------------------------------------------------------------------
void IntroScreen::onDraw(float dt)
{
    if (m_done || m_logo == NULL) return;

    const core::dimension2d<u32> size =
        GUIEngine::getDriver()->getCurrentRenderTargetSize();
    const s32 w = (s32)size.Width;
    const s32 h = (s32)size.Height;

    // Black behind it, so the menu's background does not show through.
    GL32_draw2DRectangle(video::SColor(255, 0, 0, 0),
                         core::rect<s32>(0, 0, w, h));

    // Rise: the mark grows and brightens until the hit, then holds, then goes.
    float scale = 1.0f;
    float alpha = 1.0f;
    if (m_time < RISE_END)
    {
        const float t = m_time / RISE_END;
        // Ease out: quick at first, settling exactly as the hit lands.
        const float eased = 1.0f - (1.0f - t) * (1.0f - t);
        scale = 0.55f + 0.45f * eased;
        alpha = eased;
    }
    else if (m_time > HOLD_END)
    {
        const float t = (m_time - HOLD_END) / (TOTAL - HOLD_END);
        alpha = 1.0f - std::min(1.0f, std::max(0.0f, t));
    }

    // The size the texture really has in memory, not the size of the file it was
    // loaded from: a gui icon is loaded scaled down, and asking for the original
    // size made the drawing sample past the edge and tile the mark five times
    // across the screen.
    const core::dimension2d<u32> tex = m_logo->getSize();
    const s32 target_h = (s32)(std::min(w, h) * 0.55f * scale);
    const s32 target_w = tex.Height > 0
                       ? (s32)(target_h * (float)tex.Width / (float)tex.Height)
                       : target_h;
    const s32 x = (w - target_w) / 2;
    const s32 y = (h - target_h) / 2;

    draw2DImage(m_logo,
                core::rect<s32>(x, y, x + target_w, y + target_h),
                core::rect<s32>(core::position2d<s32>(0, 0),
                                core::dimension2d<s32>((s32)tex.Width,
                                                       (s32)tex.Height)),
                NULL,
                video::SColor((u32)(alpha * 255.0f), 255, 255, 255),
                true);
}   // onDraw

// ----------------------------------------------------------------------------
bool IntroScreen::onEscapePressed()
{
    finish();
    return true;
}   // onEscapePressed

// ----------------------------------------------------------------------------
void IntroScreen::eventCallback(Widget* widget, const std::string& name,
                                const int playerID)
{
    if (name == "skip") finish();
}   // eventCallback
