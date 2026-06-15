import sys
import re

path = r"C:\Users\Admin\.gemini\antigravity\brain\9c560868-a4ba-4d6f-ad92-5d216178caab\scratch\ProjectThunderIV\v2.0 - CE ASI\dllmain.cpp"

with open(path, "r", encoding="utf-8") as f:
    code = f.read()

# Replace INI reading with GetPrivateProfile*
ini_replacement = """// Load settings
	char iniPath[MAX_PATH];
	GetModuleFileNameA(NULL, iniPath, MAX_PATH);
	std::string exePath(iniPath);
	std::string iniFile = exePath.substr(0, exePath.find_last_of("\\\\/")) + "\\\\ProjectThunder.ini";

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
"""

code = re.sub(r"INI\<\> ini\(\"ProjectThunder\.ini\", true\);.*?\}\n", ini_replacement, code, flags=re.DOTALL)

# Replace ZHookBase and injector
new_includes = """#define IVSDK_USE_BASS
#include <windows.h>
#include "IVSDK.h"
#include "Scripting/Scripting.h"
#include <string>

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
"""
code = code.replace('#include "ZHookBase.cpp"', new_includes)
code = code.replace("using namespace injector;\n", "")

# Remove IncreaseCoronaLimit function entirely
code = re.sub(r"#pragma region CoronaLimitAdjuster.*?#pragma endregion\n", "", code, flags=re.DOTALL)
code = re.sub(r"\t// Apply corona limit adjuster.*?IncreaseCoronaLimit\(\);\n\t}\n", "", code, flags=re.DOTALL)

# Fix Thunderbolt branches
thunderbolt_old = """	// /summon lightning_bolt!
	for (uint i = 0; i < maxRandomPointCount; i++) {
		if (i == 0) { // Create thunderbolt starting point

			SDKVector3 pos;
			pos.x = playerAroundPos.x;
			pos.y = playerAroundPos.y;
			pos.z = GetRandomFloatInRange(m_shouldBeLowerIfDrivingAVehicle && IsPlayerInAnyCar() ? m_drivingHeightMin : m_heightMin, m_shouldBeLowerIfDrivingAVehicle && IsPlayerInAnyCar() ? m_drivingHeightMax : m_heightMax);
			m_lightningBoltPoints.push_back(LightningBoltPoint(pos, GetRandomFloatInRange(1500, 1900), m_lightRadius)); // Add starting point to list of points

		}
		else { // Create random thunderbolt points

			LightningBoltPoint previousPoint = m_lightningBoltPoints[i - 1];
			SDKVector3 pos;
			pos.x = previousPoint.Position.x;
			pos.y = previousPoint.Position.y;
			pos.z = previousPoint.Position.z - GetRandomFloatInRange(1, 2);
			m_lightningBoltPoints.push_back(LightningBoltPoint(GetPositionAroundPosition(pos, GetRandomFloatInRange(1, 5)), i >= (maxRandomPointCount - 15) ? 800 - 60 : 800, m_lightRadius));  // Add point to list of points

		}
	}"""
thunderbolt_new = """	// /summon lightning_bolt!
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
	}"""
code = code.replace(thunderbolt_old, thunderbolt_new)

with open(path, "w", encoding="utf-8") as f:
    f.write(code)
