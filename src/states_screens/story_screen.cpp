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
#include "graphics/2dutils.hpp"
#include "graphics/irr_driver.hpp"
#include "guiengine/engine.hpp"
#include "guiengine/scalable_font.hpp"
#include "karts/kart_properties.hpp"
#include "karts/kart_properties_manager.hpp"
#include "guiengine/widgets/button_widget.hpp"
#include "guiengine/widgets/label_widget.hpp"
#include "io/file_manager.hpp"
#include "race/grand_prix_data.hpp"
#include "race/grand_prix_manager.hpp"
#include "race/race_manager.hpp"
#include "states_screens/state_manager.hpp"
#include "utils/log.hpp"
#include "utils/string_utils.hpp"

#include <ITexture.h>
#include <IVideoDriver.h>

using namespace irr;
using namespace GUIEngine;

/** How long a line with no voice stays on screen before moving on. */
static const float TEXT_ONLY_TIME = 4.5f;
/** The pause after a spoken line before the next one. */
static const float AFTER_VOICE_PAUSE = 0.8f;

std::map<std::string, std::vector<StoryScreen::Line> > StoryScreen::m_scenes;
bool StoryScreen::m_loaded = false;
std::string StoryScreen::m_next_gp;
StoryScreen::AfterStory StoryScreen::m_after = StoryScreen::AFTER_NONE;

// ----------------------------------------------------------------------------
StoryScreen::StoryScreen() : Screen("story.stkgui")
{
    m_playlist_pos = 0;
    m_index        = 0;
    m_voice        = NULL;
    m_portrait     = NULL;
    m_next_button  = NULL;
    m_silence      = 0.0f;
    m_had_voice    = false;
    m_auto         = false;
    m_hold         = 0.0f;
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
    order.push_back("malek_between_cup2");
    order.push_back("malek_after_final");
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
    m_auto         = false;
    m_after        = AFTER_NONE;
    // Whatever was going to be started when the last scene ends belongs to the
    // visit that asked for it. The cup screen sets it again right after this
    // call; the menu does not, so the story read from the menu never starts a
    // cup the boy walked away from earlier.
    m_next_gp.clear();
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
    m_next_button = getWidget<GUIEngine::ButtonWidget>("next");
    if (m_next_button != NULL) m_next_button->setVisible(false);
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

    // The text itself is drawn in onDraw, over a dark panel and beside the
    // speaker's face, so nothing here sets a widget's text.

    setPortrait(lines[n].m_speaker);

    // The words and the voice begin together. The button waits until the voice is
    // over, so nothing on the screen invites the boy to skip the line he is hearing.
    if (m_next_button != NULL) m_next_button->setVisible(false);
    playVoice(lines[n].m_audio);
    if (m_voice == NULL && m_next_button != NULL) m_next_button->setVisible(true);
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
/** Taha's face is the face of the kart he drives, so the two can never disagree.
 *  His father does not race at all, so his face is a picture of its own that lives
 *  beside the game's icons; with no picture the line is simply read as text. */
void StoryScreen::setPortrait(const std::string &speaker)
{
    m_portrait = NULL;

    if (speaker == "\xd8\xb7\xd9\x87")                 // طه
    {
        // The boy's own face, drawn in the same style as his father's: the penguin's
        // kart icon is what he drives, not who is speaking.
        const std::string file = file_manager->getAsset("gui/icons/taha.png");
        if (file.empty() || !file_manager->fileExists(file)) return;
        m_portrait = irr_driver->getTexture(file);
        return;
    }

    if (speaker == "\xd8\xb9\xd8\xa8\xd8\xaf\xd8\xa7\xd9\x84\xd8\xb1\xd8\xad\xd9\x85\xd9\x86")
    {                                                    // عبدالرحمن
        const std::string file = file_manager->getAsset("gui/icons/baba.png");
        if (file.empty() || !file_manager->fileExists(file)) return;
        m_portrait = irr_driver->getTexture(file);
        return;
    }

    // Taha's friend Malik races beside him, so he needs a face of his own in the
    // same style: the boy's own picture lives beside the game's icons like his
    // father's, and a line with no picture is simply read as text.
    if (speaker == "\xd9\x85\xd8\xa7\xd9\x84\xd9\x83")   // مالك
    {
        const std::string file = file_manager->getAsset("gui/icons/malek.png");
        if (file.empty() || !file_manager->fileExists(file)) return;
        m_portrait = irr_driver->getTexture(file);
    }
}   // setPortrait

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

    const AfterStory after = m_after;
    m_after = AFTER_NONE;

    // The father has had his say: now the cup he was talking about.
    if (!m_next_gp.empty())
    {
        const std::string gp_id = m_next_gp;
        m_next_gp.clear();
        const GrandPrixData *gp = grand_prix_manager->getGrandPrix(gp_id);
        if (gp != NULL)
            RaceManager::get()->startGP(*gp, false, false);
        return;
    }

    // Spoken between the races or at the end: carry on with the cup.
    if (after == AFTER_NEXT_RACE)
        RaceManager::get()->next();
}   // nextLine

// ----------------------------------------------------------------------------
void StoryScreen::onUpdate(float dt)
{
    if (m_playlist.empty() || m_playlist_pos >= m_playlist.size()) return;

    if (m_voice != NULL)
    {
        if (m_voice->getStatus() == SFXBase::SFX_PLAYING) return;

        // The line has been read out in full.
        stopVoice();
        m_had_voice = true;
        m_hold      = 0.0f;
        if (!m_auto)
        {
            // Watched from the menu: the button that moves on.
            if (m_next_button != NULL) m_next_button->setVisible(true);
            return;
        }
    }

    if (!m_auto) return;

    // In the flow of the game nobody has to press anything: the next line comes
    // when the voice is done, and the last one leads into the race. A line with no
    // voice gets a longer pause so it can still be read.
    m_hold += dt;
    if (m_hold > (m_had_voice ? 0.8f : 2.5f))
    {
        m_hold = 0.0f;
        nextLine();
    }
}   // onUpdate

// ----------------------------------------------------------------------------
/** Breaks a line into rows that fit the given width, on spaces. */
static std::vector<core::stringw> wrapText(gui::ScalableFont *font,
                                           const core::stringw &text,
                                           s32 max_width)
{
    std::vector<core::stringw> rows;
    std::vector<core::stringw> words;
    core::stringw word;
    for (u32 i = 0; i < text.size(); i++)
    {
        if (text[i] == L' ')
        {
            if (word.size() > 0) words.push_back(word);
            word = L"";
        }
        else
        {
            word += text[i];
        }
    }
    if (word.size() > 0) words.push_back(word);

    core::stringw row;
    for (u32 i = 0; i < words.size(); i++)
    {
        core::stringw trial = row.size() > 0 ? row + L" " + words[i] : words[i];
        if (row.size() == 0 ||
            font->getDimension(trial.c_str()).Width <= (u32)max_width)
            row = trial;
        else
        {
            rows.push_back(row);
            row = words[i];
        }
    }
    if (row.size() > 0) rows.push_back(row);
    return rows;
}   // wrapText

// ----------------------------------------------------------------------------
/** The dialogue itself: a dark panel so the words read on any background, the
 *  speaker's face beside them, and white text over the top. */
void StoryScreen::onDraw(float dt)
{
    if (m_playlist.empty() || m_playlist_pos >= m_playlist.size()) return;
    std::vector<Line> &lines = m_scenes[m_playlist[m_playlist_pos]];
    if (m_index >= lines.size()) return;

    const core::dimension2d<u32> size =
        GUIEngine::getDriver()->getCurrentRenderTargetSize();
    const s32 w = (s32)size.Width;
    const s32 h = (s32)size.Height;

    // The panel sits low, wide, and dark enough for white words on any track. It stops
    // above the Next button: everything drawn here lands on top of the widgets, so a
    // panel that reached the bottom of the screen painted over the button and left it
    // looking washed out.
    const s32 panel_top = (s32)(h * 0.52f);
    const s32 panel_bottom = (s32)(h * 0.84f);
    GL32_draw2DRectangle(video::SColor(180, 8, 8, 10),
                         core::rect<s32>((s32)(w * 0.03f), panel_top,
                                         (s32)(w * 0.97f), panel_bottom));

    gui::ScalableFont *title_font = GUIEngine::getTitleFont();
    gui::ScalableFont *text_font  = GUIEngine::getLargeFont();
    const video::SColor white(255, 255, 255, 255);

    // The face of whoever is talking, on the right.
    s32 portrait_size = 0;
    s32 text_right = w - (s32)(w * 0.05f);
    if (m_portrait != NULL)
    {
        // The size the texture really has in memory, not the size of the file it came
        // from: a picture larger than the size the engine keeps is stored scaled down,
        // and asking for the original size made the drawing sample past the edge and
        // tile the face instead of showing it once.
        const core::dimension2d<u32> tex = m_portrait->getSize();
        const s32 ph = (s32)((panel_bottom - panel_top) * 0.78f);
        const s32 pw = tex.Height > 0 ? (s32)(ph * (float)tex.Width / (float)tex.Height) : ph;
        const s32 px = w - (s32)(w * 0.06f) - pw;
        const s32 py = panel_top + (s32)((panel_bottom - panel_top - ph) * 0.5f);
        draw2DImage(m_portrait,
                    core::rect<s32>(px, py, px + pw, py + ph),
                    core::rect<s32>(core::position2d<s32>(0, 0),
                                    core::dimension2d<s32>((s32)tex.Width,
                                                           (s32)tex.Height)),
                    NULL, white, true);
        text_right = px - (s32)(w * 0.02f);
    }

    const s32 text_left = (s32)(w * 0.06f);
    const s32 text_width = text_right - text_left;

    // The client asked for words that read at arm's length: a bigger body, a heavier
    // stroke and a dark edge behind every letter, on the speaker's name as well. The
    // size comes from the panel itself, so the longest line still fits in two or three
    // rows and nothing runs out under the panel. Both fonts are shared with the rest
    // of the game, so their scale and border go back the way they were before this
    // frame ends.
    const float text_scale_was  = text_font->getScale();
    const float title_scale_was = title_font->getScale();

    const s32 panel_height = panel_bottom - panel_top;
    const s32 name_band    = (s32)(panel_height * 0.22f);
    const s32 text_space   = panel_height - name_band - (s32)(h * 0.02f);

    const core::stringw text = StringUtils::utf8ToWide(lines[m_index].m_text);
    std::vector<core::stringw> rows;
    float body_scale = 1.95f;
    for (int attempt = 0; attempt < 7; attempt++)
    {
        text_font->setScale(body_scale);
        rows = wrapText(text_font, text, text_width);
        s32 total = 0;
        for (u32 i = 0; i < rows.size(); i++)
            total += (s32)text_font->getDimension(rows[i].c_str()).Height +
                     (s32)(h * 0.010f);
        if (rows.size() <= 3 && total <= text_space) break;
        body_scale -= 0.15f;
    }
    if (body_scale < 1.0f) body_scale = 1.0f;
    text_font->setScale(body_scale);

    // A black edge behind the letters is what makes them read over a bright track, and
    // it thickens a thin face that has no bold variant to switch to.
    text_font->setBlackBorder(true);
    title_font->setBlackBorder(true);
    title_font->setScale(1.45f);

    // The speaker, larger than the line, above it. Set in the same face as the line:
    // the title face is heavier than it is clear, and a short name in it reads badly at
    // the size of a phone screen.
    const core::stringw speaker = StringUtils::utf8ToWide(lines[m_index].m_speaker);
    text_font->setScale(body_scale * 1.15f);
    const s32 speaker_h = (s32)text_font->getDimension(speaker.c_str()).Height;
    text_font->draw(speaker,
                     core::rect<s32>(text_left, panel_top + (s32)(h * 0.012f),
                                     text_right, panel_top + (s32)(h * 0.012f) + speaker_h),
                     white, true, false, NULL);
    text_font->setScale(body_scale);

    // The line, wrapped to the space beside the face.
    // A dark halo drawn round every letter, then the letter on top: the font has no bold
    // face, and the black edge alone was too thin to hold the words apart from a bright
    // track. The offset grows with the screen so it stays the same weight on a phone.
    const s32 edge = (s32)(h * 0.0022f) + 1;
    const video::SColor ink(255, 0, 0, 0);
    s32 y = panel_top + (s32)(h * 0.012f) + speaker_h + (s32)(h * 0.012f);
    for (u32 i = 0; i < rows.size(); i++)
    {
        const s32 row_h = (s32)text_font->getDimension(rows[i].c_str()).Height;
        const core::rect<s32> box(text_left, y, text_right, y + row_h);
        for (s32 dx = -edge; dx <= edge; dx += edge)
            for (s32 dy = -edge; dy <= edge; dy += edge)
                if (dx != 0 || dy != 0)
                    text_font->draw(rows[i],
                                    core::rect<s32>(box.UpperLeftCorner.X + dx,
                                                    box.UpperLeftCorner.Y + dy,
                                                    box.LowerRightCorner.X + dx,
                                                    box.LowerRightCorner.Y + dy),
                                    ink, true, false, NULL);
        text_font->draw(rows[i], box, white, true, false, NULL);
        y += row_h + (s32)(h * 0.010f);
    }

    text_font->setBlackBorder(false);
    title_font->setBlackBorder(false);
    text_font->setScale(text_scale_was);
    title_font->setScale(title_scale_was);
}   // onDraw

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
        // Leaving early cancels the cup the father was about to introduce.
        stopVoice();
        m_next_gp.clear();
        StateManager::get()->popMenu();
        return;
    }
}   // eventCallback
