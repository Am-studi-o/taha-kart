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

#ifndef HEADER_INTRO_SCREEN_HPP
#define HEADER_INTRO_SCREEN_HPP

#include "guiengine/screen.hpp"

class SFXBase;

namespace irr
{
    namespace video { class ITexture; }
}

/**
  * \brief The studio mark at startup: it rises, lands on the beat of the
  *        sound, holds, and goes.
  *
  * The timing is set by the sound, not the other way round: the mark reaches
  * full size and full brightness at RISE_END, which is where the hit in
  * data/intro/am_intro.ogg lands. A tap on Skip, or the end of the sound, moves
  * on to the main menu. It plays once per launch.
  * \ingroup states_screens
  */
class IntroScreen : public GUIEngine::Screen,
                    public GUIEngine::ScreenSingleton<IntroScreen>
{
private:
    friend class GUIEngine::ScreenSingleton<IntroScreen>;

    /** The moment the mark is fully there, in seconds. The hit is here. */
    static const float RISE_END;
    /** It stays put until here, then fades. */
    static const float HOLD_END;
    /** The whole intro. */
    static const float TOTAL;

    static bool m_played;

    float                 m_time;
    bool                  m_done;
    irr::video::ITexture *m_logo;
    SFXBase              *m_voice;

    void finish();

    IntroScreen();

public:
    /** \return whether the intro has already been shown in this launch. */
    static bool hasPlayed() { return m_played; }

    virtual void loadedFromFile() OVERRIDE {}
    virtual void init() OVERRIDE;
    virtual void tearDown() OVERRIDE;
    virtual void onUpdate(float dt) OVERRIDE;
    virtual void onDraw(float dt) OVERRIDE;
    virtual bool onEscapePressed() OVERRIDE;
    virtual void eventCallback(GUIEngine::Widget* widget,
                               const std::string& name,
                               const int playerID) OVERRIDE;
};   // class IntroScreen

#endif
