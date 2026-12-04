#include "Presets.h"

using juce::String;

namespace Presets
{
const char* const kCategoryNames[8] = { "Leads", "Basses", "Pads", "Keys", "Plucks", "Arps & Seq", "FX & Textures", "Strings & Brass" };
const int kCategoryStart[9] = { 0, 20, 40, 60, 75, 90, 102, 114, 127 };

namespace
{
const char* kLeads[]   = { "Welcome", "Razor Lead", "Solar Flare", "Neon Rider", "Cyber Scream", "Glass Hero", "Hyper Saw",
                           "Velvet Lead", "Sunset Solo", "Pulse Prophet", "Zero Gravity Lead", "Laser Whistle", "Starlit Runner",
                           "Crystal Cry", "Mono Machine", "Nova Lead", "Blaze", "Skyline", "Phoenix Rise", "Echo Chaser" };
const char* kBasses[]  = { "Sub Cannon", "Deep Rumble", "Acid Reflex", "Rubber Band", "Iron Fist Bass", "Wobble Core", "Analog Thump",
                           "Tar Pit", "Funky Frog", "Growler", "Subterranean", "Moog Cousin", "Dirty Dozen", "Thunder Pulse",
                           "Concrete", "Bass Bomb", "Low Rider", "Black Hole Bass", "Pocket Bass", "Reso Stomper" };
const char* kPads[]    = { "Aurora", "Velvet Fog", "Glass Cathedral", "Slow Tide", "Moonlit Haze", "Silk Road", "Ethereal Choir",
                           "Warm Blanket", "Frozen Lake", "Dream Drift", "Cosmic Dust", "Midnight Sky", "Orbit Pad", "Soft Horizon",
                           "Nebula", "Lush Valley", "Amber Light", "Whisper Pad", "Deep Space Pad", "Tidal Bloom" };
const char* kKeys[]    = { "Electric Dream Keys", "Warm Tines", "Clav Attack", "Vintage Organ", "Church Organ", "Soft Piano Pad",
                           "Wurly Ghost", "Bell Keys", "Glass Marimba", "Dusty Rhodes", "Jazz Chord", "Pop Keys", "Tine Machine",
                           "Gospel Drawbar", "Music Box" };
const char* kPlucks[]  = { "Pluck Me", "Harp Spark", "Crystal Pluck", "Kalimba Moon", "Staccato Saw", "Dry Pizz", "Guitar Sim",
                           "Sitar Dream", "Koto Rain", "Bubble Pop", "Rubber Pluck", "Tick Tock", "Water Drop", "Short Stab",
                           "Marimba Bounce" };
const char* kArps[]    = { "Arp Galaxy", "Trance Gate", "Step Runner", "Pulse Chain", "Sequence Rain", "Digital Waterfall",
                           "Retro Arp", "Cascade", "Spiral Arp", "Hypno Arp", "Chime Arp", "Robot Dance" };
const char* kFx[]      = { "Alien Breath", "Wind Tunnel", "Sci-Fi Sweep", "Engine Room", "Ghost Whisper", "Rising Storm",
                           "Radio Static", "Cave Drip", "Digital Rain", "Laser Gun", "Noise Riser", "Dark Matter" };
const char* kStrings[] = { "Analog Strings", "Super Strings", "Brass Section", "Soft Horn", "Fanfare", "Synth Brass",
                           "String Ensemble", "Cello Warmth", "Hybrid Brass", "Orchestra Hit", "Epic Swell", "Violin Lead",
                           "Mellow Horn" };

struct PB
{
    std::map<String, float> v;
    juce::Random rng;
    explicit PB (int seed) : rng ((juce::int64) seed * 7919 + 13) {}

    float rnd (float a, float b) { return a + rng.nextFloat() * (b - a); }
    void set (const String& id, float x) { v[id] = x; }

    void osc (int k, int wave, float semi, float det, float vco)
    {
        const String s = "o" + String (k);
        set (s + "wave", (float) wave); set (s + "semi", semi); set (s + "det", det); set (s + "vco", vco);
    }
    void amp (float a, float d, float s, float r) { set ("attack", a); set ("decay", d); set ("sustain", s); set ("release", r); }
    void filt (int type, float cut, float res, float keytrk, float fvel, float apmode)
    {
        set ("ftype", (float) type); set ("cutoff", cut); set ("reso", res);
        set ("keytrk", keytrk); set ("fvel", fvel); set ("fapmode", apmode); set ("route", 1.f);
    }
    void env (int j, float a, float d, float s, float r, float level, float pan, float cutoff, float speed = 1.f)
    {
        const String e = "e" + String (j);
        set (e + "a", a); set (e + "d", d); set (e + "s", s); set (e + "r", r);
        set (e + "level", level); set (e + "pan", pan); set (e + "cutoff", cutoff); set (e + "speed", speed);
    }
    // sync: 0 free,1 1/2,2 1/4,3 1/8,4 1/16,5 1/8d,6 1/4d,7 1/8t ; dtype: 0 stereo,1 mono,2 ping-pong
    void fx (bool rev, float wet, float room, int rtype, bool del, int sync, float fb, int dtype)
    {
        set ("revon", rev ? 1.f : 0.f); set ("revwet", wet); set ("revroom", room); set ("revtype", (float) rtype);
        set ("delon", del ? 1.f : 0.f); set ("delsync", (float) sync); set ("delfb", fb); set ("deltype", (float) dtype);
    }
};

void leads (PB& b, int i)
{
    static const int w1[5] = { 2, 6, 3, 5, 4 };
    b.osc (1, w1[i % 5], 0.f, 0.f, .8f);
    b.osc (2, (i % 3 == 1) ? 3 : 2, (i % 4 == 2) ? 12.f : 0.f, b.rnd (5.f, 16.f), .65f);
    b.osc (3, (i % 2) ? 0 : 2, -12.f, b.rnd (-9.f, -3.f), .35f);
    b.filt (0, b.rnd (2200.f, 8500.f), b.rnd (.08f, .42f), .45f, .3f, b.rnd (.15f, .5f));
    b.amp (.004f, b.rnd (.15f, .5f), b.rnd (.6f, .9f), b.rnd (.15f, .4f));
    b.set ("glideon", (i % 3 != 0) ? 1.f : 0.f); b.set ("glidetime", b.rnd (30.f, 140.f));
    b.set ("depth", b.rnd (.05f, .3f)); b.set ("voices", 6.f);
    b.fx (true, .2f, .5f, 0, true, 2, .3f, 2);
}

void basses (PB& b, int i)
{
    b.osc (1, (i % 2) ? 3 : 2, 0.f, 0.f, .8f);
    b.osc (2, 2, 0.f, b.rnd (4.f, 12.f), .5f);
    b.osc (3, 0, -12.f, 0.f, .7f);
    b.filt (0, b.rnd (300.f, 1100.f), b.rnd (.2f, .6f), .35f, .25f, 0.f);
    b.amp (.002f, .35f, .8f, .12f);
    b.env (1, .001f, b.rnd (.12f, .4f), 0.f, .15f, 0.f, 0.f, b.rnd (.35f, .7f));
    b.set ("glideon", (i % 3 == 0) ? 1.f : 0.f); b.set ("glidetime", 70.f);
    b.set ("voices", 4.f);
    b.fx (false, .1f, .3f, 1, (i % 5 == 0), 3, .25f, 0);
}

void pads (PB& b, int i)
{
    b.osc (1, (i % 3 == 0) ? 6 : 2, 0.f, -b.rnd (6.f, 14.f), .75f);
    b.osc (2, 2, 0.f, b.rnd (6.f, 14.f), .75f);
    b.osc (3, (i % 2) ? 3 : 1, 12.f, 0.f, .25f);
    b.filt (1, b.rnd (1400.f, 4500.f), b.rnd (.1f, .3f), .4f, .1f, 0.f);
    b.amp (b.rnd (.5f, 1.8f), 1.f, .85f, b.rnd (1.5f, 3.5f));
    b.env (1, b.rnd (2.f, 4.f), 2.f, .6f, 2.f, 0.f, 0.f, b.rnd (.15f, .35f), .6f);
    b.env (2, 1.f, 1.f, .5f, 1.f, 0.f, b.rnd (.2f, .45f), 0.f, .5f);
    b.set ("depth", b.rnd (.05f, .2f)); b.set ("voices", 14.f);
    b.fx (true, .5f, .8f, (i % 2) ? 4 : 0, true, 6, .35f, 2);
}

void keys (PB& b, int i, const String& name)
{
    if (name.contains ("Organ") || name.contains ("Drawbar"))
    {
        b.osc (1, 0, 0.f, 0.f, .8f); b.osc (2, 0, 12.f, 0.f, .6f); b.osc (3, 0, 19.f, 0.f, .35f);
        b.filt (1, 7000.f, .1f, .2f, 0.f, 0.f);
        b.amp (.005f, .01f, 1.f, .08f);
        b.set ("depth", .15f);
    }
    else
    {
        b.osc (1, (i % 2) ? 0 : 1, 0.f, 0.f, .8f);
        b.osc (2, 1, 12.f, 0.f, .35f);
        b.osc (3, 3, 0.f, 6.f, .15f);
        b.filt (1, b.rnd (2500.f, 6500.f), .15f, .5f, .4f, .2f);
        b.amp (.004f, b.rnd (.8f, 1.6f), b.rnd (.15f, .35f), .4f);
    }
    b.set ("voices", 12.f);
    b.fx (true, .22f, .5f, 1, false, 2, .3f, 0);
}

void plucks (PB& b, int i)
{
    b.osc (1, (i % 3 == 0) ? 4 : ((i % 3 == 1) ? 2 : 1), 0.f, 0.f, .8f);
    b.osc (2, 3, (i % 2) ? 12.f : 0.f, b.rnd (3.f, 9.f), .4f);
    b.osc (3, 0, 0.f, 0.f, 0.f);
    b.filt (0, b.rnd (500.f, 1800.f), b.rnd (.15f, .45f), .5f, .3f, 0.f);
    b.env (1, .001f, b.rnd (.1f, .3f), 0.f, .2f, 0.f, 0.f, b.rnd (.45f, .8f));
    b.amp (.001f, b.rnd (.25f, .6f), 0.f, b.rnd (.15f, .4f));
    b.set ("voices", 12.f);
    b.fx (true, .25f, .5f, 2, true, (i % 2) ? 5 : 3, .35f, 2);
}

void arps (PB& b, int i)
{
    b.set ("arp", 1.f); b.set ("stp", (i % 2) ? 1.f : 0.f);
    b.osc (1, (i % 2) ? 3 : 2, 0.f, 0.f, .8f);
    b.osc (2, 2, 0.f, b.rnd (4.f, 10.f), .5f);
    b.osc (3, 0, -12.f, 0.f, .4f);
    b.filt (0, b.rnd (1500.f, 4500.f), .3f, .5f, .3f, 0.f);
    b.env (1, .001f, .18f, .1f, .2f, 0.f, 0.f, .4f);
    b.amp (.002f, .25f, .3f, .2f);
    b.set ("voices", 8.f);
    b.fx (true, .3f, .6f, 2, true, 3, .45f, 2);
}

void fxs (PB& b, int i)
{
    static const int wv[3] = { 2, 3, 6 };
    static const float sm[4] = { 7.f, -5.f, 12.f, 5.f };
    b.osc (1, 7, 0.f, 0.f, .6f);
    b.osc (2, wv[i % 3], sm[i % 4], b.rnd (-30.f, 30.f), .5f);
    b.osc (3, 0, -12.f, 0.f, .3f);
    b.filt (4, b.rnd (600.f, 3500.f), b.rnd (.55f, .9f), .3f, 0.f, 0.f);
    b.env (1, b.rnd (2.f, 5.f), b.rnd (2.f, 5.f), .4f, 3.f, 0.f, 0.f, b.rnd (.3f, .7f));
    b.env (2, 1.f, 2.f, .5f, 2.f, 0.f, b.rnd (-.8f, .8f), 0.f);
    b.amp (b.rnd (.8f, 2.5f), 2.f, .8f, b.rnd (2.f, 5.f));
    b.set ("depth", .4f); b.set ("voices", 8.f);
    b.fx (true, .6f, .9f, 4, true, 5, .55f, 2);
}

void strings (PB& b, int i, const String& name)
{
    const bool brass = name.contains ("Brass") || name.contains ("Horn") || name.contains ("Fanfare") || name.contains ("Hit");
    if (brass)
    {
        b.osc (1, 2, 0.f, 0.f, .8f); b.osc (2, 2, 0.f, b.rnd (4.f, 9.f), .7f); b.osc (3, 3, -12.f, 0.f, .3f);
        b.filt (0, 900.f, .15f, .5f, .4f, 0.f);
        b.env (1, .09f, .3f, .6f, .3f, 0.f, 0.f, .45f);
        b.amp (.07f, .2f, .85f, .18f);
        b.set ("voices", 10.f);
        if (name == "Orchestra Hit") b.amp (.002f, .4f, 0.f, .3f);
        b.fx (true, .2f, .6f, 0, false, 2, .3f, 0);
    }
    else
    {
        b.osc (1, 6, 0.f, 0.f, .55f); b.osc (2, 2, 0.f, b.rnd (6.f, 12.f), .5f); b.osc (3, 2, 0.f, -b.rnd (6.f, 12.f), .4f);
        b.filt (1, 3800.f, .1f, .5f, .2f, 0.f);
        b.amp (name.contains ("Swell") ? 1.6f : .4f, .5f, .85f, .7f);
        b.set ("depth", .25f); b.set ("voices", 14.f);
        b.fx (true, .35f, .7f, 0, false, 2, .3f, 0);
    }
    (void) i;
}
} // namespace

std::vector<Preset> makeFactoryBank (const std::map<String, float>& defaults)
{
    std::vector<Preset> bank;
    auto add = [&] (const char* name, PB& pb)
    {
        Preset p; p.name = name; p.values = defaults;
        for (auto& kv : pb.v) p.values[kv.first] = kv.second;
        bank.push_back (std::move (p));
    };

    int idx = 0;
    for (int i = 0; i < 20; ++i, ++idx) { PB b (idx); leads  (b, i);                    add (kLeads[i],   b); }
    for (int i = 0; i < 20; ++i, ++idx) { PB b (idx); basses (b, i);                    add (kBasses[i],  b); }
    for (int i = 0; i < 20; ++i, ++idx) { PB b (idx); pads   (b, i);                    add (kPads[i],    b); }
    for (int i = 0; i < 15; ++i, ++idx) { PB b (idx); keys   (b, i, kKeys[i]);          add (kKeys[i],    b); }
    for (int i = 0; i < 15; ++i, ++idx) { PB b (idx); plucks (b, i);                    add (kPlucks[i],  b); }
    for (int i = 0; i < 12; ++i, ++idx) { PB b (idx); arps   (b, i);                    add (kArps[i],    b); }
    for (int i = 0; i < 12; ++i, ++idx) { PB b (idx); fxs    (b, i);                    add (kFx[i],      b); }
    for (int i = 0; i < 13; ++i, ++idx) { PB b (idx); strings(b, i, kStrings[i]);       add (kStrings[i], b); }

    jassert ((int) bank.size() == kNumPresets);
    return bank;
}
} // namespace Presets
