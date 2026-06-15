// Project Thunder by ItsClonkAndre
// Version 1.0

#define IVSDK_USE_BASS
#include <windows.h>
#include "IVSDK.h"
#include "Scripting/Scripting.h"
#include <string>

using namespace Scripting;

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

typedef int Ped;
typedef int Cam;
typedef int Player;
typedef int eWeather;
typedef unsigned int uint;

// SDKVector3 shim
struct SDKVector3 {
    float x, y, z;
    SDKVector3() : x(0), y(0), z(0) {}
    SDKVector3(float x, float y, float z) : x(x), y(y), z(z) {}
    
    SDKVector3 operator+(const SDKVector3& v) const { return SDKVector3(x+v.x, y+v.y, z+v.z); }
    SDKVector3 operator-(const SDKVector3& v) const { return SDKVector3(x-v.x, y-v.y, z-v.z); }
    static SDKVector3 Up() { return SDKVector3(0, 0, 1); }
    static SDKVector3 Add(SDKVector3 v1, SDKVector3 v2) { return v1 + v2; }
    static SDKVector3 Mulitply(SDKVector3 v, float m) { return SDKVector3(v.x*m, v.y*m, v.z*m); }
};

#include "Random.h"
#include "bass.h"
#include <filesystem>


#pragma region Classes
class LightningBoltPoint {

public:

#pragma region Variables
	SDKVector3 Position;
	float Radius;
	float LightRadius;
#pragma endregion

#pragma region Constructor
	LightningBoltPoint(SDKVector3 pos, float radius, float lightRadius)
	{
		Position = pos;
		Radius = radius;
		LightRadius = lightRadius;
	}
#pragma endregion

};
class AudioStream {

public:

#pragma region Variables
	HSTREAM Handle;
	HFX EchoEffectHandle, CompressorEffectHandle;
#pragma endregion

#pragma region Constructor
	AudioStream(HSTREAM handle)
	{
		Handle = handle;
		EchoEffectHandle = 0;
		CompressorEffectHandle = 0;
	}
	AudioStream()
	{
		Handle = 0;
		EchoEffectHandle = 0;
		CompressorEffectHandle = 0;
	}
#pragma endregion

	// - Echo Effect -
	void AddEchoEffect(int priority, float wetDryMix, float feedback, float leftDelay, float rightDelay, bool panDelay, bool expandLength = true, float expandBy = 8)
	{
		if (Handle == 0)
			return;
		if (EchoEffectHandle != 0)
			return;

		EchoEffectHandle = BASS_ChannelSetFX(Handle, BASS_FX_DX8_ECHO, priority);
		if (EchoEffectHandle != 0) {
			BASS_DX8_ECHO echoEffectOptions;
			echoEffectOptions.fWetDryMix = wetDryMix;
			echoEffectOptions.fFeedback = feedback;
			echoEffectOptions.fLeftDelay = leftDelay;
			echoEffectOptions.fRightDelay = rightDelay;
			echoEffectOptions.lPanDelay = panDelay;
			BASS_FXSetParameters(EchoEffectHandle, &echoEffectOptions);
			if (expandLength) BASS_ChannelSetAttribute(Handle, BASS_ATTRIB_TAIL, expandBy);
		}
	}
	void RemoveEchoEffect()
	{
		if (Handle == 0)
			return;
		if (EchoEffectHandle == 0)
			return;

		if (BASS_ChannelRemoveFX(Handle, EchoEffectHandle)) {
			EchoEffectHandle = 0;
		}
	}

	// - Compressor Effect -
	void AddCompressorEffect(int priority, float gain, float attack, float release, float threshold, float ratio, float predelay)
	{
		if (Handle == 0)
			return;
		if (CompressorEffectHandle != 0)
			return;

		CompressorEffectHandle = BASS_ChannelSetFX(Handle, BASS_FX_DX8_COMPRESSOR, priority);
		if (CompressorEffectHandle != 0) {
			BASS_DX8_COMPRESSOR compressorEffectOptions;
			compressorEffectOptions.fGain = gain;
			compressorEffectOptions.fAttack = attack;
			compressorEffectOptions.fRelease = release;
			compressorEffectOptions.fThreshold = threshold;
			compressorEffectOptions.fRatio = ratio;
			compressorEffectOptions.fPredelay = predelay;
			BASS_FXSetParameters(CompressorEffectHandle, &compressorEffectOptions);
		}
	}
	void RemoveCompressorEffect()
	{
		if (Handle == 0)
			return;
		if (CompressorEffectHandle == 0)
			return;

		if (BASS_ChannelRemoveFX(Handle, CompressorEffectHandle)) {
			CompressorEffectHandle = 0;
		}
	}

};
enum class AudioPlayMode {
	APM_Unknown,
	APM_Play,
	APM_Pause,
	APM_Stop
};
#pragma endregion

#pragma region Variables

// Variables
std::vector<LightningBoltPoint> m_lightningBoltPoints;
std::vector<AudioStream> m_audioStreams;
Random m_rnd = Random(time(nullptr) * 1000);

Ped m_playerPed;
SDKVector3 m_playerPosition;
Cam m_mainCam;
float m_SFXVolume;

#pragma region Settings
// General
bool m_needsToBeInPlayersView;
int m_chanceOfAThunderBoltToHappen;

// Sound
int m_multiplier;
bool m_enable3D;
bool m_playSoundInCutscenes;

// Echo
bool m_enableEcho;
float m_echoWetDryMix;
float m_echoFeedback;
float m_echoLeftDelay, m_echoRightDelay;
bool m_echoPanDelay;

// Compressor
bool m_enableCompressor;
float m_compGain;
float m_compAttack;
float m_compRelease;
float m_compThreshold;
float m_compRatio;
float m_compPredelay;

// Height
int m_heightMin, m_heightMax;
bool m_shouldBeLowerIfDrivingAVehicle;
int m_drivingHeightMin, m_drivingHeightMax;

// Size
int m_sizeMin, m_sizeMax;

// Distance
int m_distMin, m_distMax;

// Explosion
bool m_createExplosion;
int m_expType;
float m_expCamShake, m_expRadius;

// Thunderbolt
int m_boltFadeOutSpeed;
int m_boltColorR, m_boltColorG, m_boltColorB;

// Light
bool m_shouldEmitLight;
int m_lightFadeOutSpeed;
int m_lightIntensity, m_lightRadius;
int m_lightColorR, m_lightColorG, m_lightColorB;
#pragma endregion

#pragma endregion

#pragma region Bass

inline bool SetStreamVolume(HSTREAM stream, float volume)
{
	if (stream != 0) return BASS_ChannelSetAttribute(stream, BASS_ATTRIB_VOL, volume / 100.0f);
	return false;
}
inline HSTREAM LoadAudioFile(const void* file, bool createWith3D = false)
{
	HSTREAM handle = 0;

	if (createWith3D) {
		handle = BASS_StreamCreateFile(false, file, 0, 0, BASS_STREAM_PRESCAN | BASS_STREAM_AUTOFREE | BASS_SAMPLE_MONO | BASS_SAMPLE_3D);
	}
	else {
		handle = BASS_StreamCreateFile(false, file, 0, 0, BASS_STREAM_PRESCAN | BASS_STREAM_AUTOFREE);
	}

	return handle;
}

inline bool ChangeStreamPlayMode(HSTREAM stream, AudioPlayMode newState, BOOL restart = false)
{
	if (stream != 0) {
		switch (newState) {
			case AudioPlayMode::APM_Play:
				return BASS_ChannelPlay(stream, restart);
			case AudioPlayMode::APM_Pause:
				return BASS_ChannelPause(stream);
			case AudioPlayMode::APM_Stop:
				return BASS_ChannelStop(stream);
			default:
				return false;
		}
	}
	return false;
}
inline AudioPlayMode GetStreamPlayMode(HSTREAM stream)
{
	if (stream != 0) {
		switch (BASS_ChannelIsActive(stream)) {
			case BASS_ACTIVE_PLAYING:
				return AudioPlayMode::APM_Play;
			case BASS_ACTIVE_PAUSED:
				return AudioPlayMode::APM_Pause;
			case BASS_ACTIVE_STOPPED:
				return AudioPlayMode::APM_Stop;
			default:
				return AudioPlayMode::APM_Unknown;
		}
	}
	return AudioPlayMode::APM_Unknown;
}

inline bool FreeStream(HSTREAM stream)
{
	if (stream != 0) {
		BASS_ChannelStop(stream);
		return BASS_StreamFree(stream);
	}
	return false;
}

inline int GetBassErrorCode()
{
	return BASS_ErrorGetCode();
}

// 3D
inline bool SetListener3DPosition(SDKVector3 pos, SDKVector3 front, SDKVector3 top)
{
	BASS_3DVECTOR bassPosVec(pos.x, pos.y, pos.z);
	BASS_3DVECTOR bassDirFrontVec(front.x, front.y, front.z);
	BASS_3DVECTOR bassDirTopVec(top.x, top.y, top.z);
	return BASS_Set3DPosition(&bassPosVec, NULL, &bassDirFrontVec, &bassDirTopVec);
}
inline bool SetStream3DPosition(HSTREAM stream, SDKVector3 soundPos)
{
	bool result = false;
	if (stream != 0) {
		BASS_3DVECTOR bassSoundPosVec(soundPos.x, soundPos.y, soundPos.z);
		result = BASS_ChannelSet3DPosition(stream, &bassSoundPosVec, NULL, NULL);
		BASS_Apply3D();
	}
	return result;
}

// Fading
inline bool FadeStreamOut(HSTREAM stream, AudioPlayMode after, int fadingSpeed = 1000)
{
	if (stream == 0)
		return false;

	if (!BASS_ChannelIsSliding(stream, BASS_ATTRIB_VOL)) {
		BASS_ChannelSlideAttribute(stream, BASS_ATTRIB_VOL, 0, fadingSpeed);
		return true;
	}

	return false;
}
inline bool FadeStreamIn(HSTREAM stream, float fadeToVolumeLevel, int fadingSpeed = 1000)
{
	if (stream == 0)
		return false;

	if (!BASS_ChannelIsSliding(stream, BASS_ATTRIB_VOL)) {
		BASS_ChannelPlay(stream, false);
		BASS_ChannelSlideAttribute(stream, BASS_ATTRIB_VOL, fadeToVolumeLevel / 100.0f, fadingSpeed);
		return true;
	}

	return false;
}

#pragma endregion

#pragma region Functions

// Filesystem
inline int GetFileCount(std::string path)
{
	auto dirIter = std::filesystem::directory_iterator(path);
	return std::count_if(begin(dirIter), end(dirIter), [](auto& entry) { return entry.is_regular_file(); });
}
inline int GetDirectoryCount(std::string path)
{
	auto dirIter = std::filesystem::directory_iterator(path);
	return std::count_if(begin(dirIter), end(dirIter), [](auto& entry) { return entry.is_directory(); });
}
inline bool DoesFileExists(const std::string& name)
{
	std::ifstream f(name.c_str());
	return f.good();
}

// Random
inline uint GetRandomIntInRange(uint min, uint max)
{
	uint value;
	GENERATE_RANDOM_INT_IN_RANGE(min, max, &value);
	return value;
}
inline float GetRandomFloatInRange(float min, float max)
{
	float value;
	GENERATE_RANDOM_FLOAT_IN_RANGE(min, max, &value);
	return value;
}
inline SDKVector3 GetPositionAroundPosition(SDKVector3 pos, float distance)
{
	SDKVector3 rndVec;
	rndVec.x = (float)(m_rnd.NextDouble() - 0.5) * distance;
	rndVec.y = (float)(m_rnd.NextDouble() - 0.5) * distance;
	rndVec.z = 0;
	return pos + rndVec;
}

// Converters
inline SDKVector3 HeadingToDirection(float heading)
{
	float h = heading * (M_PI / 180);
	SDKVector3 dir;
	dir.x = (float)-sin(h);
	dir.y = (float)cos(h);
	dir.z = 0;
	return dir;
}
inline SDKVector3 ConvertToLeftHandedVector(SDKVector3 org)
{
	SDKVector3 result;
	result.x = org.y;
	result.y = org.z;
	result.z = org.x;
	return result;
}

// Other
inline bool IsPlayerInAnyCar()
{
	return IS_CHAR_IN_ANY_CAR(m_playerPed);
}
inline bool IsCoordVisible(SDKVector3 pos, float radius = 1)
{
	return CAM_IS_SPHERE_VISIBLE(m_mainCam, pos.x, pos.y, pos.z, radius);
}
inline float GetGroundZFor3DCoord(SDKVector3 pos)
{
	float value;
	GET_GROUND_Z_FOR_3D_COORD(pos.x, pos.y, pos.z, &value);
	return value;
}
inline float Get3DDistance(SDKVector3 pos, SDKVector3 pos2)
{
	SDKVector3 vector3_2 = pos2 - pos;
	float x2 = vector3_2.x;
	float y2 = vector3_2.y;
	float z2 = vector3_2.z;
	float num1 = y2;
	float num2 = num1 * num1;
	float num3 = x2;
	float num4 = num3 * num3;
	float num5 = num2 + num4;
	float num6 = z2;
	float num7 = num6 * num6;
	return sqrt(num5 + num7);
}
inline SDKVector3 GetPositionInFront(SDKVector3 pos, SDKVector3 dir, float multi = 2)
{
	return SDKVector3::Add(pos, SDKVector3::Mulitply(dir, multi));
}

#pragma endregion

#pragma region Methods
inline AudioStream PlayThunderSound(SDKVector3 pos)
{
	std::string path = ".\\ProjectThunder";
	int fileCount = GetFileCount(path);

	if (fileCount == 0)
		return 0;

	// Get random number for sound file
	uint rndNumber = GetRandomIntInRange(1, fileCount + 1);
	path += "\\";
	path += std::to_string(rndNumber);
	path += ".mp3";

	// Try to load audio file and set stuff
	AudioStream audioStream{ LoadAudioFile(path.c_str(), m_enable3D) };
	if (audioStream.Handle != 0) {

		// Set echo effect for handle
		if (m_enableEcho) audioStream.AddEchoEffect(2, m_echoWetDryMix, m_echoFeedback, m_echoLeftDelay, m_echoRightDelay, m_echoPanDelay);

		SetStreamVolume(audioStream.Handle, m_SFXVolume); // Sets the volume of the sound
		if (m_enable3D) SetStream3DPosition(audioStream.Handle, pos); // Set 3D position of sound
		ChangeStreamPlayMode(audioStream.Handle, AudioPlayMode::APM_Play); // Play audio file

	}
	return audioStream;
}
inline void SummonThunderbolt(bool playSound = true)
{
	m_lightningBoltPoints.clear();

	uint maxRandomPointCount = GetRandomIntInRange((uint)m_sizeMin, (uint)m_sizeMax);
	SDKVector3 playerAroundPos = GetPositionAroundPosition(m_playerPosition, GetRandomFloatInRange(m_distMin, m_distMax));

	if (m_needsToBeInPlayersView) {
		if (!IsCoordVisible(playerAroundPos))
			return;
	}

	// /summon lightning_bolt!
    SDKVector3 lastTrunkPos;
	for (uint i = 0; i < maxRandomPointCount; i++) {
		if (i == 0) { // Create thunderbolt starting point
			SDKVector3 pos;
			pos.x = playerAroundPos.x;
			pos.y = playerAroundPos.y;
			pos.z = GetRandomFloatInRange(m_shouldBeLowerIfDrivingAVehicle && IsPlayerInAnyCar() ? m_drivingHeightMin : m_heightMin, m_shouldBeLowerIfDrivingAVehicle && IsPlayerInAnyCar() ? m_drivingHeightMax : m_heightMax);
			m_lightningBoltPoints.push_back(LightningBoltPoint(pos, GetRandomFloatInRange(1500, 1900), m_lightRadius));
            lastTrunkPos = pos;
		}
		else { // Create random thunderbolt points
			SDKVector3 pos;
			pos.x = lastTrunkPos.x;
			pos.y = lastTrunkPos.y;
			pos.z = lastTrunkPos.z - GetRandomFloatInRange(1, 2);
            pos = GetPositionAroundPosition(pos, GetRandomFloatInRange(1, 5));
			m_lightningBoltPoints.push_back(LightningBoltPoint(pos, i >= (maxRandomPointCount - 15) ? 800 - 60 : 800, m_lightRadius));
            lastTrunkPos = pos;

            // Add branches
            if (GetRandomFloatInRange(0, 100) < 5.0f) { // 5% chance per point for a branch
                int branchLen = GetRandomIntInRange(5, 20);
                SDKVector3 branchPos = pos;
                float driftX = GetRandomFloatInRange(-2.0f, 2.0f);
                float driftY = GetRandomFloatInRange(-2.0f, 2.0f);
                for(int b = 0; b < branchLen; b++) {
                    branchPos.x += driftX + GetRandomFloatInRange(-1.0f, 1.0f);
                    branchPos.y += driftY + GetRandomFloatInRange(-1.0f, 1.0f);
                    branchPos.z -= GetRandomFloatInRange(1.0f, 2.0f);
                    m_lightningBoltPoints.push_back(LightningBoltPoint(branchPos, (i >= (maxRandomPointCount - 15) ? 800 - 60 : 800) * 0.5f, m_lightRadius * 0.5f));
                }
            }
		}
	}

	// Play Sound
	if (playSound) {
		if (m_playSoundInCutscenes) {
			SDKVector3 pos = m_lightningBoltPoints[m_lightningBoltPoints.size() / 2].Position;
			AudioStream s = PlayThunderSound(ConvertToLeftHandedVector(pos));
			if (s.Handle != 0) m_audioStreams.push_back(s);
		}
		else {
			if (HAS_CUTSCENE_FINISHED()) {
				SDKVector3 pos = m_lightningBoltPoints[m_lightningBoltPoints.size() / 2].Position;
				AudioStream s = PlayThunderSound(ConvertToLeftHandedVector(pos));
				if (s.Handle != 0) m_audioStreams.push_back(s);
			}
		}
	}

	// Create explosion if strike hits the ground (Not perfect!)
	if (m_createExplosion) {
		LightningBoltPoint lastPoint = m_lightningBoltPoints[m_lightningBoltPoints.size() - 1];
		float groundZ = GetGroundZFor3DCoord(lastPoint.Position);
		if (lastPoint.Position.z <= groundZ) {

			for (int i = m_lightningBoltPoints.size() - 1; i >= 0; i--) {
				LightningBoltPoint p = m_lightningBoltPoints[i];
				if (p.Position.z >= groundZ) {
					lastPoint = p;
					break;
				}
				groundZ = GetGroundZFor3DCoord(p.Position);
			}
			ADD_EXPLOSION(lastPoint.Position.x, lastPoint.Position.y, lastPoint.Position.z, m_expType, m_expRadius, true, false, m_expCamShake);

		}
	}
}
#pragma endregion


void scriptLoad()
{
	// Initialize bass
	BASS_Init(-1, 44100, BASS_DEVICE_3D, 0, NULL);


	// Load settings
	char iniPath[MAX_PATH];
	GetModuleFileNameA(NULL, iniPath, MAX_PATH);
	std::string exePath(iniPath);
	std::string iniFile = exePath.substr(0, exePath.find_last_of("\\/")) + "\\ProjectThunder.ini";

	m_needsToBeInPlayersView = GetPrivateProfileIntA("General", "NeedsToBeInPlayersView", 0, iniFile.c_str()) == 1;
	m_chanceOfAThunderBoltToHappen = GetPrivateProfileIntA("General", "ChanceOfAThunderBoltToHappen", 4, iniFile.c_str());

	m_multiplier = GetPrivateProfileIntA("Sound", "Multiplier", 30, iniFile.c_str());
	m_enable3D = GetPrivateProfileIntA("Sound", "Enable3D", 1, iniFile.c_str()) == 1;
	m_playSoundInCutscenes = GetPrivateProfileIntA("Sound", "PlayInCutscenes", 1, iniFile.c_str()) == 1;

	m_enableEcho = GetPrivateProfileIntA("Echo", "Enable", 1, iniFile.c_str()) == 1;
	m_echoWetDryMix = (float)GetPrivateProfileIntA("Echo", "WetDryMix", 50, iniFile.c_str());
	m_echoFeedback = (float)GetPrivateProfileIntA("Echo", "Feedback", 55, iniFile.c_str());
	m_echoLeftDelay = (float)GetPrivateProfileIntA("Echo", "LeftDelay", 430, iniFile.c_str());
	m_echoRightDelay = (float)GetPrivateProfileIntA("Echo", "RightDelay", 430, iniFile.c_str());
	m_echoPanDelay = GetPrivateProfileIntA("Echo", "PanDelay", 0, iniFile.c_str()) == 1;

	m_enableCompressor = GetPrivateProfileIntA("Compressor", "Enable", 1, iniFile.c_str()) == 1;
	m_compGain = (float)GetPrivateProfileIntA("Compressor", "Gain", -3, iniFile.c_str());
	m_compAttack = (float)GetPrivateProfileIntA("Compressor", "Attack", 10, iniFile.c_str());
	m_compRelease = (float)GetPrivateProfileIntA("Compressor", "Release", 1000, iniFile.c_str());
	m_compThreshold = (float)GetPrivateProfileIntA("Compressor", "Threshold", -15, iniFile.c_str());
	m_compRatio = (float)GetPrivateProfileIntA("Compressor", "Ratio", 3, iniFile.c_str());
	m_compPredelay = (float)GetPrivateProfileIntA("Compressor", "Predelay", 0, iniFile.c_str());

	m_heightMin = GetPrivateProfileIntA("Height", "Min", 300, iniFile.c_str());
	m_heightMax = GetPrivateProfileIntA("Height", "Max", 550, iniFile.c_str());
	m_shouldBeLowerIfDrivingAVehicle = GetPrivateProfileIntA("Height", "ShouldBeLowerIfDrivingAVehicle", 0, iniFile.c_str()) == 1;
	m_drivingHeightMin = GetPrivateProfileIntA("Height", "DrivingMin", 200, iniFile.c_str());
	m_drivingHeightMax = GetPrivateProfileIntA("Height", "DrivingMax", 400, iniFile.c_str());

	m_sizeMin = GetPrivateProfileIntA("Size", "Min", 90, iniFile.c_str());
	m_sizeMax = GetPrivateProfileIntA("Size", "Max", 275, iniFile.c_str());

	m_distMin = GetPrivateProfileIntA("Distance", "Min", 200, iniFile.c_str());
	m_distMax = GetPrivateProfileIntA("Distance", "Max", 3000, iniFile.c_str());

	m_createExplosion = GetPrivateProfileIntA("Explosion", "CreateExplosionIfThunderBoltHitsGround", 1, iniFile.c_str()) == 1;
	m_expType = GetPrivateProfileIntA("Explosion", "Type", 7, iniFile.c_str());
	m_expRadius = (float)GetPrivateProfileIntA("Explosion", "Radius", 250, iniFile.c_str());
	m_expCamShake = (float)GetPrivateProfileIntA("Explosion", "CamShake", 1, iniFile.c_str());

	m_boltFadeOutSpeed = GetPrivateProfileIntA("Thunderbolt", "FadeOutSpeed", 60, iniFile.c_str());
	m_boltColorR = GetPrivateProfileIntA("Thunderbolt", "Red", 218, iniFile.c_str());
	m_boltColorG = GetPrivateProfileIntA("Thunderbolt", "Green", 206, iniFile.c_str());
	m_boltColorB = GetPrivateProfileIntA("Thunderbolt", "Blue", 233, iniFile.c_str());

	m_shouldEmitLight = GetPrivateProfileIntA("Light", "ShouldThunderBoltEmitLight", 1, iniFile.c_str()) == 1;
	m_lightFadeOutSpeed = GetPrivateProfileIntA("Light", "FadeOutSpeed", 2, iniFile.c_str());
	m_lightIntensity = GetPrivateProfileIntA("Light", "Intensity", 70, iniFile.c_str());
	m_lightRadius = GetPrivateProfileIntA("Light", "Radius", 150, iniFile.c_str());
	m_lightColorR = GetPrivateProfileIntA("Light", "Red", 130, iniFile.c_str());
	m_lightColorG = GetPrivateProfileIntA("Light", "Green", 92, iniFile.c_str());
	m_lightColorB = GetPrivateProfileIntA("Light", "Blue", 153, iniFile.c_str());
	if (ini.select("Sound")) {
		m_multiplier = std::stoi(ini.get("Multiplier", "30"));
		m_enable3D = std::stoi(ini.get("Enable3D", "1")) == 1;
		m_playSoundInCutscenes = std::stoi(ini.get("PlayInCutscenes", "1")) == 1;
	}
	if (ini.select("Echo")) {
		m_enableEcho = std::stoi(ini.get("Enable", "1")) == 1;
		m_echoWetDryMix = (float)std::stod(ini.get("WetDryMix", "50"));
		m_echoFeedback = (float)std::stod(ini.get("Feedback", "55"));
		m_echoLeftDelay = (float)std::stod(ini.get("LeftDelay", "430"));
		m_echoRightDelay = (float)std::stod(ini.get("RightDelay", "430"));
		m_echoPanDelay = std::stoi(ini.get("PanDelay", "0")) == 1;
	}
	if (ini.select("Compressor")) {
		m_enableCompressor = std::stoi(ini.get("Enable", "1")) == 1;
		m_compGain = (float)std::stod(ini.get("Gain", "-3"));
		m_compAttack = (float)std::stod(ini.get("Attack", "10"));
		m_compRelease = (float)std::stod(ini.get("Release", "1000"));
		m_compThreshold = (float)std::stod(ini.get("Threshold", "-15"));
		m_compRatio = (float)std::stod(ini.get("Ratio", "3"));
		m_compPredelay = (float)std::stod(ini.get("Predelay", "0"));
	}
	if (ini.select("Height")) {
		m_heightMin = std::stoi(ini.get("Min", "300"));
		m_heightMax = std::stoi(ini.get("Max", "550"));
		m_shouldBeLowerIfDrivingAVehicle = std::stoi(ini.get("ShouldBeLowerIfDrivingAVehicle", "0")) == 1;
		m_drivingHeightMin = std::stoi(ini.get("DrivingMin", "200"));
		m_drivingHeightMax = std::stoi(ini.get("DrivingMax", "400"));
	}
	if (ini.select("Size")) {
		m_sizeMin = std::stoi(ini.get("Min", "90"));
		m_sizeMax = std::stoi(ini.get("Max", "275"));
	}
	if (ini.select("Distance")) {
		m_distMin = std::stoi(ini.get("Min", "200"));
		m_distMax = std::stoi(ini.get("Max", "3000"));
	}
	if (ini.select("Explosion")) {
		m_createExplosion = std::stoi(ini.get("CreateExplosionIfThunderBoltHitsGround", "1")) == 1;
		m_expType = std::stoi(ini.get("Type", "7"));
		m_expRadius = (float)std::stod(ini.get("Radius", "250"));
		m_expCamShake = (float)std::stod(ini.get("CamShake", "1"));
	}
	if (ini.select("Thunderbolt")) {
		m_boltFadeOutSpeed = std::stoi(ini.get("FadeOutSpeed", "60"));
		m_boltColorR = std::stoi(ini.get("Red", "218"));
		m_boltColorG = std::stoi(ini.get("Green", "206"));
		m_boltColorB = std::stoi(ini.get("Blue", "233"));
	}
	if (ini.select("Light")) {
		m_shouldEmitLight = std::stoi(ini.get("ShouldThunderBoltEmitLight", "1")) == 1;
		m_lightFadeOutSpeed = std::stoi(ini.get("FadeOutSpeed", "2"));
		m_lightIntensity = std::stoi(ini.get("Intensity", "70"));
		m_lightRadius = std::stoi(ini.get("Radius", "150"));
		m_lightColorR = std::stoi(ini.get("Red", "130"));
		m_lightColorG = std::stoi(ini.get("Green", "92"));
		m_lightColorB = std::stoi(ini.get("Blue", "153"));
	}
}
void scriptUnload()
{
	BASS_Free();
}

void scriptTick()
{
#pragma region GetStuff
	Player player = CONVERT_INT_TO_PLAYERINDEX(GET_PLAYER_ID());
	GET_PLAYER_CHAR(player, &m_playerPed);

	// Get char coordinates
	float pX, pY, pZ;
	GET_CHAR_COORDINATES(m_playerPed, &pX, &pY, &pZ);
	m_playerPosition.x = pX;
	m_playerPosition.y = pY;
	m_playerPosition.z = pZ;

	// Get root camera and the position and rotation of it
	GET_ROOT_CAM(&m_mainCam);

	float camPosX, camPosY, camPosZ;
	float camRotX, camRotY, camRotZ;
	GET_CAM_POS(m_mainCam, &camPosX, &camPosY, &camPosZ);
	GET_CAM_ROT(m_mainCam, &camRotX, &camRotY, &camRotZ);

	SDKVector3 camPosition;
	camPosition.x = camPosX;
	camPosition.y = camPosY;
	camPosition.z = camPosZ;
	SDKVector3 camRotation;
	camRotation.x = camRotX;
	camRotation.y = camRotY;
	camRotation.z = camRotZ;

	// Get game SFX volume
	m_SFXVolume = *(uint32_t*)(baseAddress + ADDRESS_SETTINGS + (SETTING_SFX_LEVEL)) * m_multiplier;
#pragma endregion
	
	// Set audio stuff
	SetListener3DPosition(ConvertToLeftHandedVector(camPosition),
		ConvertToLeftHandedVector(HeadingToDirection(camRotation.z)),
		SDKVector3::Up());

	if (IsPlayerInAnyCar()) {
		BASS_Set3DFactors(0.3048, 0.02, 0.0);
	}
	else {
		BASS_Set3DFactors(0.3048, 0.03, 0.0);
	}

	// Set compression effect on all active thunder sounds when in building
	if (m_enableCompressor) {
		if (IS_INTERIOR_SCENE()) {
			for (int i = 0; i < m_audioStreams.size(); i++) {
				m_audioStreams[i].AddCompressorEffect(1, m_compGain, m_compAttack, m_compRelease, m_compThreshold, m_compRatio, m_compPredelay);
			}
		}
		else {
			for (int i = 0; i < m_audioStreams.size(); i++) {
				m_audioStreams[i].RemoveCompressorEffect();
			}
		}
	}

	BASS_Apply3D();

	// Draw Thunder
	for (int i = 0; i < m_lightningBoltPoints.size(); i++) {
		// Draw all points as coronas
		LightningBoltPoint boltPoint = m_lightningBoltPoints[i];
		DRAW_CORONA_2(boltPoint.Position.x, boltPoint.Position.y, boltPoint.Position.z, boltPoint.Radius, 0, 0, m_boltColorR, m_boltColorG, m_boltColorB);

		// Draw light with range
		if (m_shouldEmitLight) DRAW_LIGHT_WITH_RANGE_2(boltPoint.Position.x, boltPoint.Position.y, boltPoint.Position.z, m_lightColorR, m_lightColorG, m_lightColorB, m_lightIntensity, boltPoint.LightRadius);

		// Fade out
		if (!(boltPoint.Radius <= 0)) {
			m_lightningBoltPoints[i].Radius -= m_boltFadeOutSpeed;
			if (!(boltPoint.LightRadius <= 0)) m_lightningBoltPoints[i].LightRadius -= m_lightFadeOutSpeed;
		}
		else {
			m_lightningBoltPoints.erase(m_lightningBoltPoints.begin() + i);
		}
	}

	// Fade active streams out and pauses them if pause menu is active
	if (IS_PAUSE_MENU_ACTIVE()) {
		for (int i = 0; i < m_audioStreams.size(); i++) {
			AudioStream s = m_audioStreams[i];

			if (s.Handle == 0) {
				m_audioStreams.erase(m_audioStreams.begin() + i);
				continue;
			}

			if (GetStreamPlayMode(s.Handle) == AudioPlayMode::APM_Play) FadeStreamOut(s.Handle, AudioPlayMode::APM_Pause, 250);
		}
		return;
	}
	else {
		for (int i = 0; i < m_audioStreams.size(); i++) {
			AudioStream s = m_audioStreams[i];

			if (s.Handle == 0) {
				m_audioStreams.erase(m_audioStreams.begin() + i);
				continue;
			}

			switch (GetStreamPlayMode(s.Handle)) {
				case AudioPlayMode::APM_Pause:
					FadeStreamIn(s.Handle, m_SFXVolume, 250);
					break;
				case AudioPlayMode::APM_Stop:
					m_audioStreams.erase(m_audioStreams.begin() + i);
					break;
			}
		}
	}

	// Summon random thunderbolt when current weather is thunder
	eWeather currentWeather;
	GetCurrentWeather(&currentWeather);
	if (currentWeather == eWeather::WEATHER_LIGHTNING) {
		if (GetRandomFloatInRange(0, 1000) < m_chanceOfAThunderBoltToHappen) {
			SummonThunderbolt();
		}
	}
}