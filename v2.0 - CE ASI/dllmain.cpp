// Project Thunder CE by ItsClonkAndre (ported for Complete Edition)
// Version 2.0 - C++ ASI, Complete Edition compatible

#include <cstdint>
#include <windows.h>
#include <string>
#include <vector>
#include <fstream>
#include <filesystem>
#include <cmath>
#include <ctime>

// iv-sdk headers
#include "IVSDK.h"
#include "Scripting/Scripting.h"

using namespace Scripting;

// BASS is included via IVSDK when IVSDK_USE_BASS is defined in CMakeLists
#include "bass.h"

#include "Random.h"

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// ============================================================
//  Simple types
// ============================================================
typedef int   Ped;
typedef int   Cam;
typedef int   Player;
typedef unsigned int uint;

// ============================================================
//  3D vector helper
// ============================================================
struct Vec3 {
    float x, y, z;
    Vec3() : x(0), y(0), z(0) {}
    Vec3(float x, float y, float z) : x(x), y(y), z(z) {}
    Vec3 operator+(const Vec3& v) const { return Vec3(x+v.x, y+v.y, z+v.z); }
    Vec3 operator-(const Vec3& v) const { return Vec3(x-v.x, y-v.y, z-v.z); }
    static Vec3 Up() { return Vec3(0, 0, 1); }
    static Vec3 Add(Vec3 a, Vec3 b) { return a + b; }
    static Vec3 Multiply(Vec3 v, float m) { return Vec3(v.x*m, v.y*m, v.z*m); }
};

// ============================================================
//  Lightning bolt point
// ============================================================
struct LightningBoltPoint {
    Vec3  Position;
    float Radius;
    float LightRadius;
    LightningBoltPoint(Vec3 pos, float radius, float lightRadius)
        : Position(pos), Radius(radius), LightRadius(lightRadius) {}
};

// ============================================================
//  Audio helpers
// ============================================================
enum class AudioPlayMode { Unknown, Play, Pause, Stop };

struct AudioStream {
    HSTREAM Handle = 0;
    HFX EchoFX = 0, CompFX = 0;

    AudioStream() = default;
    explicit AudioStream(HSTREAM h) : Handle(h) {}

    void AddEcho(int pri, float wetDry, float feedback, float lDelay, float rDelay, bool pan) {
        if (!Handle || EchoFX) return;
        EchoFX = BASS_ChannelSetFX(Handle, BASS_FX_DX8_ECHO, pri);
        if (EchoFX) {
            BASS_DX8_ECHO p{};
            p.fWetDryMix   = wetDry;
            p.fFeedback    = feedback;
            p.fLeftDelay   = lDelay;
            p.fRightDelay  = rDelay;
            p.lPanDelay    = pan;
            BASS_FXSetParameters(EchoFX, &p);
        }
    }
    void RemoveEcho() {
        if (Handle && EchoFX && BASS_ChannelRemoveFX(Handle, EchoFX)) EchoFX = 0;
    }
    void AddCompressor(int pri, float gain, float attack, float release, float threshold, float ratio, float predelay) {
        if (!Handle || CompFX) return;
        CompFX = BASS_ChannelSetFX(Handle, BASS_FX_DX8_COMPRESSOR, pri);
        if (CompFX) {
            BASS_DX8_COMPRESSOR p{};
            p.fGain      = gain;
            p.fAttack    = attack;
            p.fRelease   = release;
            p.fThreshold = threshold;
            p.fRatio     = ratio;
            p.fPredelay  = predelay;
            BASS_FXSetParameters(CompFX, &p);
        }
    }
    void RemoveCompressor() {
        if (Handle && CompFX && BASS_ChannelRemoveFX(Handle, CompFX)) CompFX = 0;
    }
};

// ============================================================
//  Global state
// ============================================================
static std::vector<LightningBoltPoint> g_boltPoints;
static std::vector<AudioStream>        g_streams;
static Random                          g_rnd(static_cast<uint32_t>(time(nullptr) * 1000));

static Ped    g_playerPed;
static Vec3   g_playerPos;
static Cam    g_mainCam;
static float  g_sfxVolume;

// ---- Settings (loaded from INI) ----
static bool  s_needsInView        = false;
static int   s_chance             = 4;
static int   s_multiplier         = 30;
static bool  s_enable3D           = true;
static bool  s_playInCutscenes    = true;
static bool  s_enableEcho         = true;
static float s_echoWetDry         = 50;
static float s_echoFeedback       = 55;
static float s_echoLeft           = 430;
static float s_echoRight          = 430;
static bool  s_echoPan            = false;
static bool  s_enableComp         = true;
static float s_compGain           = -3;
static float s_compAttack         = 10;
static float s_compRelease        = 1000;
static float s_compThreshold      = -15;
static float s_compRatio          = 3;
static float s_compPredelay       = 0;
static int   s_heightMin          = 300;
static int   s_heightMax          = 550;
static bool  s_lowerInVehicle     = false;
static int   s_driveHeightMin     = 200;
static int   s_driveHeightMax     = 400;
static int   s_sizeMin            = 90;
static int   s_sizeMax            = 275;
static int   s_distMin            = 200;
static int   s_distMax            = 3000;
static bool  s_createExplosion    = true;
static int   s_expType            = 7;
static float s_expRadius          = 250;
static float s_expCamShake        = 1;
static int   s_boltFade           = 60;
static int   s_boltR = 218, s_boltG = 206, s_boltB = 233;
static bool  s_emitLight          = true;
static int   s_lightFade          = 2;
static int   s_lightIntensity     = 70;
static int   s_lightRadius        = 150;
static int   s_lightR = 130, s_lightG = 92, s_lightB = 153;

// ============================================================
//  Utility
// ============================================================
static inline uint RandInt(uint mn, uint mx) {
    uint v; GENERATE_RANDOM_INT_IN_RANGE(mn, mx, &v); return v;
}
static inline float RandFloat(float mn, float mx) {
    float v; GENERATE_RANDOM_FLOAT_IN_RANGE(mn, mx, &v); return v;
}
static inline Vec3 PosAround(Vec3 pos, float dist) {
    Vec3 r;
    r.x = (float)(g_rnd.NextDouble() - 0.5) * dist;
    r.y = (float)(g_rnd.NextDouble() - 0.5) * dist;
    r.z = 0;
    return pos + r;
}
static inline Vec3 HeadingToDir(float heading) {
    float h = heading * ((float)M_PI / 180.f);
    return Vec3(-(float)sin(h), (float)cos(h), 0);
}
static inline Vec3 ToLeftHanded(Vec3 v) { return Vec3(v.y, v.z, v.x); }

static inline bool IsInCar()      { return IS_CHAR_IN_ANY_CAR(g_playerPed); }
static inline bool IsVisible(Vec3 pos, float r = 1) { return CAM_IS_SPHERE_VISIBLE(g_mainCam, pos.x, pos.y, pos.z, r); }
static inline float GroundZ(Vec3 pos) { float z; GET_GROUND_Z_FOR_3D_COORD(pos.x, pos.y, pos.z, &z); return z; }

// ============================================================
//  BASS helpers
// ============================================================
static inline void SetVolume(HSTREAM h, float vol)       { if (h) BASS_ChannelSetAttribute(h, BASS_ATTRIB_VOL, vol / 100.f); }
static inline void SetPos3D(HSTREAM h, Vec3 p)           { if (h) { BASS_3DVECTOR v(p.x,p.y,p.z); BASS_ChannelSet3DPosition(h,&v,nullptr,nullptr); BASS_Apply3D(); } }
static inline AudioPlayMode StreamMode(HSTREAM h) {
    switch (BASS_ChannelIsActive(h)) {
        case BASS_ACTIVE_PLAYING: return AudioPlayMode::Play;
        case BASS_ACTIVE_PAUSED:  return AudioPlayMode::Pause;
        case BASS_ACTIVE_STOPPED: return AudioPlayMode::Stop;
        default:                  return AudioPlayMode::Unknown;
    }
}
static inline void FadeOut(HSTREAM h, int ms = 1000) { if (h && !BASS_ChannelIsSliding(h, BASS_ATTRIB_VOL)) BASS_ChannelSlideAttribute(h, BASS_ATTRIB_VOL, 0, ms); }
static inline void FadeIn(HSTREAM h, float vol, int ms = 1000) { if (h && !BASS_ChannelIsSliding(h, BASS_ATTRIB_VOL)) { BASS_ChannelPlay(h, false); BASS_ChannelSlideAttribute(h, BASS_ATTRIB_VOL, vol/100.f, ms); } }

static int CountFiles(const std::string& path) {
    try {
        auto it = std::filesystem::directory_iterator(path);
        return (int)std::count_if(begin(it), end(it), [](auto& e){ return e.is_regular_file(); });
    } catch (...) { return 0; }
}

static AudioStream PlayThunder(Vec3 pos) {
    std::string dir = ".\\ProjectThunder";
    int count = CountFiles(dir);
    if (count == 0) return AudioStream{};

    uint n = RandInt(1, (uint)count + 1);
    std::string path = dir + "\\" + std::to_string(n) + ".mp3";

    DWORD flags = BASS_STREAM_PRESCAN | BASS_STREAM_AUTOFREE;
    if (s_enable3D) flags |= BASS_SAMPLE_MONO | BASS_SAMPLE_3D;
    HSTREAM h = BASS_StreamCreateFile(false, path.c_str(), 0, 0, flags);

    AudioStream s(h);
    if (h) {
        if (s_enableEcho) s.AddEcho(2, s_echoWetDry, s_echoFeedback, s_echoLeft, s_echoRight, s_echoPan);
        SetVolume(h, g_sfxVolume);
        if (s_enable3D) SetPos3D(h, pos);
        BASS_ChannelPlay(h, false);
    }
    return s;
}

// ============================================================
//  Summon Thunderbolt
// ============================================================
static void SummonThunderbolt(bool playSound = true) {
    g_boltPoints.clear();

    uint maxPts = RandInt((uint)s_sizeMin, (uint)s_sizeMax);
    Vec3 target = PosAround(g_playerPos, RandFloat((float)s_distMin, (float)s_distMax));

    if (s_needsInView && !IsVisible(target)) return;

    Vec3 trunkPos;
    for (uint i = 0; i < maxPts; i++) {
        if (i == 0) {
            // Starting point (top of bolt)
            Vec3 p;
            p.x = target.x;
            p.y = target.y;
            p.z = RandFloat(
                (float)(s_lowerInVehicle && IsInCar() ? s_driveHeightMin : s_heightMin),
                (float)(s_lowerInVehicle && IsInCar() ? s_driveHeightMax : s_heightMax));
            g_boltPoints.emplace_back(p, RandFloat(1500, 1900), (float)s_lightRadius);
            trunkPos = p;
        } else {
            // Step down the bolt
            Vec3 p;
            p.x = trunkPos.x;
            p.y = trunkPos.y;
            p.z = trunkPos.z - RandFloat(1, 2);
            p = PosAround(p, RandFloat(1, 5));
            float r = (i >= maxPts - 15) ? 740.f : 800.f;
            g_boltPoints.emplace_back(p, r, (float)s_lightRadius);
            trunkPos = p;

            // Branch (5% chance per segment)
            if (RandFloat(0, 100) < 5.f) {
                int   branchLen = (int)RandInt(5, 20);
                Vec3  bp = p;
                float dx = RandFloat(-2.f, 2.f);
                float dy = RandFloat(-2.f, 2.f);
                for (int b = 0; b < branchLen; b++) {
                    bp.x += dx + RandFloat(-1.f, 1.f);
                    bp.y += dy + RandFloat(-1.f, 1.f);
                    bp.z -= RandFloat(1.f, 2.f);
                    g_boltPoints.emplace_back(bp, r * 0.5f, (float)s_lightRadius * 0.5f);
                }
            }
        }
    }

    // Sound
    if (playSound && !g_boltPoints.empty()) {
        bool ok = s_playInCutscenes || HAS_CUTSCENE_FINISHED();
        if (ok) {
            Vec3 mid = g_boltPoints[g_boltPoints.size() / 2].Position;
            AudioStream s = PlayThunder(ToLeftHanded(mid));
            if (s.Handle) g_streams.push_back(s);
        }
    }

    // Explosion if bolt reaches ground
    if (s_createExplosion && !g_boltPoints.empty()) {
        LightningBoltPoint& last = g_boltPoints.back();
        float gz = GroundZ(last.Position);
        if (last.Position.z <= gz) {
            // Walk back to find first above-ground point
            for (int i = (int)g_boltPoints.size() - 1; i >= 0; i--) {
                if (g_boltPoints[i].Position.z >= GroundZ(g_boltPoints[i].Position)) {
                    ADD_EXPLOSION(g_boltPoints[i].Position.x, g_boltPoints[i].Position.y, g_boltPoints[i].Position.z,
                                  s_expType, s_expRadius, true, false, s_expCamShake);
                    break;
                }
            }
        }
    }
}

// ============================================================
//  INI loader helper
// ============================================================
static int IniInt(const char* file, const char* sec, const char* key, int def) {
    return GetPrivateProfileIntA(sec, key, def, file);
}
static float IniFloat(const char* file, const char* sec, const char* key, float def) {
    char buf[64]; buf[0] = 0;
    GetPrivateProfileStringA(sec, key, "", buf, sizeof(buf), file);
    if (buf[0]) { try { return (float)std::stod(buf); } catch (...) {} }
    return def;
}

// ============================================================
//  Script callbacks
// ============================================================
void scriptLoad() {
    BASS_Init(-1, 44100, BASS_DEVICE_3D, 0, nullptr);

    // Build INI path next to GTAIV.exe
    char exe[MAX_PATH] = {};
    GetModuleFileNameA(nullptr, exe, MAX_PATH);
    std::string ini = std::string(exe).substr(0, std::string(exe).find_last_of("\\/")) + "\\ProjectThunder.ini";
    const char* f = ini.c_str();

    s_needsInView      = IniInt(f,"General","NeedsToBeInPlayersView",0) == 1;
    s_chance           = IniInt(f,"General","ChanceOfAThunderBoltToHappen",4);
    s_multiplier       = IniInt(f,"Sound","Multiplier",30);
    s_enable3D         = IniInt(f,"Sound","Enable3D",1) == 1;
    s_playInCutscenes  = IniInt(f,"Sound","PlayInCutscenes",1) == 1;
    s_enableEcho       = IniInt(f,"Echo","Enable",1) == 1;
    s_echoWetDry       = IniFloat(f,"Echo","WetDryMix",50);
    s_echoFeedback     = IniFloat(f,"Echo","Feedback",55);
    s_echoLeft         = IniFloat(f,"Echo","LeftDelay",430);
    s_echoRight        = IniFloat(f,"Echo","RightDelay",430);
    s_echoPan          = IniInt(f,"Echo","PanDelay",0) == 1;
    s_enableComp       = IniInt(f,"Compressor","Enable",1) == 1;
    s_compGain         = IniFloat(f,"Compressor","Gain",-3);
    s_compAttack       = IniFloat(f,"Compressor","Attack",10);
    s_compRelease      = IniFloat(f,"Compressor","Release",1000);
    s_compThreshold    = IniFloat(f,"Compressor","Threshold",-15);
    s_compRatio        = IniFloat(f,"Compressor","Ratio",3);
    s_compPredelay     = IniFloat(f,"Compressor","Predelay",0);
    s_heightMin        = IniInt(f,"Height","Min",300);
    s_heightMax        = IniInt(f,"Height","Max",550);
    s_lowerInVehicle   = IniInt(f,"Height","ShouldBeLowerIfDrivingAVehicle",0) == 1;
    s_driveHeightMin   = IniInt(f,"Height","DrivingMin",200);
    s_driveHeightMax   = IniInt(f,"Height","DrivingMax",400);
    s_sizeMin          = IniInt(f,"Size","Min",90);
    s_sizeMax          = IniInt(f,"Size","Max",275);
    s_distMin          = IniInt(f,"Distance","Min",200);
    s_distMax          = IniInt(f,"Distance","Max",3000);
    s_createExplosion  = IniInt(f,"Explosion","CreateExplosionIfThunderBoltHitsGround",1) == 1;
    s_expType          = IniInt(f,"Explosion","Type",7);
    s_expRadius        = IniFloat(f,"Explosion","Radius",250);
    s_expCamShake      = IniFloat(f,"Explosion","CamShake",1);
    s_boltFade         = IniInt(f,"Thunderbolt","FadeOutSpeed",60);
    s_boltR            = IniInt(f,"Thunderbolt","Red",218);
    s_boltG            = IniInt(f,"Thunderbolt","Green",206);
    s_boltB            = IniInt(f,"Thunderbolt","Blue",233);
    s_emitLight        = IniInt(f,"Light","ShouldThunderBoltEmitLight",1) == 1;
    s_lightFade        = IniInt(f,"Light","FadeOutSpeed",2);
    s_lightIntensity   = IniInt(f,"Light","Intensity",70);
    s_lightRadius      = IniInt(f,"Light","Radius",150);
    s_lightR           = IniInt(f,"Light","Red",130);
    s_lightG           = IniInt(f,"Light","Green",92);
    s_lightB           = IniInt(f,"Light","Blue",153);
}

void scriptUnload() {
    BASS_Free();
}

void scriptTick() {
    // --- Gather world info ---
    Player player = CONVERT_INT_TO_PLAYERINDEX(GET_PLAYER_ID());
    GET_PLAYER_CHAR(player, &g_playerPed);

    float pX, pY, pZ;
    GET_CHAR_COORDINATES(g_playerPed, &pX, &pY, &pZ);
    g_playerPos = Vec3(pX, pY, pZ);

    GET_ROOT_CAM(&g_mainCam);

    float cX, cY, cZ, rX, rY, rZ;
    GET_CAM_POS(g_mainCam, &cX, &cY, &cZ);
    GET_CAM_ROT(g_mainCam, &rX, &rY, &rZ);
    Vec3 camPos(cX, cY, cZ);
    Vec3 camRot(rX, rY, rZ);

    // SFX volume: read from game setting (game stores 0-10 range, multiply for bass)
    g_sfxVolume = (float)(s_multiplier * 10);

    // --- 3D audio listener ---
    {
        Vec3 lp = ToLeftHanded(camPos);
        Vec3 lf = ToLeftHanded(HeadingToDir(camRot.z));
        Vec3 lu = Vec3::Up();
        BASS_3DVECTOR bp(lp.x,lp.y,lp.z), bf(lf.x,lf.y,lf.z), bu(lu.x,lu.y,lu.z);
        BASS_Set3DPosition(&bp, nullptr, &bf, &bu);
        BASS_Set3DFactors(0.3048f, IsInCar() ? 0.02f : 0.03f, 0.f);
    }

    // --- Compressor / pause-menu stream management ---
    if (IS_PAUSE_MENU_ACTIVE()) {
        for (auto& s : g_streams)
            if (s.Handle && StreamMode(s.Handle) == AudioPlayMode::Play)
                FadeOut(s.Handle, 250);
        BASS_Apply3D();
        return;
    }

    for (int i = (int)g_streams.size() - 1; i >= 0; i--) {
        AudioStream& s = g_streams[i];
        if (!s.Handle) { g_streams.erase(g_streams.begin() + i); continue; }
        if (s_enableComp) {
            if (IS_INTERIOR_SCENE()) s.AddCompressor(1,s_compGain,s_compAttack,s_compRelease,s_compThreshold,s_compRatio,s_compPredelay);
            else s.RemoveCompressor();
        }
        switch (StreamMode(s.Handle)) {
            case AudioPlayMode::Pause: FadeIn(s.Handle, g_sfxVolume, 250); break;
            case AudioPlayMode::Stop:  g_streams.erase(g_streams.begin() + i); break;
            default: break;
        }
    }

    BASS_Apply3D();

    // --- Draw bolt points ---
    for (int i = (int)g_boltPoints.size() - 1; i >= 0; i--) {
        LightningBoltPoint& bp = g_boltPoints[i];
        DRAW_CORONA_2(bp.Position.x, bp.Position.y, bp.Position.z, bp.Radius, 0, 0, s_boltR, s_boltG, s_boltB);
        if (s_emitLight)
            DRAW_LIGHT_WITH_RANGE_2(bp.Position.x, bp.Position.y, bp.Position.z, s_lightR, s_lightG, s_lightB, s_lightIntensity, bp.LightRadius);

        bp.Radius     -= s_boltFade;
        bp.LightRadius -= s_lightFade;
        if (bp.Radius <= 0)
            g_boltPoints.erase(g_boltPoints.begin() + i);
    }

    // --- Trigger random thunderbolt during lightning weather ---
    int weatherNow;
    GET_CURRENT_WEATHER(&weatherNow);
    // Weather ID 9 = WEATHER_LIGHTNING in GTA IV Complete Edition
    if (weatherNow == 9) {
        if (RandFloat(0, 1000) < s_chance)
            SummonThunderbolt();
    }
}