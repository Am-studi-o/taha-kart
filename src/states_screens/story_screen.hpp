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
//
//  This program is distributed in the hope that it will be useful,
//  but WITHOUT ANY WARRANTY; without even the implied warranty of
//  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
//  GNU General Public License for more details.
//
//  You should have received a copy of the GNU General Public License
//  along with this program; if not, write to the Free Software
//  Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA  02111-1307, USA.

#ifndef HEADER_STORY_SCREEN_HPP
#define HEADER_STORY_SCREEN_HPP

#include <map>
#include <string>
#include <vector>

#include "guiengine/screen.hpp"

class SFXBase;
namespace irr { namespace gui { class ScalableFont; } }

namespace GUIEngine
{
    class Widget;
    class ButtonWidget;
}

/**
  * \brief Shows the story of Taha and his father, one spoken line at a time.
  *
  * The text, the speaker and the name of the voice file for every line are in
  * data/story/dialog.tsv, which is generated from data/story/story.xml. The text
  * and the voice start in the same frame, and the Next button only appears once
  * the voice has finished, so the boy reads and hears the same line together.
  * \ingroup states_screens
  */
class StoryScreen : public GUIEngine::Screen,
                    public GUIEngine::ScreenSingleton<StoryScreen>
{
private:
    friend class GUIEngine::ScreenSingleton<StoryScreen>;

    /** One spoken line. */
    struct Line
    {
        std::string m_speaker;
        std::string m_text;
        std::string m_audio;
    };

    /** scene id -> its lines, read once. */
    static std::map<std::string, std::vector<Line> > m_scenes;
    static bool m_loaded;

    /** When the story is over, start this cup instead of going back. Empty means
     *  go back. The id is a grand prix id, looked up when the last line is done. */
    static std::string m_next_gp;

public:
    /** What happens after the last line, for the scenes that play inside the game
     *  instead of from the menu. */
    enum AfterStory { AFTER_NONE = 0, AFTER_NEXT_RACE };

private:
    static AfterStory m_after;

    /** Inside the game the story moves on by itself as soon as a voice ends; from
     *  the menu it waits for the boy to press the button. */
    bool  m_auto;
    float m_hold;

    /** The scenes to play, in order. */
    std::vector<std::string> m_playlist;
    unsigned int             m_playlist_pos;

    unsigned int             m_index;
    SFXBase                 *m_voice;
    /** The icon of whoever is speaking, from the kart the game already has. */
    irr::video::ITexture    *m_portrait;
    GUIEngine::ButtonWidget *m_next_button;
    float                    m_silence;
    /** True once the current line has had a voice, so the pause after it is
     *  short instead of the full text-only time. */
    bool                     m_had_voice;

    void loadStory();
    void playScene(const std::string &scene_id);
    void showLine(unsigned int n);
    void playVoice(const std::string &audio);
    void setPortrait(const std::string &speaker);
    void stopVoice();
    void nextLine();

    StoryScreen();

public:
    void setScenes(const std::vector<std::string> &scene_ids);

    /** Start this cup when the story ends. */
    void setNextGP(const std::string &gp_id) { m_next_gp = gp_id; }

    /** True: the lines advance by themselves when their voice ends. */
    void setAutoAdvance(bool on) { m_auto = on; }

    /** What to do when the last line has been read. */
    void setAfterStory(AfterStory after) { m_after = after; }

    /** The scene the father says before a cup, or "" for a cup with no scene. */
    static std::string getSceneForGP(const std::string &gp_id);

    /** The scenes of the story, in the order the client tells it. */
    static std::vector<std::string> getStoryOrder();

    virtual void loadedFromFile() OVERRIDE {}
    virtual void init() OVERRIDE;
    virtual void tearDown() OVERRIDE;
    virtual void onUpdate(float dt) OVERRIDE;
    virtual void onDraw(float dt) OVERRIDE;
    virtual void eventCallback(GUIEngine::Widget* widget,
                               const std::string& name,
                               const int playerID) OVERRIDE;
};   // class StoryScreen

#endif
