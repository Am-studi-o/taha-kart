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

#include "states_screens/story_screen.hpp"

#include <fstream>
#include <sstream>

#include "audio/sfx_base.hpp"
#include "audio/sfx_buffer.hpp"
#include "audio/sfx_manager.hpp"
#include "guiengine/engine.hpp"
#include "guiengine/widgets/label_widget.hpp"
#include "io/file_manager.hpp"
#include "race/grand_prix_data.hpp"
#include "race/grand_prix_manager.hpp"
#include "race/race_manager.hpp"
#include "states_screens/state_manager.hpp"
#include "utils/log.hpp"
#include "utils/string_utils.hpp"

using namespace GUIEngine;

/** How long a line with no voice stays on screen before moving on. */
static const float TEXT_ONLY_TIME = 4.5f;
/** The pause after a spoken line before the next one. */
static const float AFTER_VOICE_PAUSE = 0.8f;

std::map<std::string, std::vector<StoryScreen::Line> > StoryScreen::m_scenes;
bool StoryScreen::m_loaded = false;
std::string StoryScreen::m_next_gp;

// ----------------------------------------------------------------------------
StoryScreen::StoryScreen() : Screen("story.stkgui")
{
    m_playlist_pos = 0;
    m_index        = 0;
    m_voice        = NULL;
    m_silence      = 0.0f;
    m_had_voice    = false;
}   // StoryScreen

// ----------------------------------------------------------------------------
/** The order the client tells the story in. */
std::vector<std::string> StoryScreen::getStoryOrder()
{
    std::vector<std::string> order;
    order.push_back("intro");
    order.push_back("advice_cup1");
    order.push_back("advice_cup2");
    order.push_back("advice_cup3");
    order.push_back("between_overworld_1");
    order.push_back("ending");
    return order;
}   // getStoryOrder

// ----------------------------------------------------------------------------
/** The cup definitions are named 1_..., 2_..., 3_..., and that is the only thing
 *  that ties a cup to the scene the father says before it. */
std::string StoryScreen::getSceneForGP(const std::string &gp_id)
{
    if (gp_id.size() < 2) return "";
    if (gp_id[0] == '1' && gp_id[1] == '_') return "advice_cup1";
    if (gp_id[0] == '2' && gp_id[1] == '_') return "advice_cup2";
    if (gp_id[0] == '3' && gp_id[1] == '_') return "advice_cup3";
    return "";
}   // getSceneForGP

// ----------------------------------------------------------------------------
void StoryScreen::setScenes(const std::vector<std::string> &scene_ids)
{
    m_playlist     = scene_ids;
    m_playlist_pos = 0;
}   // setScenes

// ----------------------------------------------------------------------------
/** Reads data/story/dialog.tsv: scene, speaker, voice file and text, one line
 *  per spoken line, separated by tabs. Missing file is not an error, the
 *  screen simply has nothing to show. */
void StoryScreen::loadStory()
{
    if (m_loaded) return;
    m_loaded = true;

    const std::string file = file_manager->getAsset("story/dialog.tsv");
    std::ifstream in(file.c_str());
    if (!in.is_open())
    {
        Log::warn("StoryScreen", "No story text at '%s', the story is skipped.",
                  file.c_str());
        return;
    }

    std::string row;
    while (std::getline(in, row))
    {
        if (row.empty() || row[0] == '#') continue;
        std::istringstream ss(row);
        std::string scene, speaker, audio, text;
        if (!std::getline(ss, scene,   '\t')) continue;
        if (!std::getline(ss, speaker, '\t')) continue;
        if (!std::getline(ss, audio,   '\t')) continue;
        std::getline(ss, text);

        Line l;
        l.m_speaker = speaker;
        l.m_audio   = audio;
        l.m_text    = text;
        m_scenes[scene].push_back(l);
    }
    Log::info("StoryScreen", "Story loaded: %d scene(s).", (int)m_scenes.size());
}   // loadStory

// ----------------------------------------------------------------------------
void StoryScreen::init()
{
    Screen::init();
    loadStory();
    if (m_playlist.empty()) m_playlist = getStoryOrder();
    m_playlist_pos = 0;
    playScene(m_playlist[0]);
}   // init

// ----------------------------------------------------------------------------
void StoryScreen::tearDown()
{
    stopVoice();
    Screen::tearDown();
}   // tearDown

// ----------------------------------------------------------------------------
void StoryScreen::playScene(const std::string &scene_id)
{
    std::map<std::string, std::vector<Line> >::iterator it = m_scenes.find(scene_id);
    if (it == m_scenes.end() || it->second.empty())
    {
        Log::warn("StoryScreen", "Scene '%s' has no lines.", scene_id.c_str());
        nextLine();
        return;
    }
    m_index = 0;
    showLine(0);
}   // playScene

// ----------------------------------------------------------------------------
void StoryScreen::showLine(unsigned int n)
{
    stopVoice();
    m_silence   = 0.0f;
    m_had_voice = false;

    std::vector<Line> &lines = m_scenes[m_playlist[m_playlist_pos]];
    if (n >= lines.size()) return;
    m_index = n;

    LabelWidget *speaker = getWidget<LabelWidget>("speaker");
    LabelWidget *line    = getWidget<LabelWidget>("line");
    if (speaker != NULL)
        speaker->setText(StringUtils::utf8ToWide(lines[n].m_speaker), true);
    if (line != NULL)
        line->setText(StringUtils::utf8ToWide(lines[n].m_text), true);

    playVoice(lines[n].m_audio);
}   // showLine

// ----------------------------------------------------------------------------
/** Starts the voice of a line. A missing or unreadable file just means the
 *  line is read as text; the game never depends on the recordings. */
void StoryScreen::playVoice(const std::string &audio)
{
    if (audio.empty()) return;
    SFXManager *sfx_manager = SFXManager::get();
    if (sfx_manager == NULL) return;

    const std::string path = file_manager->getAsset("story/audio/" + audio);
    if (path.empty() || !file_manager->fileExists(path)) return;

    SFXBuffer *buffer = sfx_manager->addSingleSfx("story_" + audio, path,
                                                  false, 0.0f, 0.0f, 1.0f);
    if (buffer == NULL) return;

    m_voice = sfx_manager->createSoundSource(buffer);
    if (m_voice != NULL) m_voice->play();
}   // playVoice

// ----------------------------------------------------------------------------
void StoryScreen::stopVoice()
{
    if (m_voice == NULL) return;
    m_voice->stop();
    m_voice->deleteSFX();
    m_voice = NULL;
}   // stopVoice

// ----------------------------------------------------------------------------
void StoryScreen::nextLine()
{
    if (m_playlist.empty() || m_playlist_pos >= m_playlist.size())
    {
        stopVoice();
        StateManager::get()->popMenu();
        return;
    }

    std::vector<Line> &lines = m_scenes[m_playlist[m_playlist_pos]];
    if (m_index + 1 < lines.size())
    {
        showLine(m_index + 1);
        return;
    }

    // End of this scene: the next one, or back to where we came from.
    if (m_playlist_pos + 1 < m_playlist.size())
    {
        m_playlist_pos++;
        playScene(m_playlist[m_playlist_pos]);
        return;
    }

    stopVoice();
    StateManager::get()->popMenu();

    // The father has had his say: now the cup he was talking about.
    if (!m_next_gp.empty())
    {
        const std::string gp_id = m_next_gp;
        m_next_gp.clear();
        const GrandPrixData *gp = grand_prix_manager->getGrandPrix(gp_id);
        if (gp != NULL)
            RaceManager::get()->startGP(*gp, false, false);
    }
}   // nextLine

// ----------------------------------------------------------------------------
void StoryScreen::onUpdate(float dt)
{
    if (m_playlist.empty() || m_playlist_pos >= m_playlist.size()) return;

    if (m_voice != NULL)
    {
        if (m_voice->getStatus() == SFXBase::SFX_PLAYING)
        {
            m_silence = 0.0f;
            return;
        }
        // The line finished: a short pause, then the next one.
        stopVoice();
        m_had_voice = true;
        m_silence   = 0.0f;
        return;
    }

    m_silence += dt;
    const float wait = m_had_voice ? AFTER_VOICE_PAUSE : TEXT_ONLY_TIME;
    if (m_silence > wait) nextLine();
}   // onUpdate

// ----------------------------------------------------------------------------
void StoryScreen::eventCallback(Widget* widget, const std::string& name,
                                const int playerID)
{
    if (name == "next")
    {
        nextLine();
        return;
    }
    if (name == "back")
    {
        stopVoice();
        StateManager::get()->popMenu();
        return;
    }
}   // eventCallback
