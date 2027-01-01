//
//  race_voices.hpp
//  Taha Kart
//
//  The short lines said while the race is running, on top of the race and without
//  stopping it: one voice and one small line of text at a time, and never a line
//  closer than four seconds to the one before it. The words live in
//  data/race_voices/voices.tsv, one row per line: file, speaker, moment, text.
//

#ifndef HEADER_RACE_VOICES_HPP
#define HEADER_RACE_VOICES_HPP

#include <deque>
#include <map>
#include <set>
#include <string>
#include <vector>

class SFXBase;
class SFXBuffer;

class RaceVoices
{
private:
    /** One spoken line: its voice file, who says it and the words on screen. */
    struct Line
    {
        std::string m_file;
        std::string m_speaker;
        std::string m_text;
    };

    typedef std::map<std::string, std::vector<Line> > MomentMap;

    static RaceVoices *m_singleton;

    MomentMap             m_moments;   // moment in the race -> its lines
    std::map<std::string, SFXBuffer*>
                          m_buffers;   // voice file -> the buffer, loaded once
    std::deque<Line>      m_queue;     // what is waiting to be said, in order
    std::set<std::string> m_said;      // moments already used in this race
    SFXBase              *m_voice;
    std::string           m_text;
    std::string           m_speaker;
    float                 m_text_time; // how long the words stay on the screen
    float                 m_gap;       // time left before the next line may start
    bool                  m_loaded;

    RaceVoices();
    ~RaceVoices();

    void load();
    void playNext();

public:
    static RaceVoices *get();
    static void        destroy();

    /** A new race: nothing said yet, nothing left on the screen. */
    void reset();

    /** Called every frame: ends the line that is over and starts the next one. */
    void update(float dt);

    /** The moment happened: its lines join the queue, once per race. */
    void say(const std::string &moment);

    /** The words of the line being said, over the race. */
    void draw();

    /** The dark panel the line is written on: call before the font batch. */
    void drawPanel();
};   // class RaceVoices

#endif
