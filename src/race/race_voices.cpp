//
//  race_voices.cpp
//  Taha Kart
//

#include "race/race_voices.hpp"

#include "audio/sfx_base.hpp"
#include "audio/sfx_buffer.hpp"
#include "audio/sfx_manager.hpp"
#include "graphics/2dutils.hpp"
#include "graphics/irr_driver.hpp"
#include "guiengine/engine.hpp"
#include "guiengine/scalable_font.hpp"
#include "io/file_manager.hpp"
#include "utils/log.hpp"
#include "utils/string_utils.hpp"

#include <fstream>
#include <sstream>

RaceVoices *RaceVoices::m_singleton = NULL;

namespace
{
    /** A line may not start closer than this to the one before it. */
    const float MIN_GAP = 4.0f;
    /** How long the words stay on the screen. */
    const float TEXT_TIME = 6.0f;
}

// ----------------------------------------------------------------------------
RaceVoices *RaceVoices::get()
{
    if (m_singleton == NULL) m_singleton = new RaceVoices();
    return m_singleton;
}   // get

// ----------------------------------------------------------------------------
void RaceVoices::destroy()
{
    delete m_singleton;
    m_singleton = NULL;
}   // destroy

// ----------------------------------------------------------------------------
RaceVoices::RaceVoices()
{
    m_voice     = NULL;
    m_text_time = 0.0f;
    m_gap       = 0.0f;
    m_loaded    = false;
}   // RaceVoices

// ----------------------------------------------------------------------------
RaceVoices::~RaceVoices()
{
    if (m_voice != NULL) m_voice->deleteSFX();
}   // ~RaceVoices

// ----------------------------------------------------------------------------
/** Reads data/race_voices/voices.tsv once: the file, the speaker, the moment in
 *  the race the line belongs to, and the words. */
void RaceVoices::load()
{
    if (m_loaded) return;
    m_loaded = true;

    const std::string path =
        file_manager->getAsset("race_voices/voices.tsv");
    if (path.empty() || !file_manager->fileExists(path))
    {
        Log::warn("RaceVoices", "No race voices list found, the race is silent.");
        return;
    }

    std::ifstream in(path.c_str());
    std::string row;
    while (std::getline(in, row))
    {
        if (row.empty() || row[0] == '#') continue;
        std::istringstream ss(row);
        Line line;
        std::string moment;
        if (!std::getline(ss, line.m_file,    '\t')) continue;
        if (!std::getline(ss, line.m_speaker, '\t')) continue;
        if (!std::getline(ss, moment,         '\t')) continue;
        if (!std::getline(ss, line.m_text))          continue;
        if (line.m_file == "file") continue;      // the column titles
        m_moments[moment].push_back(line);
    }
    Log::info("RaceVoices", "%d moments of race talk loaded.",
              (int)m_moments.size());
}   // load

// ----------------------------------------------------------------------------
void RaceVoices::reset()
{
    if (m_voice != NULL)
    {
        m_voice->stop();
        m_voice->deleteSFX();
        m_voice = NULL;
    }
    m_queue.clear();
    m_said.clear();
    m_text.clear();
    m_speaker.clear();
    m_text_time = 0.0f;
    m_gap       = 0.0f;
}   // reset

// ----------------------------------------------------------------------------
/** The moment happened. A moment is used once in a race, and its lines queue up
 *  behind whatever is being said, so two lines never land on top of each other. */
void RaceVoices::say(const std::string &moment)
{
    load();
    if (m_said.find(moment) != m_said.end()) return;
    m_said.insert(moment);

    MomentMap::const_iterator it = m_moments.find(moment);
    if (it == m_moments.end())
    {
        Log::warn("TahaKart", "race talk: no line for the moment %s", moment.c_str());
        return;
    }
    Log::info("TahaKart", "race talk: the moment %s has %d line(s)",
              moment.c_str(), (int)it->second.size());
    for (unsigned int i = 0; i < it->second.size(); i++)
        m_queue.push_back(it->second[i]);
}   // say

// ----------------------------------------------------------------------------
void RaceVoices::playNext()
{
    if (m_queue.empty()) return;

    const Line line = m_queue.front();
    m_queue.pop_front();

    const std::string path =
        file_manager->getAsset("race_voices/" + line.m_file);
    if (path.empty() || !file_manager->fileExists(path))
    {
        Log::warn("RaceVoices", "Missing race voice '%s'.", line.m_file.c_str());
        return;
    }

    SFXManager *sfx_manager = SFXManager::get();
    if (sfx_manager == NULL) return;

    SFXBuffer *buffer = NULL;
    std::map<std::string, SFXBuffer*>::iterator it = m_buffers.find(line.m_file);
    if (it != m_buffers.end())
    {
        buffer = it->second;
    }
    else
    {
        // The same call the story makes for its own voices: the file is added to
        // the manager as a sound of its own, not as one of the game's effects.
        buffer = sfx_manager->addSingleSfx("race_" + line.m_file, path,
                                           false, 0.0f, 0.0f, 1.0f);
        if (buffer != NULL) m_buffers[line.m_file] = buffer;
    }
    if (buffer == NULL)
    {
        Log::warn("TahaKart", "race talk: no sound buffer for %s", line.m_file.c_str());
        return;
    }

    if (m_voice != NULL)
    {
        m_voice->deleteSFX();
        m_voice = NULL;
    }
    m_voice = sfx_manager->createSoundSource(buffer);
    if (m_voice != NULL) m_voice->play();

    Log::info("TahaKart", "race talk: saying %s", line.m_file.c_str());
    m_text      = line.m_text;
    m_speaker   = line.m_speaker;
    m_text_time = TEXT_TIME;
    m_gap       = MIN_GAP;
}   // playNext

// ----------------------------------------------------------------------------
void RaceVoices::update(float dt)
{
    if (m_gap > 0.0f) m_gap -= dt;
    if (m_text_time > 0.0f) m_text_time -= dt;

    if (m_voice != NULL && m_voice->getStatus() != SFXBase::SFX_PLAYING)
    {
        m_voice->deleteSFX();
        m_voice = NULL;
    }

    // One at a time, and a gap after each: a line never cuts off the one before it.
    if (m_voice == NULL && m_gap <= 0.0f && !m_queue.empty()) playNext();
}   // update

// ----------------------------------------------------------------------------
/** The dark panel the line is written on, drawn before the font batch: the words
 *  have to read over a bright track, and this also shows that the drawing path
 *  reaches the screen. */
void RaceVoices::drawPanel()
{
    if (m_text_time <= 0.0f || m_text.empty()) return;

    const core::dimension2d<u32> size = irr_driver->getActualScreenSize();
    if (size.Width == 0 || size.Height == 0) return;

    const int top    = (int)(size.Height * 0.13f);
    const int height = (int)(size.Height * 0.05f);
    const int left   = (int)(size.Width  * 0.10f);
    const int width  = (int)(size.Width  * 0.80f);

    GL32_draw2DRectangle(video::SColor(150, 0, 0, 0),
                         core::rect<s32>(left - 12, top - 8,
                                         left + width + 12, top + height * 3 + 8));
}   // drawPanel

// ----------------------------------------------------------------------------
/** The line being said, small, over the top of the race: the speaker in the
 *  panel's own orange, the words in white, both with the dark edge the story uses
 *  so they read over a bright track. This is called inside the font batch, the
 *  same one the timer and the kart list are drawn in: text drawn outside it never
 *  reached the screen. */
void RaceVoices::draw()
{
    if (m_text_time <= 0.0f || m_text.empty()) return;

    gui::ScalableFont *font = GUIEngine::getFont();
    if (font == NULL)
    {
        Log::warn("TahaKart", "race talk: no font to draw the line with");
        return;
    }
    static bool s_drew = false;
    if (!s_drew)
    {
        s_drew = true;
        Log::info("TahaKart", "race talk: drawing the first line on screen");
    }

    const core::dimension2d<u32> size = irr_driver->getActualScreenSize();
    if (size.Width == 0 || size.Height == 0) return;

    const core::stringw speaker = StringUtils::utf8ToWide(m_speaker);
    const core::stringw text    = StringUtils::utf8ToWide(m_text);

    font->setBlackBorder(true);

    const int top     = (int)(size.Height * 0.13f);
    const int height  = (int)(size.Height * 0.05f);
    const int left    = (int)(size.Width  * 0.10f);
    const int width   = (int)(size.Width  * 0.80f);

    static bool s_said_dim = false;
    if (!s_said_dim)
    {
        s_said_dim = true;
        const core::dimension2d<u32> dim = font->getDimension(text.c_str());
        Log::info("TahaKart", "race talk: screen %dx%d, text %dx%d, at %d,%d",
                  (int)size.Width, (int)size.Height,
                  (int)dim.Width, (int)dim.Height, left, top);
    }

    // A little larger than the race HUD's own text: this is the line the boy is
    // meant to read, and the panel behind it is big enough to hold it.
    font->setScale(1.2f);

    if (!speaker.empty())
    {
        font->draw(speaker,
                   core::rect<s32>(left, top, left + width, top + height),
                   video::SColor(255, 255, 190, 40), true, false, NULL);
    }
    font->draw(text,
               core::rect<s32>(left, top + height, left + width,
                               top + height * 3),
               video::SColor(255, 255, 255, 255), true, false, NULL);

    font->setScale(1.0f);
    font->setBlackBorder(false);
}   // draw
