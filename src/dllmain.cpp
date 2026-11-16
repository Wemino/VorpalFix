#define _USE_MATH_DEFINES
#define MINI_CASE_SENSITIVE
#define NOMINMAX

#include <Windows.h>
#include <ShellScalingAPI.h>

#include <string>
#include <filesystem>

#include <GL/gl.h>

#include "MinHook.hpp"
#include "ini.hpp"
#include "Controller.hpp"
#include "dllmain.hpp"
#include "helper.hpp"

#pragma comment(lib, "libMinHook.x86.lib")
#pragma comment(lib, "SDL3-static.lib")

using GameHelper::ShaderType;
using MenuHelper::MenuStyle;

// =============================
// Memory Addresses 
// =============================
constexpr uintptr_t RB_LIGHT_SPHERE_EXACT_DLIGHTS = 0x4A4FB0;
constexpr uintptr_t RB_LIGHT_SPHERE = 0x4A5400;
constexpr uintptr_t MAIN_ENTRY_POINT = 0x4DF0A3;
constexpr uintptr_t CODE_CAVE_SOUND = 0x513490;
constexpr uintptr_t CODE_CAVE_INTRO = 0x513B90;
constexpr uintptr_t CODE_CAVE_BLINK = 0x513E08;
constexpr uintptr_t CODE_CAVE_WIDTH = 0x513E40;
constexpr uintptr_t CODE_CAVE_PHANTASM = 0x513E44;
constexpr uintptr_t VTABLE_ALICE_DIALOG_TEXT = 0x52221C;
constexpr uintptr_t VTABLE_UI_WINDOW_MANAGER = 0x53E62C;
constexpr uintptr_t VTABLE_UI_WIDGET_CONTAINER = 0x53EB84;
constexpr uintptr_t VTABLE_UI_AUTOSCROLL = 0x53EBD4;
constexpr uintptr_t VTABLE_UI_LABEL = 0x5410FC;
constexpr uintptr_t COM_LAST_FRAME_TIME = 0x559A0C;
constexpr uintptr_t INTRO_STAGE_ADDR = 0x7CCA20;
constexpr uintptr_t FAKK_CONSOLE_PTR_ADDR = 0x7CCA54;
constexpr uintptr_t CURRENT_LANG = 0x7CF868;
constexpr uintptr_t CONTROLLER_STATE_ADDR = 0x7CF87C;
constexpr uintptr_t MOUSE_ACTIVE_ADDR = 0x7CFA40;
constexpr uintptr_t GAME_API_MODULE_ADDR = 0x7D0E7C;
constexpr uintptr_t GL_PIXEL_FORMAT_DESCRIPTOR_ADDR = 0x7D4098;
constexpr uintptr_t DISPLAY_MODE_IDX = 0x7D40C4;
constexpr uintptr_t DISPLAY_MODE_NUM = 0x7D40C8;
constexpr uintptr_t SET_VIEWPORT_FN_ADDR = 0x11C01D0;
constexpr uintptr_t SET_SCISSOR_FN_ADDR = 0x11C01D8;
constexpr uintptr_t BLINK_TIMER = 0x11C35EC;
constexpr uintptr_t MAIN_WINDOW_HWND = 0x11C5008;
constexpr uintptr_t SYS_EVENT_TIME = 0x11C50AC;
constexpr uintptr_t FS_HANDLE_TABLE_ADDR = 0x12E3CE0;
constexpr uintptr_t FS_HANDLE_NAMES_ADDR = 0x12E3CF8;
constexpr uintptr_t CVAR_COM_TIMEDEMO = 0x12EE10C;
constexpr uintptr_t CVAR_COM_DEDICATED = 0x12EE114;
constexpr uintptr_t CVAR_COM_MAXFPS = 0x12EF928;
constexpr uintptr_t UI_WAIT_TIMER = 0x12EF948;
constexpr uintptr_t IS_CINEMATIC = 0x12F3CE8;
constexpr uintptr_t CURRENT_WEAPON_ID = 0x12F3D60;
constexpr uintptr_t MOUSE_YAW_BUFFER = 0x12F986C;
constexpr uintptr_t MOUSE_PITCH_BUFFER = 0x12F9874;
constexpr uintptr_t MOUSE_BUFFER_INDEX = 0x12F987C;
constexpr uintptr_t CAMERA_PITCH_ADDR = 0x12F9F28;
constexpr uintptr_t CAMERA_YAW_ADDR = 0x12F9F2C;
constexpr uintptr_t CVAR_SENSITIVITY = 0x148BC3C;
constexpr uintptr_t CVAR_M_INVERT_PITCH = 0x14E8A5C;
constexpr uintptr_t CVAR_CL_YAWSPEED = 0x14EB3B8;
constexpr uintptr_t IN_GUIMOUSE = 0x14EB498;
constexpr uintptr_t CVAR_CL_PITCHSPEED = 0x14EB4D8;
constexpr uintptr_t SPHERE_LIGHT_COLORS = 0x1BB8420;
constexpr uintptr_t SPHERE_NEARBY_DLIGHTS = 0x1BB869C;
constexpr uintptr_t SPHERE_SKIP_NORMALIZE = 0x1BB86A0;
constexpr uintptr_t SPHERE_LIGHT_FUNC = 0x1BB86A4;
constexpr uintptr_t TR_WORLD_ADDR = 0x1BB8F80;
constexpr uintptr_t TR_OVERBRIGHT_BITS = 0x1BB9924;
constexpr uintptr_t SHADERS_CACHE_ADDR = 0x1BFCEF4;
constexpr uintptr_t DISPLAY_MODE_ARRAY_WIDTH_ADDR = 0x1C1D2E0;
constexpr uintptr_t DISPLAY_MODE_ARRAY_HEIGHT_ADDR = 0x1C1D2E4;
constexpr uintptr_t GL_HDC_ADDR = 0x1C46324;
constexpr uintptr_t GL_HGLRC_ADDR = 0x1C46328;
constexpr uintptr_t GL_PIXEL_FORMAT_SET_ADDR = 0x1C46334;
constexpr uintptr_t CURRENT_WIDTH_ADDR = 0x1C4798C;
constexpr uintptr_t CURRENT_HEIGHT_ADDR = 0x1C47990;

// =============================
// VorpalFix Menu
// =============================
static int VF_LANGUAGE_PTR;
static int VF_REMASTERED_MODELS_PTR;
static int VF_UI_GYRO_AIM_PTR;
static int VF_UI_CONSOLE_HUD_PTR;
static int VF_UI_LETTERBOX_PTR;
static int VF_MSAA_PTR;
static int VF_R_EXT_MAX_ANISOTROPY_PTR;

static bool isVFMenuUsed = false;

// =============================
// Variables 
// =============================

// Misc
static bool isDefaultFullscreenSettingSkipped = false;
static bool isUsingControllerMenu = false;
static bool isMainMenuShown = false;
static bool isTitleBgSet = false;
static bool isUsingCustomSaveDir = false;
static bool skipAutoResolution = false;
static bool isAnisotropyRetrieved = false;
static bool isTakingSaveScreenshot = false;
static bool isLoadingSaveFromMenuButton = false;
static bool isRawInputRegistered = false;
static bool mustScaleFont = false;
static bool mustSkipPicScaling = false;
static bool inAutoCenterLayout = false;
static bool refreshFOV = false;
static bool cursorReleased = false;
static std::atomic<LONG> rawMouseDeltaX { 0 };
static std::atomic<LONG> rawMouseDeltaY { 0 };
static double nextFrameTime = 0.0;
static int mouseWheelDelta = 0;

// Misc (read-only)
using GameHelper::ASPECT_RATIO_4_3;
static const char* ALICE2_DEFAULT_PATH = "..\\..\\Alice2\\Binaries\\Win32\\AliceMadnessReturns.exe";

// Scaling
static int currentWidth = 0;
static int currentHeight = 0;
static float currentAspectRatio = 0;
static bool isWiderThan4By3 = false;
static float scaleFactor = 0;
static float scaledWidth = 0;
static float widthDifference = 0;
static float consoleHudAdjustmentDivisor = 0;
static float lastServerFov = 90.0f;
static float lastGameplayFov = 90.0f;

// Save optimization
static bool isWritingSaveData = false;
static bool isSaveBufferActive = false;
static int saveBufferHandle = 0;
static FILE* saveBufferFile = nullptr;
static std::vector<uint8_t> saveBuffer;
static size_t saveBufferCursor = 0;

// Localization pk3
static bool hasLookedForLocalizationFiles = false;
static size_t localizationFilesToLoad = 0;
static std::vector<std::string> pk3LocFiles;

// Additional commands
static bool wasRightStickPressed = false;
static bool isHoldingLeftStick = false;
static int lastWeaponIdPerDpad[4] = { -1, -1, -1, -1 };
static std::unordered_map<int, std::string> weaponCommandCache;
static const char* weaponCommands[] =
{
	"use watch",
	"use knife",
	"use cards",
	"use mallet",
	"use jackbomb",
	"use icewand",
	"use jacks",
	"use demondice",
	"use eyestaff",
	"use blunderbuss"
};

// pak5 fix
static bool isUsingBrokenPak5 = false;
static const char* const pak5BrokenPaths[] = 
{
	"models/characters/cheshire_cat/skin01.ftx",
	"models/characters/cheshire_cat/skin02.ftx",
	"models/characters/cheshire_cat/skin02g.ftx",
	"models/characters/cardguard/cardguard_club/skin01.ftx",
	"models/characters/cardguard/cardguard_diamond/skin02.ftx",
	"models/characters/cardguard/cardguard_heart/skin04.ftx",
	"models/characters/cardguard/cardguard_spade/skin03.ftx",
	"models/characters/morckturtle/mshell.ftx",
	"models/characters/morckturtle/mturt.ftx"
};

// =============================
// Original Function Pointers
// =============================
static int(__cdecl* IN_UpDown)() = nullptr; // 0x4061D0
static void(__cdecl* CL_GetMouseState)(int*, int*, int*) = nullptr; // 0x406750
static int(__cdecl* CL_MouseEvent)(int, int, int) = nullptr; // 0x4067B0
static void(__cdecl* CL_JoystickMove)(int) = nullptr; // 0x406870
static void(__cdecl* CL_MouseMove)(char*) = nullptr; // 0x4069A0
static int(__cdecl* Bind)(int, char*) = nullptr; // 0x407870
static int(__cdecl* CL_KeyEvent)(int, int, int) = nullptr; // 0x4081B0
static void(__cdecl* CL_ParsePacketEntities)(int, int, int) = nullptr; // 0x40C1B0
static int(__cdecl* CallCmd)(const char*, char) = nullptr; // 0x4158F0
static char* (__cdecl* GetSavePath)() = nullptr; // 0x417400
static void(__cdecl* CVAR_Init)() = nullptr; // 0x417530
static void(__cdecl* Com_Frame)() = nullptr; // 0x418800
static int(__cdecl* Cvar_Set)(const char*, const char*, int) = nullptr; // 0x419910
static void* (__cdecl* FS_FCloseFile)(int) = nullptr; // 0x41A1B0
static int(__cdecl* FS_FOpenFileRead)(char*, int*, int, int) = nullptr; // 0x41A590
static size_t(__cdecl* FS_Write)(const void*, size_t, int) = nullptr; // 0x41AD80
static int(__cdecl* FS_Seek)(int, int, int) = nullptr; // 0x41AEC0
static BYTE(__cdecl* Str_To_Lower)(char*) = nullptr; // 0x4256E0
static bool(__cdecl* SV_ArchiveLevelFile)(bool) = nullptr; // 0x429F50
static int(__cdecl* SV_InitGameProgs)() = nullptr; // 0x42CFF0
static void*(__cdecl* unzOpen)(const char*) = nullptr; // 0x43E030
static int(__cdecl* CL_Draw3DModel)(float, float, float, float, int, float*, float*, float*, int, const char*, __int16, float*, float*, float, float, int) = nullptr; // 0x446050
static int(__cdecl* GetIntroStage)() = nullptr; // 0x449DF0
static void(__cdecl* UI_DrawLoadingIndicator)(int, float, float, float, float) = nullptr; // 0x44AC30
static void(__cdecl* UI_DrawPillarboxes)() = nullptr; // 0x44B100
static int(__cdecl* PushMenu)(const char*) = nullptr; // 0x44C1B0
static int(__cdecl* ForceMenu)(const char*) = nullptr; // 0x44C280
static void(__cdecl* UI_MenuEscape)(int) = nullptr; // 0x44C4F0
static void(__thiscall* AliceDialogText_Draw)(int) = nullptr; // 0x452CF0
static void(__thiscall* UIFAKKLoadGameClass_LoadGame)(DWORD*, int) = nullptr; // 0x456380
static int(__thiscall* View3D_DrawFades)(int) = nullptr; // 0x45A3C0
static const char* (__cdecl* LoadLocalizationFile)() = nullptr; // 0x4615F0
static int(__cdecl* IN_ActivateWin32Mouse)() = nullptr; // sub_462A00
static int* (__cdecl* IN_Win32Mouse)(DWORD*, int*) = nullptr; // sub_462AE0
static int(__cdecl* ReadControllerState)() = nullptr; // 0x463130
static MMRESULT(__cdecl* UpdateControllerState)() = nullptr; // 0x4635A0
static int(__stdcall* lpfnWndProc_MSG)(HWND, UINT, int, LPARAM) = nullptr; // 0x46C600
static int(__cdecl* R_SepiaScreenShot)(int, int, int) = nullptr; // 0x46D280
static int(__cdecl* R_Register)() = nullptr; // 0x46E0D0
static void(__cdecl* FetchDisplayResolutions)() = nullptr; // 0x46F850
static int(__cdecl* GLW_CreatePFD)(void*, unsigned __int8, char, unsigned __int8, int) = nullptr; // 0x46FC70
static int(__cdecl* QGL_Init)(LPCSTR) = nullptr; // 0x47ABE0
static void(__cdecl* ResampleTexture)(uint8_t*, int, int, uint8_t*, int, int) = nullptr; // 0x47D130
static void(__cdecl* R_SetupShaders)() = nullptr; // 0x4873C0
static void(__cdecl* R_DrawString)(int, const char*, float, float, float, float, float, float, float, int) = nullptr; // 0x48F1E0
static int(__cdecl* Draw_StretchPic)(float, float, float, float, float, float, float, float, int) = nullptr; // 0x48FC00
static int(__cdecl* RE_StretchRaw)(int, int, int, int, int, int, int) = nullptr; // 0x490130
static void(__cdecl* R_SetupEntityLighting)(int, int, float*) = nullptr; // 0x4A6640
static int(__thiscall* UIWidget_DrawPicStretched)(int, float, float, float, float, float, float, float, float, int) = nullptr; // 0x4B0AF0
static int(__thiscall* UIWidget_Print)(int, int, float, float, int, int, float, float, float, float, float) = nullptr; // 0x4B0F00
static int(__thiscall* UIWidget_PrintJustified)(int, void*, int, int, int, int, float, float, float, float, float) = nullptr; // 0x4B1010
static int(__thiscall* UIWidget_setFrame)(int, int) = nullptr; // 0x4B3DB0
static void(__thiscall* UIWidget_Display)(int, int, float) = nullptr; // 0x4B5F60
static int(__thiscall* MenuManager_FindMenu)(int, void*) = nullptr; // 0x4B9670
static DWORD(__thiscall* MenuManager_SaveCVars)(DWORD*, char*) = nullptr; // 0x4B9FD0
static BYTE(__thiscall* Init_UILayout)(DWORD*, char*) = nullptr; // 0x4C1AC0
static void(__thiscall* UIWidget_AddItem)(DWORD*, void**, void**) = nullptr; // 0x4C4850
static int(__thiscall* UIFakkBindList_DrawPressKey)(int*, int, int, int, int) = nullptr; // 0x4D2320
static long(__cdecl* ori_ftell)(FILE*) = nullptr; // 0x4D79D3
static void(__cdecl* GPhysics_Pusher)(int); // fgamex86.dll+0x774F0
static HWND(WINAPI* ori_CreateWindowExA)(DWORD, LPCSTR, LPCSTR, DWORD, int, int, int, int, HWND, HMENU, HINSTANCE, LPVOID);
static void(WINAPI* ori_glTexParameterf)(GLenum, GLenum, GLfloat);
static void(WINAPI* ori_glReadPixels)(GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, void*);
static void(WINAPI* ori_glViewport)(GLint, GLint, GLsizei, GLsizei);
static void(WINAPI* ori_glScissor)(GLint, GLint, GLsizei, GLsizei);
static void(WINAPI* ori_glDrawBuffer)(GLenum);
static BOOL(WINAPI* ori_SwapBuffers)(HDC);
static BOOL(WINAPI* ori_GetDeviceGammaRamp)(HDC, LPVOID);
static BOOL(WINAPI* ori_SetDeviceGammaRamp)(HDC, LPVOID);
static DWORD(WINAPI* ori_XInputGetState)(DWORD, XINPUT_STATE*);

// =============================
// OpenGL / WGL Defines
// =============================

#define WGL_DRAW_TO_WINDOW_ARB            0x2001
#define WGL_SUPPORT_OPENGL_ARB            0x2010
#define WGL_ACCELERATION_ARB              0x2003
#define WGL_FULL_ACCELERATION_ARB         0x2027
#define WGL_COLOR_BITS_ARB                0x2014
#define WGL_DEPTH_BITS_ARB                0x2022
#define WGL_STENCIL_BITS_ARB              0x2023
#define WGL_DOUBLE_BUFFER_ARB             0x2011
#define WGL_SAMPLE_BUFFERS_ARB            0x2041
#define WGL_SAMPLES_ARB                   0x2042

#define TRY_PFD_SUCCESS                   0
#define TRY_PFD_FAIL_SOFT                 1
#define TRY_PFD_FAIL_HARD                 2

#define GL_TEXTURE_MAX_ANISOTROPY_EXT     0x84FE
#define GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT 0x84FF

#define GL_NEAREST_MIPMAP_NEAREST         0x2700
#define GL_LINEAR_MIPMAP_LINEAR           0x2703

#define GL_CLAMP_TO_EDGE                  0x812F

// =============================
// Renderer Defines
// =============================

#define RF_FULLBRIGHT                     0x40000
#define RDF_NOWORLDMODEL                  0x1

// =============================
// Ini Variables
// =============================

// Fixes
bool FixSoundRandomization = false;
bool FixHardDiskFull = false;
bool FixSaveScreenshotBufferOverflow = false;
bool FixDisplayModeBufferOverflow = false;
bool FixPak5 = false;
bool FixBlinkingAnimationSpeed = false;
bool FixStretchedHUD = false;
bool FixStretchedFMV = false;
bool FixStretchedMenu = false;
bool FixDPIScaling = false;
bool FixFullscreenSetting = false;
bool FixParticleDistanceRatio = false;
bool FixMenuAnimationSpeed = false;
bool FixMenuTransitionTiming = false;
bool FixCutsceneJumpSound = false;
bool FixPusherOvershoot = false;
bool FixFrozenCameraRotation = false;
bool FixResolutionModeOOB = false;
bool FixUnfocusedCursorLock = false;
bool FixLocalizationFiles = false;
bool FixUnlitModels = false;
bool FixCharacterShading = false;
bool FixSystemWideGamma = false;
bool FixTextureDownscaling = false;
bool FixFrameRateLimiter = false;
bool FixMouseWheel = false;
bool FixTextureClamping = false;
bool FixLongPk3FileNames = false;
bool FixYear2038Crash = false;
bool FixWindowBackgroundFlash = false;
bool OptimizeSaveSpeed = false;

// Input
bool CustomControllerBindings = false;
bool UseMouseRawInput = false;
bool EnableMouse45 = false;
float CameraSmoothingFactor = 0;
bool DisableLegacyJoystickInitialization = false;
bool UseSDLControllerInput = false;
bool GyroEnabled = false;
bool GyroCalibrationPersistence = false;
bool InvertABXYButtons = false;

// General
bool LaunchWithoutAlice2 = false;
bool PreventAlice2OnExit = false;
bool DisableWinsockInitialization = false;
char* Alice2Path = nullptr;
int LanguageId = 0;
bool UseConsoleTitleScreen = false;
bool UseOriginalIntroVideos = false;
bool Disable8BitAudioAsDefault = false;
bool DisableRemasteredModels = false;
char* CustomSavePath = nullptr;

// Display
bool ConsolePortHUD = false;
bool EnableControllerIcons = false;
int UsePS3ControllerIcons = 0;
int WindowConsoleMode = 0;
bool DisableLetterbox = false;
bool ForceBorderlessFullscreen = false;
bool FirstAutoResolution = false;
bool AutoResolution = false;
bool CustomResolution = false;
int CustomResolutionWidth = 0;
int CustomResolutionHeight = 0;
bool EnableAltF4Close = 0;

// Graphics
float MaxAnisotropy = 0;
int MultiSampleAntiAliasing = 0;
float SSAAScale = 0;
bool TrilinearTextureFiltering = false;
bool ForceBatchedRendering = false;
bool EnhancedLOD = false;
bool OverrideFPSLimit = false;
bool EnableVsyncAsDefault = false;
bool AutoFOV = false;

static void ReadConfig()
{
	// Configuration reader initialization
	IniHelper::Init();

	// Fixes
	FixSoundRandomization = IniHelper::ReadInteger("Fixes", "FixSoundRandomization", 1) == 1;
	FixHardDiskFull = IniHelper::ReadInteger("Fixes", "FixHardDiskFull", 1) == 1;
	FixSaveScreenshotBufferOverflow = IniHelper::ReadInteger("Fixes", "FixSaveScreenshotBufferOverflow", 1) == 1;
	FixDisplayModeBufferOverflow = IniHelper::ReadInteger("Fixes", "FixDisplayModeBufferOverflow", 1) == 1;
	FixPak5 = IniHelper::ReadInteger("Fixes", "FixPak5", 1) == 1;
	FixBlinkingAnimationSpeed = IniHelper::ReadInteger("Fixes", "FixBlinkingAnimationSpeed", 1) == 1;
	FixStretchedHUD = IniHelper::ReadInteger("Fixes", "FixStretchedHUD", 1) == 1;
	FixStretchedFMV = IniHelper::ReadInteger("Fixes", "FixStretchedFMV", 1) == 1;
	FixStretchedMenu = IniHelper::ReadInteger("Fixes", "FixStretchedMenu", 1) == 1;
	FixDPIScaling = IniHelper::ReadInteger("Fixes", "FixDPIScaling", 1) == 1;
	FixFullscreenSetting = IniHelper::ReadInteger("Fixes", "FixFullscreenSetting", 1) == 1;
	FixParticleDistanceRatio = IniHelper::ReadInteger("Fixes", "FixParticleDistanceRatio", 1) == 1;
	FixMenuAnimationSpeed = IniHelper::ReadInteger("Fixes", "FixMenuAnimationSpeed", 1) == 1;
	FixMenuTransitionTiming = IniHelper::ReadInteger("Fixes", "FixMenuTransitionTiming", 1) == 1;
	FixResolutionModeOOB = IniHelper::ReadInteger("Fixes", "FixResolutionModeOOB", 1) == 1;
	FixCutsceneJumpSound = IniHelper::ReadInteger("Fixes", "FixCutsceneJumpSound", 1) == 1;
	FixPusherOvershoot = IniHelper::ReadInteger("Fixes", "FixPusherOvershoot", 1) == 1;
	FixFrozenCameraRotation = IniHelper::ReadInteger("Fixes", "FixFrozenCameraRotation", 1) == 1;
	FixUnfocusedCursorLock = IniHelper::ReadInteger("Fixes", "FixUnfocusedCursorLock", 1) == 1;
	FixLocalizationFiles = IniHelper::ReadInteger("Fixes", "FixLocalizationFiles", 1) == 1;
	FixUnlitModels = IniHelper::ReadInteger("Fixes", "FixUnlitModels", 1) == 1;
	FixCharacterShading = IniHelper::ReadInteger("Fixes", "FixCharacterShading", 1) == 1;
	FixSystemWideGamma = IniHelper::ReadInteger("Fixes", "FixSystemWideGamma", 1) == 1;
	FixTextureDownscaling = IniHelper::ReadInteger("Fixes", "FixTextureDownscaling", 1) == 1;
	FixFrameRateLimiter = IniHelper::ReadInteger("Fixes", "FixFrameRateLimiter", 1) == 1;
	FixMouseWheel = IniHelper::ReadInteger("Fixes", "FixMouseWheel", 1) == 1;
	FixTextureClamping = IniHelper::ReadInteger("Fixes", "FixTextureClamping", 1) == 1;
	FixLongPk3FileNames = IniHelper::ReadInteger("Fixes", "FixLongPk3FileNames", 1) == 1;
	FixYear2038Crash = IniHelper::ReadInteger("Fixes", "FixYear2038Crash", 1) == 1;
	FixWindowBackgroundFlash = IniHelper::ReadInteger("Fixes", "FixWindowBackgroundFlash", 1) == 1;
	OptimizeSaveSpeed = IniHelper::ReadInteger("Fixes", "OptimizeSaveSpeed", 1) == 1;

	// Input
	CustomControllerBindings = IniHelper::ReadInteger("Input", "CustomControllerBindings", 1) == 1;
	UseMouseRawInput = IniHelper::ReadInteger("Input", "UseMouseRawInput", 1) == 1;
	EnableMouse45 = IniHelper::ReadInteger("Input", "EnableMouse45", 1) == 1;
	CameraSmoothingFactor = IniHelper::ReadFloat("Input", "CameraSmoothingFactor", 0.685f);
	DisableLegacyJoystickInitialization = IniHelper::ReadInteger("Input", "DisableLegacyJoystickInitialization", 1) == 1;
	UseSDLControllerInput = IniHelper::ReadInteger("Input", "UseSDLControllerInput", 1) == 1;
	GyroEnabled = IniHelper::ReadInteger("Input", "GyroEnabled", 0) == 1;
	GyroCalibrationPersistence = IniHelper::ReadInteger("Input", "GyroCalibrationPersistence", 1) == 1;
	InvertABXYButtons = IniHelper::ReadInteger("Input", "InvertABXYButtons", 1) == 1;

	// General
	LaunchWithoutAlice2 = IniHelper::ReadInteger("General", "LaunchWithoutAlice2", 1) == 1;
	PreventAlice2OnExit = IniHelper::ReadInteger("General", "PreventAlice2OnExit", 0) == 1;
	DisableWinsockInitialization = IniHelper::ReadInteger("General", "DisableWinsockInitialization", 1) == 1;
	Alice2Path = IniHelper::ReadString("General", "Alice2Path", ALICE2_DEFAULT_PATH);
	LanguageId = IniHelper::ReadInteger("General", "LanguageId", 0);
	UseOriginalIntroVideos = IniHelper::ReadInteger("General", "UseOriginalIntroVideos", 0) == 1;
	Disable8BitAudioAsDefault = IniHelper::ReadInteger("General", "Disable8BitAudioAsDefault", 1) == 1;
	UseConsoleTitleScreen = IniHelper::ReadInteger("General", "UseConsoleTitleScreen", 1) == 1;
	DisableRemasteredModels = IniHelper::ReadInteger("General", "DisableRemasteredModels", 0) == 1;
	CustomSavePath = IniHelper::ReadString("General", "CustomSavePath", "");

	// Display
	ConsolePortHUD = IniHelper::ReadInteger("Display", "ConsolePortHUD", 0) == 1;
	EnableControllerIcons = IniHelper::ReadInteger("Display", "EnableControllerIcons", 1) == 1;
	UsePS3ControllerIcons = IniHelper::ReadInteger("Display", "UsePS3ControllerIcons", 0);
	WindowConsoleMode = IniHelper::ReadInteger("Display", "WindowConsoleMode", 1);
	DisableLetterbox = IniHelper::ReadInteger("Display", "DisableLetterbox", 0) == 1;
	GameHelper::DisableCursorScaling = IniHelper::ReadInteger("Display", "DisableCursorScaling", 0) == 1;
	ForceBorderlessFullscreen = IniHelper::ReadInteger("Display", "ForceBorderlessFullscreen", 0) == 1;
	FirstAutoResolution = IniHelper::ReadInteger("Display", "FirstAutoResolution", 1) == 1;
	AutoResolution = IniHelper::ReadInteger("Display", "AutoResolution", 0) == 1;
	CustomResolution = IniHelper::ReadInteger("Display", "CustomResolution", 0) == 1;
	CustomResolutionWidth = IniHelper::ReadInteger("Display", "CustomResolutionWidth", 640);
	CustomResolutionHeight = IniHelper::ReadInteger("Display", "CustomResolutionHeight", 480);
	EnableAltF4Close = IniHelper::ReadInteger("Display", "EnableAltF4Close", 1) == 1;

	// Graphics
	MaxAnisotropy = IniHelper::ReadFloat("Graphics", "MaxAnisotropy", 16);
	MultiSampleAntiAliasing = IniHelper::ReadInteger("Graphics", "MultiSampleAntiAliasing", 8);
	SSAAScale = IniHelper::ReadFloat("Graphics", "SSAAScale", 1.0f);
	TrilinearTextureFiltering = IniHelper::ReadInteger("Graphics", "TrilinearTextureFiltering", 1) == 1;
	ForceBatchedRendering = IniHelper::ReadInteger("Graphics", "ForceBatchedRendering", 1) == 1;
	EnhancedLOD = IniHelper::ReadInteger("Graphics", "EnhancedLOD", 1) == 1;
	OverrideFPSLimit = IniHelper::ReadInteger("Graphics", "OverrideFPSLimit", 1) == 1;
	EnableVsyncAsDefault = IniHelper::ReadInteger("Graphics", "EnableVsyncAsDefault", 1) == 1;
	AutoFOV = IniHelper::ReadInteger("Graphics", "AutoFOV", 1) == 1;

	// UseConsoleTitleScreen rely on FixStretchedMenu
	if (!FixStretchedMenu && UseConsoleTitleScreen)
	{
		UseConsoleTitleScreen = false;
	}

	// Clamp CameraSmoothingFactor
	CameraSmoothingFactor = std::clamp(CameraSmoothingFactor, 0.0f, 1.0f);

	// Clamp SSAAScale
	SSAAScale = std::clamp(SSAAScale, 1.0f, 4.0f);

	// Check if the user has specified a custom save directory
	isUsingCustomSaveDir = (CustomSavePath != NULL) && (CustomSavePath[0] != '\0');

	// If specified, format the custom save path
	if (isUsingCustomSaveDir)
	{
		static char formattedSavePath[MAX_PATH];

		strncpy(formattedSavePath, CustomSavePath, MAX_PATH - 1);
		formattedSavePath[MAX_PATH - 1] = '\0';

		// Add trailing backslash if not already present
		size_t len = strlen(formattedSavePath);
		if (len > 0 && formattedSavePath[len - 1] != '\\' && len < MAX_PATH - 1)
		{
			formattedSavePath[len] = '\\';
			formattedSavePath[len + 1] = '\0';
		}

		CustomSavePath = formattedSavePath;
	}

	// If we should get gyro data
	ControllerHelper::SetGyroEnabled(GyroEnabled);
	ControllerHelper::SetGyroCalibrationPersistence(GyroCalibrationPersistence);
}

#pragma region

// Used to force borderless fullscreen when the main window is initialized
static HWND WINAPI CreateWindowExA_Hook(DWORD dwExStyle, LPCSTR lpClassName, LPCSTR lpWindowName, DWORD dwStyle, int X, int Y, int nWidth, int nHeight, HWND hWndParent, HMENU hMenu, HINSTANCE hInstance, LPVOID lpParam)
{
	bool shouldForceBorderless = ForceBorderlessFullscreen && dwStyle == 0x10C80000;

	if (shouldForceBorderless)
	{
		dwStyle |= (WS_CLIPCHILDREN | WS_CLIPSIBLINGS);
	}

	HWND hwnd = ori_CreateWindowExA(dwExStyle, lpClassName, lpWindowName, dwStyle, X, Y, nWidth, nHeight, hWndParent, hMenu, hInstance, lpParam);

	if (hwnd && shouldForceBorderless)
	{
		// Strip decorations but keep CLIP flags (no WS_POPUP)
		LONG style = GetWindowLong(hwnd, GWL_STYLE);
		style &= ~(WS_CAPTION | WS_THICKFRAME | WS_SYSMENU | WS_MINIMIZEBOX | WS_MAXIMIZEBOX);
		style |= (WS_CLIPCHILDREN | WS_CLIPSIBLINGS);
		SetWindowLong(hwnd, GWL_STYLE, style);

		HMONITOR hMon = MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST);
		MONITORINFO mi = { sizeof(mi) };
		GetMonitorInfo(hMon, &mi);

		SetWindowPos(hwnd, HWND_NOTOPMOST, mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right - mi.rcMonitor.left, mi.rcMonitor.bottom - mi.rcMonitor.top, SWP_FRAMECHANGED | SWP_NOOWNERZORDER | SWP_NOZORDER);
	}

	if (UseMouseRawInput && hwnd && lpWindowName && strcmp(lpWindowName, "American McGee's Alice") == 0)
	{
		RAWINPUTDEVICE rid = {};
		rid.usUsagePage = 0x01;
		rid.usUsage = 0x02;
		rid.dwFlags = 0;
		rid.hwndTarget = hwnd;

		isRawInputRegistered = RegisterRawInputDevices(&rid, 1, sizeof(rid)) != FALSE;
		if (isRawInputRegistered)
		{
			// Prevent double input
			MemoryHelper::WriteMemory<uint8_t>(0x4067B9, 0xC3);
		}
	}

	return hwnd;
}

// Hook glTexParameterf to perform anisotropy filtering
static void WINAPI glTexParameterf_Hook(GLenum target, GLenum pname, GLfloat param)
{
	// Check if the param is a valid mipmap filter mode
	if (param >= GL_NEAREST_MIPMAP_NEAREST && param <= GL_LINEAR_MIPMAP_LINEAR)
	{
		if (!isAnisotropyRetrieved)
		{
			// Retrieve the maximum anisotropy level supported by the hardware
			float maxAnisotropy = 1.0f;
			glGetFloatv(GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT, &maxAnisotropy);

			// Check if the user's MaxAnisotropy exceeds the hardware's capability
			if (MaxAnisotropy > maxAnisotropy)
			{
				// Adjust to hardware-supported level
				MaxAnisotropy = maxAnisotropy;
			}

			isAnisotropyRetrieved = true;
		}

		ori_glTexParameterf(target, pname, param);

		// 0 disables it, the lowest valid level is 1 (no anisotropic filtering)
		if (MaxAnisotropy > 1.0f)
		{
			ori_glTexParameterf(target, GL_TEXTURE_MAX_ANISOTROPY_EXT, (float)MaxAnisotropy);
		}
	}
	else
	{
		ori_glTexParameterf(target, pname, param);
	}
}

// Hook glReadPixels to adjust the x position of the screeshot used for the save snapshot
static void WINAPI glReadPixels_Hook(GLint x, GLint y, GLsizei width, GLsizei height, GLenum format, GLenum type, void* data)
{
	if (isTakingSaveScreenshot)
	{
		// 4:3 x position
		x = static_cast<int>(widthDifference);
		isTakingSaveScreenshot = false;
	}

	// Read from a native resolution copy of the supersampled frame
	if (RenderHelper::IsSSAAActive())
	{
		RenderHelper::BindSSAAReadTarget();
		ori_glReadPixels(x, y, width, height, format, type, data);
		RenderHelper::RestoreSSAABinding();
		return;
	}

	ori_glReadPixels(x, y, width, height, format, type, data);
}

// Hook glViewport to scale the viewport to the supersampled framebuffer
static void WINAPI glViewport_Hook(GLint x, GLint y, GLsizei width, GLsizei height)
{
	if (RenderHelper::IsSSAAActive())
	{
		RenderHelper::ScaleRect(x, y, width, height);
	}

	ori_glViewport(x, y, width, height);
}

// Hook glScissor to scale the scissor box to the supersampled framebuffer
static void WINAPI glScissor_Hook(GLint x, GLint y, GLsizei width, GLsizei height)
{
	if (RenderHelper::IsSSAAActive())
	{
		RenderHelper::ScaleRect(x, y, width, height);
	}

	ori_glScissor(x, y, width, height);
}

// Hook glDrawBuffer, the window buffers (GL_BACK) aren't valid while the supersampled framebuffer is bound
static void WINAPI glDrawBuffer_Hook(GLenum mode)
{
	if (mode >= GL_FRONT_LEFT && mode <= GL_FRONT_AND_BACK && RenderHelper::IsSSAAActive())
	{
		mode = GL_COLOR_ATTACHMENT0;
	}

	ori_glDrawBuffer(mode);
}

// Hook SwapBuffers to downsample the supersampled frame and apply the gamma ramp before presenting it
static BOOL WINAPI SwapBuffers_Hook(HDC hdc)
{
	bool isSSAAActive = RenderHelper::IsSSAAActive();

	if (isSSAAActive)
	{
		RenderHelper::PresentSSAA();
	}

	if (FixSystemWideGamma)
	{
		GammaHelper::ApplyGammaRamp(currentWidth, currentHeight);
	}

	BOOL result = ori_SwapBuffers(hdc);

	if (isSSAAActive)
	{
		RenderHelper::RestoreSSAABinding();
	}

	return result;
}

// Hook GetDeviceGammaRamp to report an identity ramp, the system's calibration is never read or modified
static BOOL WINAPI GetDeviceGammaRamp_Hook(HDC hdc, LPVOID lpRamp)
{
	GammaHelper::GetIdentityRamp((WORD*)lpRamp);
	return TRUE;
}

// Hook SetDeviceGammaRamp to keep the ramp for the game's frame instead of applying it to the display
static BOOL WINAPI SetDeviceGammaRamp_Hook(HDC hdc, LPVOID lpRamp)
{
	GammaHelper::SetRamp((const WORD*)lpRamp);
	return TRUE;
}

// Hook XInputGetState to override it with SDL
static DWORD WINAPI XInputGetState_Hook(DWORD dwUserIndex, XINPUT_STATE* pState)
{
	static bool s_inHook = false;
	if (s_inHook)
	{
		return ori_XInputGetState(dwUserIndex, pState);
	}

	s_inHook = true;
	DWORD result = ControllerHelper::PollController(pState, InvertABXYButtons);
	s_inHook = false;
	return result;
}

// Prevent flusher entities from overshooting their travel limit and clipping through the player
static void __cdecl GPhysics_Pusher_Hook(int a1)
{
	const char* name = **(const char***)(a1 + 360);

	if (name && strncmp(name, "flusher", 7) == 0)
	{
		float origVelZ = *(float*)(a1 + 128);
		float maxStep = 4.0f;

		if (origVelZ * 0.05f < -maxStep)
		{
			*(float*)(a1 + 128) = -maxStep / 0.05f;
		}
		else if (origVelZ * 0.05f > maxStep)
		{
			*(float*)(a1 + 128) = maxStep / 0.05f;
		}

		GPhysics_Pusher(a1);
		*(float*)(a1 + 128) = origVelZ;
		return;
	}

	GPhysics_Pusher(a1);
}

// Hook of the function used by the "+moveup" command
static int __cdecl IN_UpDown_Hook()
{
	// If jumping during a cutscene
	if (MemoryHelper::ReadMemory<int>(IS_CINEMATIC))
	{
		// Don't play 'jump.wav' (from a player's action) during a cutscene
		return 0;
	}

	return IN_UpDown();
}

static void __cdecl CL_JoystickMove_Hook(int a1)
{
	CL_JoystickMove(a1);

	// Add gyro to camera angles
	if (ControllerHelper::IsGyroEnabled())
	{
		float gyroYaw, gyroPitch;
		ControllerHelper::GetProcessedGyroDelta(gyroYaw, gyroPitch);

		if (gyroYaw != 0.0f || gyroPitch != 0.0f)
		{
			float* cameraPitch = (float*)CAMERA_PITCH_ADDR;
			float* cameraYaw = (float*)CAMERA_YAW_ADDR;

			int ptr_sensitivity = MemoryHelper::ReadMemory<int>(CVAR_SENSITIVITY);
			int ptr_cl_yawspeed = MemoryHelper::ReadMemory<int>(CVAR_CL_YAWSPEED);
			int ptr_cl_pitchspeed = MemoryHelper::ReadMemory<int>(CVAR_CL_PITCHSPEED);
			int ptr_m_invert_pitch = MemoryHelper::ReadMemory<int>(CVAR_M_INVERT_PITCH);

			float baseSens = GameHelper::GetCvarFloat(ptr_sensitivity) / 5.0f;
			float yawSens = GameHelper::GetCvarFloat(ptr_cl_yawspeed);
			float pitchSens = GameHelper::GetCvarFloat(ptr_cl_pitchspeed);
			bool invertPitch = GameHelper::GetCvarInteger(ptr_m_invert_pitch) != 0;

			const float gyroScale = 0.65f;
			float pitchDir = invertPitch ? -1.0f : 1.0f;

			*cameraPitch += gyroPitch * gyroScale * pitchSens * baseSens * pitchDir;
			*cameraYaw -= gyroYaw * gyroScale * yawSens * baseSens;
		}
	}
}

// Override game's mouse input with accumulated raw input deltas
static void __cdecl CL_MouseMove_Hook(char* a1)
{
	if (isRawInputRegistered)
	{
		// Atomically swap accumulated deltas
		LONG frameRawX = rawMouseDeltaX.exchange(0);
		LONG frameRawY = rawMouseDeltaY.exchange(0);

		// Write to game's mouse input buffers
		int bufferIndex = MemoryHelper::ReadMemory<int>(MOUSE_BUFFER_INDEX);
		int* mouseXBuffer = (int*)MOUSE_YAW_BUFFER;
		int* mouseYBuffer = (int*)MOUSE_PITCH_BUFFER;

		mouseXBuffer[bufferIndex] = frameRawX;
		mouseYBuffer[bufferIndex] = frameRawY;
	}

	CL_MouseMove(a1);
}

// Hook of the function used by the "bind" command
static int __cdecl Bind_Hook(int keyId, char* cmd_name)
{
	if (strcmp(cmd_name, "toggleconsole") == 0)
	{
		// Handle default keys that are not recognized by the game, use "F2" as default
		if (keyId == 96 || keyId == 126)
		{
			keyId = GameHelper::Key_StringToKeynum("F2");
		}

		uint8_t cmpInstruction[] = { 0x81, 0xFF };

		// cmp toggleConsoleKeyId instead of hardcoded cmp 96 and cmp 126 (` and ~)
		MemoryHelper::WriteMemoryRaw(0x40823A, cmpInstruction, sizeof(cmpInstruction));
		MemoryHelper::WriteMemory<int>(0x40823C, keyId);
		MemoryHelper::MakeNOP(0x408240, 6);
	}

	return Bind(keyId, cmd_name);
}

// Handle specific keys to get past the title screen
static int __cdecl CL_KeyEvent_Hook(int keyId, int a2, int a3)
{
	// Got past the title screen, no longer need to use this hook
	if (!UseConsoleTitleScreen || isMainMenuShown)
	{
		MH_DisableHook((void*)0x4081B0);
		return CL_KeyEvent(keyId, a2, a3);
	}

	// Enter, Space, Left Mouse Click, Controller 'A'
	if (isTitleBgSet && (keyId == 13 || keyId == 32 || keyId == 178 || keyId == 199))
	{
		// Set keyId to 'Escape' (27) to skip the title screen
		keyId = 27;
	}

	return CL_KeyEvent(keyId, a2, a3);
}

// Process the snapshot returned from the server (fgamex86.dll) and modify specific properties
static void __cdecl CL_ParsePacketEntities_Hook(int msg, int oldframe, int newframe)
{
	float* newFovPtr = (float*)(newframe + 0x418);
	float* oldFovPtr = oldframe ? (float*)(oldframe + 0x418) : nullptr;
	float newFov = *newFovPtr;

	bool isCinematic = *(int*)(newframe + 0x104) != 0;
	bool wasCinematic = oldframe && *(int*)(oldframe + 0x104) != 0;
	bool fovChanged = !oldFovPtr || (newFov != *oldFovPtr);
	bool exitingCutscene = DisableLetterbox && wasCinematic && !isCinematic;

	if (fovChanged)
	{
		lastServerFov = newFov;
		if (!isCinematic)
		{
			lastGameplayFov = newFov;
		}
	}

	if (exitingCutscene)
	{
		*newFovPtr = lastGameplayFov;
		newFov = lastGameplayFov;
	}
	else if (refreshFOV && !fovChanged)
	{
		*newFovPtr = lastServerFov;
		newFov = lastServerFov;
	}

	bool shouldUpdateFov = fovChanged || refreshFOV || exitingCutscene;

	if ((AutoFOV || exitingCutscene) && isWiderThan4By3 && shouldUpdateFov)
	{
		float horizontalFovRad = newFov * (float)(M_PI / 180.0);
		*newFovPtr = 2.0f * atanf(tanf(horizontalFovRad * 0.5f) * currentAspectRatio / ASPECT_RATIO_4_3) * (float)(180.0 / M_PI);
	}

	if (DisableLetterbox)
	{
		*(int*)(newframe + 0x10C) = 0;

		bool enteringCutscene = isCinematic && !wasCinematic;
		if (isCinematic && (enteringCutscene || shouldUpdateFov))
		{
			*newFovPtr /= 1.11f;
		}
	}

	refreshFOV = false;

	CL_ParsePacketEntities(msg, oldframe, newframe);
}

// Hook of the command function
static int __cdecl CallCmd_Hook(char* cmd, char a2)
{
    if (!CustomControllerBindings || !isHoldingLeftStick || !cmd)
        return CallCmd(cmd, a2);

	for (const char* command : weaponCommands)
	{
		if (_stricmp(cmd, command) == 0) return 0; // Return 0 if the command matches, skip the weapon switch command that has been replaced
	}
    
    return CallCmd(cmd, a2);
}

// Return the current save directory
static char* __cdecl GetSavePath_Hook()
{
	if (isUsingCustomSaveDir)
	{
		return CustomSavePath;
	}

	return GetSavePath();
}

// Hook of the function initializing some of the game's CVAR
static void __cdecl CVAR_Init_Hook()
{
	// Make sure that the controller keys are correctly binded
	if (CustomControllerBindings)
	{
		GameHelper::AssignCmdKeyId(GameHelper::Key_StringToKeynum("JOY1"), "cheshire");
		GameHelper::AssignCmdKeyId(GameHelper::Key_StringToKeynum("JOY4"), "togglemenu");
		GameHelper::AssignCmdKeyId(GameHelper::Key_StringToKeynum("JOY9"), "+attackleft");
		GameHelper::AssignCmdKeyId(GameHelper::Key_StringToKeynum("JOY10"), "+attackright");
		GameHelper::AssignCmdKeyId(GameHelper::Key_StringToKeynum("JOY11"), "prevweapon");
		GameHelper::AssignCmdKeyId(GameHelper::Key_StringToKeynum("JOY12"), "nextweapon");
		GameHelper::AssignCmdKeyId(GameHelper::Key_StringToKeynum("JOY13"), "+attackleft");
		GameHelper::AssignCmdKeyId(GameHelper::Key_StringToKeynum("JOY14"), "+UseAndDown");
		GameHelper::AssignCmdKeyId(GameHelper::Key_StringToKeynum("JOY15"), "+moveup");
		GameHelper::AssignCmdKeyId(GameHelper::Key_StringToKeynum("JOY16"), "+attackright");
	}

	CVAR_Init();

	// Nothing else to do here
	MH_DisableHook((void*)0x417530);
}

// Caches display resolutions; bug: DISPLAY_MODE_IDX is never reset to 0
static void __cdecl FetchDisplayResolutions_Hook()
{
	if (!FixDisplayModeBufferOverflow)
	{
		FetchDisplayResolutions();
		return;
	}

	// If already executed, skip it
	if (MemoryHelper::ReadMemory<int>(DISPLAY_MODE_IDX) == 0)
	{
		FetchDisplayResolutions();
	}
}

// Wait for the next frame before running it, the wait in 'Com_Frame' dropped the fraction of a millisecond of '1000 / com_maxfps' (144 FPS ran at 166 FPS) and kept a CPU core busy
static void __cdecl Com_Frame_Hook()
{
	int ptr_com_dedicated = MemoryHelper::ReadMemory<int>(CVAR_COM_DEDICATED);
	int ptr_com_maxfps = MemoryHelper::ReadMemory<int>(CVAR_COM_MAXFPS);
	int ptr_com_timedemo = MemoryHelper::ReadMemory<int>(CVAR_COM_TIMEDEMO);

	int maxfps = GameHelper::GetCvarInteger(ptr_com_maxfps);

	// Same conditions as the game's limit
	if (!GameHelper::GetCvarInteger(ptr_com_dedicated) && maxfps > 0 && !GameHelper::GetCvarInteger(ptr_com_timedemo))
	{
		// Time at which the previous frame stopped waiting
		int lastFrameTime = MemoryHelper::ReadMemory<int>(COM_LAST_FRAME_TIME);
		double frameMsec = 1000.0 / maxfps;

		nextFrameTime += frameMsec;

		// Start over when the previous frame was late by more than a whole frame (loading, frame slower than the limit), instead of rushing the next frames
		if (nextFrameTime < lastFrameTime || nextFrameTime > lastFrameTime + frameMsec)
		{
			nextFrameTime = lastFrameTime + frameMsec;
		}

		// The game's time is in whole milliseconds
		int waitMsec = static_cast<int>(ceil(nextFrameTime - lastFrameTime - 0.001));

		// Same clock as the frame times, 'Com_EventLoop' returns the time of 'timeGetTime' when no event is left
		int elapsed = static_cast<int>(timeGetTime()) - lastFrameTime;

		// A negative time (timer wrap) is left to the game, which resets the time of the previous frame
		while (elapsed >= 0 && elapsed < waitMsec)
		{
			// Sleep while more than a millisecond is left, the game already set the timer resolution to 1 ms with 'timeBeginPeriod'
			if (waitMsec - elapsed > 1)
			{
				Sleep(1);
			}

			elapsed = static_cast<int>(timeGetTime()) - lastFrameTime;
		}
	}

	Com_Frame();
}

// Intercepts and updates cvars
static int __cdecl Cvar_Set_Hook(const char* var_name, const char* value, int flag)
{
	// If the game has fully started (all relevant cvars have been initialized), disable this hook
	if (MemoryHelper::ReadMemory<int>(INTRO_STAGE_ADDR) == -1)
	{
		MH_DisableHook((void*)0x419910);
	}

	if (ForceBorderlessFullscreen && _stricmp(var_name, "r_fullscreen") == 0)
	{
		value = "0";
		flag = 0x10; // read-only
	}

	if (_stricmp(var_name, "s_Alice2URL") == 0)
	{
		if (Alice2Path && Alice2Path[0] != '\0')
		{
			value = Alice2Path;

			// File doesn't exist, don't try to launch it
			if (!std::filesystem::exists(value))
			{
				MemoryHelper::WriteMemory<int>(0x559A08, 0, false);
			}
		}
		else
		{
			MemoryHelper::WriteMemory<int>(0x559A08, 0, false);
		}
	}

	// Restore the original 85 FPS limit from the 2000 PC release instead of the 60 FPS console cap
	if (OverrideFPSLimit && _stricmp(var_name, "com_maxfps") == 0)
	{
		value = StringHelper::IntegerToCString(85);
	}

	if (CameraSmoothingFactor != 0.8f && _stricmp(var_name, "cg_camerascale") == 0)
	{
		value = StringHelper::FloatToCString(1.0f - CameraSmoothingFactor, 5);
	}

	// Read settings from "base" folder, skip it
	if (FixFullscreenSetting && !isDefaultFullscreenSettingSkipped && _stricmp(var_name, "r_fullscreen") == 0)
	{
		isDefaultFullscreenSettingSkipped = true;
		return 0;
	}

	if (!skipAutoResolution && (FirstAutoResolution || AutoResolution || FixResolutionModeOOB || ForceBorderlessFullscreen) && _stricmp(var_name, "r_mode") == 0)
	{
		// Prevent re-entering this condition
		skipAutoResolution = true;

		// Get config file path
		const char* configFile = (MemoryHelper::ReadMemory<int>(CURRENT_LANG) == 2) ? "config_pc_fra.cfg" : "config.cfg";
		std::filesystem::path configFilePath = std::filesystem::path(GetSavePath_Hook()) / configFile;

		// Execute this earlier to cache the resolution list
		FetchDisplayResolutions_Hook();

		auto [screenWidth, screenHeight] = SystemHelper::GetScreenResolution();
		int resolutionNum = MemoryHelper::ReadMemory<int>(DISPLAY_MODE_NUM);

		// Check if 'r_mode' exceeds the total count of available resolution modes
		if (FixResolutionModeOOB && std::atoi(value) >= resolutionNum)
		{
			// Set to the current resolution instead of crashing
			AutoResolution = true;
		}

		// If we want 'r_mode' to match the screen resolution
		bool wantAutoMatch = AutoResolution || ForceBorderlessFullscreen || (FirstAutoResolution && !std::filesystem::exists(configFilePath));

		if (wantAutoMatch)
		{
			// Find the 'r_mode' value matching the screen resolution
			for (int i = 0; i < resolutionNum; i++)
			{
				int screenWidthMode = MemoryHelper::ReadMemory<int>(DISPLAY_MODE_ARRAY_WIDTH_ADDR + (i * 8));
				int screenHeightMode = MemoryHelper::ReadMemory<int>(DISPLAY_MODE_ARRAY_HEIGHT_ADDR + (i * 8));

				if (screenWidth == screenWidthMode && screenHeight == screenHeightMode)
				{
					int result = Cvar_Set(var_name, value, flag); // Set the default value
					GameHelper::Cvar_Set2(var_name, StringHelper::IntegerToCString(i), flag); // Update 'r_mode' to the index of the matching screen resolution
					return result;
				}
			}
		}
	}

	return Cvar_Set(var_name, value, flag);
}

// Flush the in-memory save buffer to disk before closing
static void* __cdecl FS_FCloseFile_Hook(int handle)
{
	if (isSaveBufferActive && handle == saveBufferHandle)
	{
		if (!saveBuffer.empty())
		{
			FS_Write(saveBuffer.data(), saveBuffer.size(), handle);
		}

		isSaveBufferActive = false;
		saveBufferHandle = 0;
		saveBufferFile = nullptr;
		saveBuffer.clear();
		saveBufferCursor = 0;
	}

	return FS_FCloseFile(handle);
}

// Force the game to load the remastered models that had a wrong file path inside 'pak5_mod.pk3'
static int __cdecl FS_FOpenFileRead_Hook(char* Source, int* a2, int a3, int a4)
{
	// Fast check for "s/ch" substring in the file path
	if (memcmp(Source + 5, "s/ch", 4) != 0)
	{
		return FS_FOpenFileRead(Source, a2, a3, a4);
	}

    const char* name = Source + 18;
    const char* redirect = nullptr;

    switch (name[0])
    {
        case 'c':
            if (name[1] == 'h' && memcmp(name, "cheshire/skin0", 14) == 0)
            {
                if (name[14] == '1' && memcmp(name + 15, ".ftx", 5) == 0)
                    redirect = pak5BrokenPaths[0];
                else if (name[14] == '2')
                {
                    if (memcmp(name + 15, ".ftx", 5) == 0)
                        redirect = pak5BrokenPaths[1];
                    else if (memcmp(name + 15, "g.ftx", 6) == 0)
                        redirect = pak5BrokenPaths[2];
                }
            }
            else if (name[1] == 'a' && memcmp(name, "cardguard_", 10) == 0)
            {
                switch (name[10])
                {
                    case 'c':
                        if (memcmp(name + 11, "lub/skin01.ftx", 15) == 0)
                            redirect = pak5BrokenPaths[3];
                        break;
                    case 'd':
                        if (memcmp(name + 11, "iamond/skin02.ftx", 18) == 0)
                            redirect = pak5BrokenPaths[4];
                        break;
                    case 'h':
                        if (memcmp(name + 11, "eart/skin04.ftx", 16) == 0)
                            redirect = pak5BrokenPaths[5];
                        break;
                    case 's':
                        if (memcmp(name + 11, "pade/skin03.ftx", 16) == 0)
                            redirect = pak5BrokenPaths[6];
                        break;
                }
            }
            break;
        case 'm':
            if (memcmp(name, "mock_turtle/m", 13) == 0)
            {
                if (memcmp(name + 13, "shell.ftx", 10) == 0)
                    redirect = pak5BrokenPaths[7];
                else if (memcmp(name + 13, "turt.ftx", 9) == 0)
                    redirect = pak5BrokenPaths[8];
            }
            break;
    }

    return FS_FOpenFileRead(redirect ? (char*)redirect : Source, a2, a3, a4);
}

// Capture save writes into the in-memory buffer instead of writing to disk
static size_t __cdecl FS_Write_Hook(const void* buffer, size_t length, int handle)
{
	if (isWritingSaveData && !isSaveBufferActive)
	{
		const char* name = (const char*)(FS_HANDLE_NAMES_ADDR + 124 * handle);
		size_t nameLen = strlen(name);
		if (nameLen >= 4 && _stricmp(name + nameLen - 4, ".sav") == 0)
		{
			isSaveBufferActive = true;
			saveBufferHandle = handle;
			saveBufferFile = ((FILE**)FS_HANDLE_TABLE_ADDR)[31 * handle];
			saveBuffer.clear();
			saveBuffer.reserve(2 * 1024 * 1024);
			saveBufferCursor = 0;
		}
	}

	if (isSaveBufferActive && handle == saveBufferHandle)
	{
		size_t end = saveBufferCursor + length;
		if (end > saveBuffer.size())
		{
			saveBuffer.resize(end, 0);
		}

		if (length)
		{
			memcpy(saveBuffer.data() + saveBufferCursor, buffer, length);
		}

		saveBufferCursor = end;
		return length;
	}

	return FS_Write(buffer, length, handle);
}

// Update the in-memory buffer cursor instead of seeking the real file
static int __cdecl FS_Seek_Hook(int handle, int offset, int origin)
{
	if (isSaveBufferActive && handle == saveBufferHandle)
	{
		__int64 newPos;
		switch (origin)
		{
			case 0: newPos = (__int64)saveBufferCursor + offset; break;
			case 1: newPos = (__int64)saveBuffer.size() + offset; break;
			case 2: newPos = offset; break;
			default: return -1;
		}
		if (newPos < 0) return -1;

		saveBufferCursor = (size_t)newPos;
		return 0;
	}

	return FS_Seek(handle, offset, origin);
}

// Replaces the call to 'unzGetCurrentFileInfo' in 'FS_LoadZipFile', where the file names are read in a buffer of 80 characters
static int __cdecl FS_LoadZipFile_unzGetCurrentFileInfo_Override(void* file, uint32_t* fileInfo, char* fileName, unsigned int fileNameBufferSize, void* extraField, unsigned int extraFieldBufferSize, char* comment, unsigned int commentBufferSize)
{
	int result = GameHelper::unzGetCurrentFileInfo(file, fileInfo, fileName, fileNameBufferSize, extraField, extraFieldBufferSize, comment, commentBufferSize);

	// 'size_filename' in 'unz_file_info'
	uint32_t fileNameLength = fileInfo[8];

	// A name that doesn't fit is copied without its null terminator, then lowercased and hashed past the end of the buffer
	if (result == 0 && fileNameBufferSize > 0 && fileNameLength >= fileNameBufferSize)
	{
		fileName[fileNameBufferSize - 1] = '\0';
	}

	return result;
}

// Reimplementation of 'sub_41D1E0' to fix free space reporting and ensure accurate target disk
static int __cdecl CheckDiskFreeSpace()
{
	unsigned __int64 freeBytesAvailable = 0;
	unsigned __int64 totalNumberOfBytes = 0;
	unsigned __int64 totalNumberOfFreeBytes = 0;

	if (GetDiskFreeSpaceExA(GetSavePath_Hook(), (PULARGE_INTEGER)&freeBytesAvailable, (PULARGE_INTEGER)&totalNumberOfBytes, (PULARGE_INTEGER)&totalNumberOfFreeBytes))
	{
		// Convert the available free bytes to KB
		unsigned __int64 freeSpaceInKB = freeBytesAvailable >> 10;

		// If the free space is >= 0x80000000, cap it at 0x7FFFFFFF instead of 0x80000000
		if (freeSpaceInKB >= 0x80000000)
		{
			freeSpaceInKB = 0x7FFFFFFF;
		}

		return (int)freeSpaceInKB;
	}

	// Return a default value if something goes wrong
	return 2048;
}

// Use the controller menus when the controller is used, and the keyboard/mouse menus when it's disconnected
static int __cdecl ReadControllerState_Hook()
{
	int isConnected = ReadControllerState();

	if (!isConnected)
	{
		MenuHelper::requestedMenuStyle = MenuStyle::PC;
	}
	else
	{
		const XINPUT_GAMEPAD& pad = ((XINPUT_STATE*)CONTROLLER_STATE_ADDR)->Gamepad;
		const int stickThreshold = 16384;

		bool isUsed = pad.wButtons || pad.bLeftTrigger > XINPUT_GAMEPAD_TRIGGER_THRESHOLD || pad.bRightTrigger > XINPUT_GAMEPAD_TRIGGER_THRESHOLD || abs(pad.sThumbLX) > stickThreshold || abs(pad.sThumbLY) > stickThreshold || abs(pad.sThumbRX) > stickThreshold || abs(pad.sThumbRY) > stickThreshold;
		if (isUsed)
		{
			MenuHelper::requestedMenuStyle = MenuHelper::GetControllerMenuStyle(UsePS3ControllerIcons);
			MenuHelper::mouseMoveDistance = 0;
		}
	}

	if (MenuHelper::UpdateMenuStyle())
	{
		isUsingControllerMenu = MenuHelper::currentMenuStyle != MenuStyle::PC;
	}

	return isConnected;
}

// Keep the cursor out of the controller menus, where Alice looks forward in the settings
static void __cdecl CL_GetMouseState_Hook(int* x, int* y, int* buttons)
{
	CL_GetMouseState(x, y, buttons);

	if (isUsingControllerMenu)
	{
		if (x) *x = 0;
		if (y) *y = static_cast<int>(currentHeight * (0.5f - 9.62f / 45.0f));
	}
}

// Use the keyboard/mouse menus when the mouse is moved in the menus
static int __cdecl CL_MouseEvent_Hook(int dx, int dy, int time)
{
	if (MenuHelper::requestedMenuStyle != MenuStyle::PC && MemoryHelper::ReadMemory<int>(IN_GUIMOUSE))
	{
		// Ignore small accidental moves
		ULONGLONG now = GetTickCount64();
		if (now - MenuHelper::lastMouseMoveTime > 500) MenuHelper::mouseMoveDistance = 0;

		MenuHelper::lastMouseMoveTime = now;
		MenuHelper::mouseMoveDistance += abs(dx) + abs(dy);

		if (MenuHelper::mouseMoveDistance >= 16)
		{
			MenuHelper::requestedMenuStyle = MenuStyle::PC;
		}
	}

	return CL_MouseEvent(dx, dy, time);
}

// Return the version of the menu matching the device used last
static int __fastcall MenuManager_FindMenu_Hook(int thisPtr, int, void* name)
{
	int menu = MenuManager_FindMenu(thisPtr, name);
	int styleMenu = MenuHelper::GetMenuForStyle(menu, MenuHelper::currentMenuStyle);

	return styleMenu ? styleMenu : menu;
}

// Initialize the cvars used for the VorpalFix menu
static int __cdecl R_Register_Hook()
{
	// Current game language
	int lang = MemoryHelper::ReadMemory<int>(CURRENT_LANG);

	VF_LANGUAGE_PTR = Cvar_Set("vf_language", StringHelper::IntegerToCString(lang), 0);
	VF_REMASTERED_MODELS_PTR = Cvar_Set("vf_remastered_models", StringHelper::BoolToCString(!DisableRemasteredModels), 0);
	VF_UI_GYRO_AIM_PTR = Cvar_Set("vf_gyro_aim", StringHelper::BoolToCString(GyroEnabled), 0);
	VF_UI_CONSOLE_HUD_PTR = Cvar_Set("vf_ui_console_hud", StringHelper::BoolToCString(ConsolePortHUD), 0);
	VF_UI_LETTERBOX_PTR = Cvar_Set("vf_ui_letterbox", StringHelper::BoolToCString(!DisableLetterbox), 0);
	VF_MSAA_PTR = Cvar_Set("vf_r_multisamples", StringHelper::IntegerToCString(MultiSampleAntiAliasing), 0);
	VF_R_EXT_MAX_ANISOTROPY_PTR = Cvar_Set("vf_r_ext_max_anisotropy", StringHelper::FloatToCString(MaxAnisotropy), 0);

	// We only need to do that once
	MH_DisableHook((void*)0x46E0D0);
	return R_Register();
}

// Scale the rectangle of the 'Press Any Key' picture
static int __fastcall UIWidget_setFrame_Hook(int thisPtr, int, int a2)
{
	if (inAutoCenterLayout && isWiderThan4By3)
	{
		float origX = *(float*)(a2 + 0);
		float origW = *(float*)(a2 + 8);
		float newW = origW * scaleFactor;

		*(float*)(a2 + 0) = origX + (origW - newW) * 0.5f;
		*(float*)(a2 + 8) = newW;
	}

	return UIWidget_setFrame(thisPtr, a2);
}

// Hook of the function used by the "ui_setcvars" command, used to save the VorpalFix menu settings to the INI
static DWORD __fastcall MenuManager_SaveCVars_Hook(DWORD* thisPtr, int*, char* group_name)
{
	// Apply the changes
	if (strcmp(group_name, "group_vf") == 0)
	{
		bool shouldVidRestart = false;

		// LanguageId - Need a restart
		int languageId = GameHelper::GetCvarInteger(VF_LANGUAGE_PTR);
		IniHelper::iniReader["General"]["LanguageId"] = StringHelper::IntegerToCString(languageId);

		// DisableRemasteredModels - Need a restart
		bool isRemasteredModelsEnabled = GameHelper::GetCvarInteger(VF_REMASTERED_MODELS_PTR);
		IniHelper::iniReader["General"]["DisableRemasteredModels"] = StringHelper::IntegerToCString(!isRemasteredModelsEnabled);

		// GyroEnabled
		GyroEnabled = GameHelper::GetCvarInteger(VF_UI_GYRO_AIM_PTR);
		IniHelper::iniReader["Input"]["GyroEnabled"] = StringHelper::IntegerToCString(GyroEnabled);
		ControllerHelper::SetGyroEnabled(GyroEnabled);

		// ConsolePortHUD
		ConsolePortHUD = GameHelper::GetCvarInteger(VF_UI_CONSOLE_HUD_PTR);
		IniHelper::iniReader["Display"]["ConsolePortHUD"] = StringHelper::IntegerToCString(ConsolePortHUD);

		// DisableLetterbox
		bool isLetterboxEnabled = GameHelper::GetCvarInteger(VF_UI_LETTERBOX_PTR);
		IniHelper::iniReader["Display"]["DisableLetterbox"] = StringHelper::IntegerToCString(!isLetterboxEnabled);
		DisableLetterbox = !isLetterboxEnabled;

		// MultiSampleAntiAliasing
		int msaa = GameHelper::GetCvarInteger(VF_MSAA_PTR);
		IniHelper::iniReader["Graphics"]["MultiSampleAntiAliasing"] = StringHelper::IntegerToCString(msaa);

		if (msaa != MultiSampleAntiAliasing)
		{
			MultiSampleAntiAliasing = msaa;
			shouldVidRestart = true;
		}

		// MaxAnisotropy
		float maxAnisotropy = GameHelper::GetCvarFloat(VF_R_EXT_MAX_ANISOTROPY_PTR);
		IniHelper::iniReader["Graphics"]["MaxAnisotropy"] = StringHelper::FloatToCString(maxAnisotropy);

		if (maxAnisotropy != MaxAnisotropy)
		{
			MaxAnisotropy = maxAnisotropy;
			isAnisotropyRetrieved = false;
			shouldVidRestart = true;
		}

		// Execute vid_restart once if either MultiSampleAntiAliasing or MaxAnisotropy changed
		if (shouldVidRestart)
		{
			GameHelper::CL_Vid_Restart_f();
		}

		// Update the INI
		IniHelper::Save();
	}

	return MenuManager_SaveCVars(thisPtr, group_name);
}

// Dynamically populate the FPS list based on the current monitor's supported refresh rates
static void __fastcall UIWidget_AddItem_Hook(DWORD* thisp, int, void** a2, void** a3)
{
	const char* name = GameHelper::GetWidgetName(thisp);

	// The game fills the resolution list of one settings menu, also fill the ones of the other controller styles
	if (name && strcmp(name, "r_mode") == 0)
	{
		MenuHelper::AddItemToMenuVariants(thisp, name, a2, a3, UIWidget_AddItem);
	}

	if (name && strcmp(name, "com_maxfps") == 0)
	{
		// Each version of the settings menu has its own list, fill it when it's still empty
		if (GameHelper::GetWidgetItemCount(thisp) == 0)
		{
			std::vector<DWORD> rates;

			DEVMODEA dm = {};
			dm.dmSize = sizeof(dm);

			for (DWORD i = 0; EnumDisplaySettingsA(NULL, i, &dm); i++)
			{
				if (dm.dmDisplayFrequency >= 60)
				{
					rates.push_back(dm.dmDisplayFrequency);
				}
			}

			DWORD maxRate = rates.empty() ? 0 : *std::max_element(rates.begin(), rates.end());

			// Ensure 60 and 85 are always available if within the monitor's range
			for (DWORD required : { 60u, 85u })
			{
				if (required <= maxRate)
				{
					rates.push_back(required);
				}
			}

			// Ensure 500 FPS is pickable if the monitor supports rates that high
			if (maxRate >= 500)
			{
				rates.push_back(500);
			}

			// Cap at 500 FPS, sort ascending and remove the duplicates
			std::erase_if(rates, [](DWORD rate) { return rate > 500; });
			std::sort(rates.begin(), rates.end());
			rates.erase(std::unique(rates.begin(), rates.end()), rates.end());

			// Add each rate as a list item (value + label)
			for (DWORD rate : rates)
			{
				char valueStr[32], labelStr[64];
				sprintf_s(valueStr, "%d", rate);
				sprintf_s(labelStr, "%d FPS", rate);

				void* valueObj = nullptr;
				void* labelObj = nullptr;
				GameHelper::CreateString(&valueObj, valueStr);
				GameHelper::CreateString(&labelObj, labelStr);

				UIWidget_AddItem(thisp, (void**)valueObj, (void**)labelObj);
			}
		}

		// Skip original script items for this widget
		return;
	}

	if (name && strcmp(name, "vf_r_multisamples") == 0)
	{
		UIWidget_AddItem(thisp, a2, a3);

		// Script adds 4 items (0, 2, 4, 8), after the 4th, inject 16x if the GPU supports it
		if (GameHelper::GetWidgetItemCount(thisp) == 4)
		{
			GLint maxSamples = 0;
			glGetIntegerv(GL_MAX_SAMPLES, &maxSamples);
			if (maxSamples >= 16)
			{
				void* valueObj = nullptr;
				void* labelObj = nullptr;
				GameHelper::CreateString(&valueObj, "16");
				GameHelper::CreateString(&labelObj, "16x MSAA");
				UIWidget_AddItem(thisp, (void**)valueObj, (void**)labelObj);
			}
		}

		return;
	}

	UIWidget_AddItem(thisp, a2, a3);
}

// Function executed during the unzipping phase to check for specific file presence
static BYTE __cdecl Str_To_Lower_Hook(char* Buffer)
{
	// Check if using the original 'pak5_mod.pk3' with broken paths
	if (!isUsingBrokenPak5 && FixPak5 && _stricmp(Buffer, pak5BrokenPaths[0]) == 0)
	{
		HookHelper::ApplyHook((void*)0x41A590, &FS_FOpenFileRead_Hook, (LPVOID*)&FS_FOpenFileRead);
		isUsingBrokenPak5 = true;
	}

	// Check if 'pak7_VorpalFix_menu.pk3' is used
	if (!isVFMenuUsed && _stricmp(Buffer, "ui/control/vf_options.tga") == 0)
	{
		HookHelper::ApplyHook((void*)0x46E0D0, &R_Register_Hook, (LPVOID*)&R_Register);
		HookHelper::ApplyHook((void*)0x4B9FD0, &MenuManager_SaveCVars_Hook, (LPVOID*)&MenuManager_SaveCVars);
		isVFMenuUsed = true;

		// Already hooked if 'EnableControllerIcons' is used
		if (!EnableControllerIcons)
		{
			HookHelper::ApplyHook((void*)0x4C4850, &UIWidget_AddItem_Hook, (LPVOID*)&UIWidget_AddItem);
		}
	}

	// Disable this hook, nothing else to check
	if (_stricmp(Buffer, "opengl32") == 0)
	{
		MH_DisableHook((void*)0x4256E0);
	}

	return Str_To_Lower(Buffer);
}

// Toggle save buffering on/off around the save operation
static bool __cdecl SV_ArchiveLevelFile_Hook(bool loading)
{
	if (!loading)
	{
		isWritingSaveData = true;
		bool result = SV_ArchiveLevelFile(loading);
		isWritingSaveData = false;
		return result;
	}

	return SV_ArchiveLevelFile(loading);
}

static int __cdecl SV_InitGameProgs_Hook()
{
	// Load the game's DLL
	int result = SV_InitGameProgs();

	// Get handle to "fgamex86.dll" if loaded
	HMODULE gameApiDll = *(HMODULE*)GAME_API_MODULE_ADDR;

	// If DLL is loaded, get its base address and do the patching
	if (gameApiDll)
	{
		DWORD gameApiBaseAddress = (DWORD)gameApiDll;

		if (FixPusherOvershoot)
		{
			HookHelper::ApplyHookReplaceable((void*)(gameApiBaseAddress + 0x774F0), &GPhysics_Pusher_Hook, reinterpret_cast<LPVOID*>(&GPhysics_Pusher));
		}

		if (FixFrozenCameraRotation)
		{
			// When Alice’s prop tags are full, the freeze-cinematic bullet cam can’t attach,
			// causing the view to fall back to the world origin. Let only the bullet cam bind
			// when full (no slot, no count bump), then relink it to her every frame.

			static uint32_t s_bulletcam = 0;

			const uintptr_t caveGuard = CODE_CAVE_PHANTASM;   // 23
			const uintptr_t caveGate = caveGuard + 23;        // 17
			const uintptr_t caveCamidA = caveGate + 17;       // 17
			const uintptr_t caveCamidB = caveCamidA + 17;     // 17
			const uintptr_t caveRefresh = caveCamidB + 17;    // 16
			const uintptr_t caveRefresh2 = caveRefresh + 16;  // 16

			// Slot store guard: skip the store + count bump when there's no free slot (edi == 8)
			unsigned char code[] = 
			{
				0x83, 0xFF, 0x08,                          // cmp edi, 8
				0x7D, 0x0D,                                // jge+0x0D
				0x89, 0x8C, 0xBB, 0x0C, 0x01, 0x00, 0x00,  // mov [ebx+edi*4+10Ch], ecx
				0xFF, 0x83, 0x08, 0x01, 0x00, 0x00,        // inc dword ptr [ebx+108h]
				0xE9, 0x00, 0x00, 0x00, 0x00               // jmp+0x6C1EB
			};

			*(uint32_t*)(code + 19) = (gameApiBaseAddress + 0x6C1EB) - (caveGuard + sizeof(code));
			MemoryHelper::WriteMemoryRaw(caveGuard, code, sizeof(code));
			MemoryHelper::MakeJMP(gameApiBaseAddress + 0x6C1DE, caveGuard);
			MemoryHelper::MakeNOP(gameApiBaseAddress + 0x6C1DE + 5, 2);

			// Cap gate: when the array is full only the bullet cam takes the bind path, the rest return 0
			unsigned char gate[] = 
			{
				0x3B, 0x35, 0x00, 0x00, 0x00, 0x00,        // cmp esi, [s_bulletcam]
				0x0F, 0x85, 0x00, 0x00, 0x00, 0x00,        // jne+0x6C236 (stock return 0)
				0xE9, 0x00, 0x00, 0x00, 0x00               // jmp+0x6C1AB (bind path)
			};

			*(uint32_t*)(gate + 2) = (uint32_t)(uintptr_t)&s_bulletcam;
			*(uint32_t*)(gate + 8) = (gameApiBaseAddress + 0x6C236) - (caveGate + 12);
			*(uint32_t*)(gate + 13) = (gameApiBaseAddress + 0x6C1AB) - (caveGate + 17);
			MemoryHelper::WriteMemoryRaw(caveGate, gate, sizeof(gate));

			// Route the "array full" jge into the gate
			MemoryHelper::WriteMemory<uint32_t>(gameApiBaseAddress + 0x6C1A7, (uint32_t)(caveGate - (gameApiBaseAddress + 0x6C1AB)));

			// Stamp the cam pointer at its two attach call sites
			unsigned char camidA[] = 
			{
				0x8B, 0x8D, 0x18, 0x04, 0x00, 0x00,        // mov ecx, [ebp+418h]
				0x89, 0x0D, 0x00, 0x00, 0x00, 0x00,        // mov [s_bulletcam], ecx
				0xE9, 0x00, 0x00, 0x00, 0x00               // jmp+0xB8DB6
			};

			*(uint32_t*)(camidA + 8) = (uint32_t)(uintptr_t)&s_bulletcam;
			*(uint32_t*)(camidA + 13) = (gameApiBaseAddress + 0xB8DB6) - (caveCamidA + 17);
			MemoryHelper::WriteMemoryRaw(caveCamidA, camidA, sizeof(camidA));
			MemoryHelper::MakeJMP(gameApiBaseAddress + 0xB8DB0, caveCamidA);
			MemoryHelper::MakeNOP(gameApiBaseAddress + 0xB8DB0 + 5, 1);

			unsigned char camidB[] = 
			{
				0x8B, 0x8D, 0x18, 0x04, 0x00, 0x00,        // mov ecx, [ebp+418h]
				0x89, 0x0D, 0x00, 0x00, 0x00, 0x00,        // mov [s_bulletcam], ecx
				0xE9, 0x00, 0x00, 0x00, 0x00               // jmp+0xB9575
			};

			*(uint32_t*)(camidB + 8) = (uint32_t)(uintptr_t)&s_bulletcam;
			*(uint32_t*)(camidB + 13) = (gameApiBaseAddress + 0xB9575) - (caveCamidB + 17);
			MemoryHelper::WriteMemoryRaw(caveCamidB, camidB, sizeof(camidB));
			MemoryHelper::MakeJMP(gameApiBaseAddress + 0xB956F, caveCamidB);
			MemoryHelper::MakeNOP(gameApiBaseAddress + 0xB956F + 5, 1);

			// Relink the slot-less cam from its bind each frame the cinematic runs
			unsigned char refresh[] = 
			{
				0x8B, 0x8D, 0x18, 0x04, 0x00, 0x00,        // mov ecx, [ebp+418h]
				0x8B, 0x01,                                // mov eax, [ecx]
				0xFF, 0x50, 0x24,                          // call dword ptr [eax+24h]
				0xE9, 0x00, 0x00, 0x00, 0x00               // jmp+0xB95D4
			};

			*(uint32_t*)(refresh + 12) = (gameApiBaseAddress + 0xB95D4) - (caveRefresh + sizeof(refresh));
			MemoryHelper::WriteMemoryRaw(caveRefresh, refresh, sizeof(refresh));
			MemoryHelper::WriteMemory<uint32_t>(gameApiBaseAddress + 0xB94E3, (uint32_t)(caveRefresh - (gameApiBaseAddress + 0xB94E7)));

			// Same relink on the mode-entry frame so a repeat beam doesn't flash the old spot
			unsigned char refresh2[] = 
			{
				0x8B, 0x8D, 0x18, 0x04, 0x00, 0x00,        // mov ecx, [ebp+418h]
				0x8B, 0x01,                                // mov eax, [ecx]
				0xFF, 0x50, 0x24,                          // call dword ptr [eax+24h]
				0xE9, 0x00, 0x00, 0x00, 0x00               // jmp+0xB8DBB
			};

			*(uint32_t*)(refresh2 + 12) = (gameApiBaseAddress + 0xB8DBB) - (caveRefresh2 + sizeof(refresh2));
			MemoryHelper::WriteMemoryRaw(caveRefresh2, refresh2, sizeof(refresh2));
			MemoryHelper::WriteMemory<uint32_t>(gameApiBaseAddress + 0xB8D28, (uint32_t)(caveRefresh2 - (gameApiBaseAddress + 0xB8D2C)));
		}
	}

	return result;
}

// Function used to open and load the pk3 files
static void* __cdecl unzOpen_Hook(const char* FileName)
{
	if (FileName)
	{
		constexpr const char target[] = "pak5_mod.pk3";
		constexpr size_t targetLen = sizeof(target) - 1;

		size_t len = strlen(FileName);
		if (len >= targetLen)
		{
			const char* suffix = FileName + len - targetLen;
			bool isWholeName = (suffix == FileName) || suffix[-1] == '\\' || suffix[-1] == '/';

			if (isWholeName && strcmp(suffix, target) == 0)
			{
				FileName = "";
				MH_DisableHook((void*)0x43E030);
			}
		}
	}

	return unzOpen(FileName);
}

// Adjust the HUD position and scaling for non-4:3 aspect ratios
static int __cdecl CL_Draw3DModel_Hook(float x_position, float y_position, float resolution_width, float resolution_height, int a5, float* a6, float* a7, float* a8, int a9, const char* a10, __int16 a11, float* a12, float* a13, float a14, float a15, int a16)
{
	if (isWiderThan4By3)
	{
		if (FixStretchedHUD)
		{
			// Step 1: Unstretch HUD
			float hud_object_x_position = (x_position * 640.0f) / resolution_width;
			resolution_width *= scaleFactor; // Adjust width to maintain aspect ratio

			// Step 2: 4:3 Position
			x_position = currentWidth / 640.0f * hud_object_x_position;
			x_position = (x_position - currentWidth / 2.0f) * scaleFactor + currentWidth / 2.0f;

			// Step 3: Center the HUD horizontally by adjusting for the width difference between 4:3 and the current aspect ratio
			if (hud_object_x_position > 0) // Elements on the right side
			{
				x_position += widthDifference;
			}
			else if (hud_object_x_position < 0) // Elements on the left side
			{
				x_position -= widthDifference;
			}
		}

		if (ConsolePortHUD)
		{
			if (x_position < 0)
			{
				x_position += currentWidth / consoleHudAdjustmentDivisor;
			}
			else if (x_position > 0)
			{
				x_position -= currentWidth / consoleHudAdjustmentDivisor;
			}

			y_position -= currentHeight / 10.0f;
		}
	}

	return CL_Draw3DModel(x_position, y_position, resolution_width, resolution_height, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16);
}

// Hook of the function used by the "loadgame" and "savegame" commands, to determine if those can be used
static int __cdecl GetIntroStage_Hook()
{
	// Don't add a delay when loading a save from the UI
	if (isLoadingSaveFromMenuButton)
	{
		isLoadingSaveFromMenuButton = false;
		return GetIntroStage();
	}

	// Loading a quicksave while the menu is transitioning can cause issues
	if (FixMenuTransitionTiming && GameHelper::IsMenuLocked())
	{
		return 0;
	}

	if (!UseConsoleTitleScreen || isMainMenuShown)
	{
		return GetIntroStage();
	}
	else
	{
		// Block loadgame/savegame commands on the title screen
		return 0;
	}
}

// Check if we are on the loading screen to tell if we should scale the font
static void __cdecl UI_DrawLoadingIndicator_Hook(int a1, float a2, float a3, float a4, float a5)
{
	mustScaleFont = true;
	UI_DrawLoadingIndicator(a1, a2, a3, a4, a5);
	mustScaleFont = false;
}

// Hook of the "pushmenu" command
static int __cdecl PushMenu_Hook(const char* menu_name)
{
	if (FixMenuTransitionTiming && strcmp(menu_name, "newgame") == 0)
	{
		// Clicking too fast and one time on any difficulty won't remove the menu from the FMV, add a delay
		MemoryHelper::WriteMemory<int>(UI_WAIT_TIMER, 1200, false);
	}

	// Override the main menu with the title screen
	if (!isTitleBgSet && UseConsoleTitleScreen && strcmp(menu_name, "main") == 0)
	{
		// Don't show the title screen if the game has already started
		int start_state = MemoryHelper::ReadMemory<int>(INTRO_STAGE_ADDR);
		if (start_state == 4 || start_state == 6 || start_state == 100)
		{
			isTitleBgSet = true;
			return PushMenu("title");
		}
		else
		{
			// Skipped
			isTitleBgSet = true;
			return PushMenu(menu_name);
		}
	}
	else
	{
		return PushMenu(menu_name);
	}
}

// Hook of the "forcemenu" command
static int __cdecl ForceMenu_Hook(const char* menu_name)
{
	// Check if the start screen is skipped
	if (MemoryHelper::ReadMemory<int>(INTRO_STAGE_ADDR) == 1)
	{
		UseConsoleTitleScreen = false;
	}

	return ForceMenu(menu_name);
}

// Hook of the function used to trigger the main menu when 'Escape' is pressed
static void __cdecl UI_MenuEscape_Hook(int a1)
{
	if (isMainMenuShown)
	{
		// We no longer need this hook
		MH_DisableHook((void*)0x44C4F0);
		UI_MenuEscape(a1);
	}
	else
	{
		// Hack to force the main menu when on the title screen, otherwise black screen
		PushMenu_Hook("main");
	}
}

// Adjust the vertical alignment of the text in the dialog box for two-line messages
static void __fastcall AliceDialogText_Draw_Hook(int thisPtr, int*)
{
	// Hide dialog box when still in menu
	if (!GameHelper::IsMenuLocked())
	{
		// Adjust vertical position for 2-line messages (4 -> 3)
		if (*(DWORD*)(thisPtr + 0x1D8) == 4)
		{
			*(DWORD*)(thisPtr + 0x1D8) = 3;
		}

		mustSkipPicScaling = true;
		AliceDialogText_Draw(thisPtr);
		mustSkipPicScaling = false;
	}
}

// Hook function to set 'isLoadingSaveFromMenuButton' to true
static void __fastcall UIFAKKLoadGameClass_LoadGame_Hook(DWORD* thisPtr, int*, int a2)
{
	isLoadingSaveFromMenuButton = true;
	UIFAKKLoadGameClass_LoadGame(thisPtr, a2);
}

// Do not scale pictures that are supposed to use the full screen during gameplay
static int __fastcall View3D_DrawFades_Hook(int thisPtr, int)
{
	mustSkipPicScaling = true;
	int ret = View3D_DrawFades(thisPtr);
	mustSkipPicScaling = false;
	return ret;
}

// Hook function used to load the localization pk3 file
static const char* __cdecl LoadLocalizationFile_Hook()
{
	if (!hasLookedForLocalizationFiles)
	{
		int lang = MemoryHelper::ReadMemory<int>(CURRENT_LANG);

		std::string searchPath = "";
		switch (lang)
		{
			case 1: searchPath = "base/loc/DEU/"; break;
			case 2: searchPath = "base/loc/FRA/"; break;
			case 3: searchPath = "base/loc/ESN/"; break;
			default: searchPath = "base/loc/INT/"; break;
		}

		// Get *.pk3 inside "base/loc/<lang>/"
		pk3LocFiles = SystemHelper::GetLocPk3Files(searchPath);

		// Get the number of files to load
		localizationFilesToLoad = pk3LocFiles.size();

		// Loop back to this function if we got more than one file to load
		if (localizationFilesToLoad > 0)
		{
			// Fix stack pointer after the CALL
			uint8_t opCodeArray[] = { 0x83, 0xEC, 0x0C };
			MemoryHelper::WriteMemoryRaw(0x41CB4B, opCodeArray, sizeof(opCodeArray));

			// Loop back to 4615F0 for every files
			MemoryHelper::MakeCALL(0x41CB4E, 0x41CB32);
		}

		// Load the original localization file
		hasLookedForLocalizationFiles = true;
		return LoadLocalizationFile();
	}

	// If we still have files to load
	if (localizationFilesToLoad > 0)
	{
		int currentIndex = pk3LocFiles.size() - localizationFilesToLoad;
		localizationFilesToLoad--;

		if (localizationFilesToLoad == 0)
		{
			// No more files, restore original instructions
			uint8_t opCodeArray[] = { 0x33, 0xFF, 0x39, 0x7C, 0x24, 0x0C, 0x7E, 0x3F };
			MemoryHelper::WriteMemoryRaw(0x41CB4B, opCodeArray, sizeof(opCodeArray));
		}

		// Return the file path
		return pk3LocFiles[currentIndex].c_str();
	}

	return LoadLocalizationFile();
}

// Release cursor clip/capture when game window is not in focus
static int __cdecl IN_ActivateWin32Mouse_Hook()
{
	if (GetForegroundWindow() != MemoryHelper::ReadMemory<HWND>(MAIN_WINDOW_HWND))
	{
		if (!cursorReleased)
		{
			ClipCursor(nullptr);
			ReleaseCapture();
			while (ShowCursor(TRUE) < 0);
			cursorReleased = true;
		}

		MemoryHelper::WriteMemory<int>(MOUSE_ACTIVE_ADDR, 0);
		return 0;
	}

	cursorReleased = false;
	return IN_ActivateWin32Mouse();
}

// Prevent cursor lock when game window is not in focus
static int* __cdecl IN_Win32Mouse_Hook(DWORD* a1, int* a2)
{
	if (GetForegroundWindow() != MemoryHelper::ReadMemory<HWND>(MAIN_WINDOW_HWND))
	{
		*a1 = 0;
		*a2 = 0;
		return a2;
	}

	return IN_Win32Mouse(a1, a2);
}

// Hook of the function used to parse the controller state, add some more features
static MMRESULT __cdecl UpdateControllerState_Hook()
{
	WORD xinput_state = ((XINPUT_STATE*)CONTROLLER_STATE_ADDR)->Gamepad.wButtons;

	// Center view on right stick press
	bool isRightStickPressed = (xinput_state & XINPUT_GAMEPAD_RIGHT_THUMB) != 0;
	if (isRightStickPressed && !wasRightStickPressed)
	{
		GameHelper::IN_CenterView();
	}
	wasRightStickPressed = isRightStickPressed;

	// Save current weapon to d-pad
	if (xinput_state & XINPUT_GAMEPAD_LEFT_THUMB)
	{
		isHoldingLeftStick = true;

		int slot = -1;
		switch (xinput_state & (XINPUT_GAMEPAD_DPAD_UP | XINPUT_GAMEPAD_DPAD_DOWN | XINPUT_GAMEPAD_DPAD_LEFT | XINPUT_GAMEPAD_DPAD_RIGHT))
		{
			case XINPUT_GAMEPAD_DPAD_UP: slot = 0; break;
			case XINPUT_GAMEPAD_DPAD_DOWN: slot = 1; break;
			case XINPUT_GAMEPAD_DPAD_LEFT: slot = 2; break;
			case XINPUT_GAMEPAD_DPAD_RIGHT: slot = 3; break;
		}

		if (slot != -1)
		{
			int currentWeaponId = MemoryHelper::ReadMemory<int>(CURRENT_WEAPON_ID);
			if (currentWeaponId != -1 && lastWeaponIdPerDpad[slot] != currentWeaponId)
			{
				static const int dpadKeyIds[4] = 
				{
					GameHelper::Key_StringToKeynum("JOY5"),
					GameHelper::Key_StringToKeynum("JOY7"),
					GameHelper::Key_StringToKeynum("JOY8"),
					GameHelper::Key_StringToKeynum("JOY6"),
				};

				auto [it, inserted] = weaponCommandCache.try_emplace(currentWeaponId);
				if (inserted)
				{
					it->second = "use ";
					it->second += GameHelper::CL_GetInvItemName(currentWeaponId);
				}

				Bind(dpadKeyIds[slot], const_cast<char*>(it->second.c_str()));
				lastWeaponIdPerDpad[slot] = currentWeaponId;
			}
		}
	}
	else
	{
		isHoldingLeftStick = false;
	}

	const WORD QUICK_LOAD_COMBO = XINPUT_GAMEPAD_RIGHT_THUMB | XINPUT_GAMEPAD_A;
	const WORD QUICK_SAVE_COMBO = XINPUT_GAMEPAD_RIGHT_THUMB | XINPUT_GAMEPAD_B;

	const bool quickLoad = (xinput_state & QUICK_LOAD_COMBO) == QUICK_LOAD_COMBO;
	const bool quickSave = (xinput_state & QUICK_SAVE_COMBO) == QUICK_SAVE_COMBO;

	if (quickLoad || quickSave)
	{
		static auto lastQuickActionTime = std::chrono::steady_clock::now() - std::chrono::seconds(1);

		const auto now = std::chrono::steady_clock::now();

		if (now - lastQuickActionTime >= std::chrono::seconds(1))
		{
			CallCmd(quickLoad ? "loadgame quicksave\n" : "savegame quicksave\n", 0);
			lastQuickActionTime = now;
		}
	}

	return UpdateControllerState();
}

static int __stdcall lpfnWndProc_MSG_Hook(HWND hWnd, UINT Msg, int wParam, LPARAM lParam)
{
	// Use the keyboard/mouse menus when a key or a mouse button is pressed
	if (EnableControllerIcons && (Msg == WM_KEYDOWN || Msg == WM_SYSKEYDOWN || Msg == WM_LBUTTONDOWN || Msg == WM_RBUTTONDOWN || Msg == WM_MBUTTONDOWN || Msg == WM_XBUTTONDOWN || Msg == WM_MOUSEWHEEL))
	{
		MenuHelper::requestedMenuStyle = MenuStyle::PC;
	}

	// Alt+F4
	if (EnableAltF4Close && Msg == WM_SYSKEYDOWN && wParam == VK_F4)
	{
		Msg = WM_CLOSE;
	}

	// Raw Input
	if (isRawInputRegistered && Msg == WM_INPUT)
	{
		if (!MemoryHelper::ReadMemory<int>(IN_GUIMOUSE))
		{
			UINT dwSize = sizeof(RAWINPUT);
			BYTE buffer[sizeof(RAWINPUT)]{};

			if (GetRawInputData((HRAWINPUT)lParam, RID_INPUT, buffer, &dwSize, sizeof(RAWINPUTHEADER)) != (UINT)-1)
			{
				RAWINPUT* raw = (RAWINPUT*)buffer;
				if (raw->header.dwType == RIM_TYPEMOUSE && (raw->data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE) == 0)
				{
					rawMouseDeltaX += raw->data.mouse.lLastX;
					rawMouseDeltaY += raw->data.mouse.lLastY;
				}
			}
		}
	}

	// Mouse4/Mouse5
	if (EnableMouse45 && (Msg == WM_XBUTTONDOWN || Msg == WM_XBUTTONUP))
	{
		int key = 0;
		switch (HIWORD(wParam))
		{
			case XBUTTON1: key = 181; break; // Mouse 4
			case XBUTTON2: key = 182; break; // Mouse 5
		}

		if (key)
		{
			GameHelper::Sys_QueEvent(MemoryHelper::ReadMemory<int>(SYS_EVENT_TIME), 1, key, Msg == WM_XBUTTONDOWN ? 1 : 0, 0, nullptr);
		}

		return TRUE;
	}

	// Mouse Wheel
	if (FixMouseWheel && Msg == WM_MOUSEWHEEL)
	{
		int delta = GET_WHEEL_DELTA_WPARAM(wParam);

		// Drop what is left from scrolling in the other direction
		if ((delta > 0) != (mouseWheelDelta > 0))
		{
			mouseWheelDelta = 0;
		}

		// The game queued one wheel event per message whatever the distance scrolled, queue one per notch instead
		mouseWheelDelta += delta;
		int notches = mouseWheelDelta / WHEEL_DELTA;
		mouseWheelDelta -= notches * WHEEL_DELTA;

		int key = notches > 0 ? 184 : 183; // MWHEELUP / MWHEELDOWN
		int eventTime = MemoryHelper::ReadMemory<int>(SYS_EVENT_TIME);

		for (int i = 0; i < abs(notches); i++)
		{
			GameHelper::Sys_QueEvent(eventTime, 1, key, 1, 0, nullptr);
			GameHelper::Sys_QueEvent(eventTime, 1, key, 0, 0, nullptr);
		}

		return 0;
	}

	// The window class fills the window with a grey brush before the game draws its first frame over it
	if (FixWindowBackgroundFlash && Msg == WM_ERASEBKGND)
	{
		return TRUE;
	}

	return lpfnWndProc_MSG(hWnd, Msg, wParam, lParam);
}

// Hook for the function that takes a screenshot for the saved snapshot, ensuring it is captured as if the game is running in a 4:3 aspect ratio
static int __cdecl R_SepiaScreenShot_Hook(int a1, int a2, int a3)
{
	if (isWiderThan4By3)
	{
		// Tell glReadPixels_Hook to update the x position to simulate a 4:3 screenshot
		isTakingSaveScreenshot = true;
	}

	return R_SepiaScreenShot(a1, a2, a3);
}

// Used during OpenGL refresh
static int __cdecl GLW_CreatePFD_Hook(void* pPFD, unsigned __int8 colorbits, char depthbits, unsigned __int8 stencilbits, int stereo)
{
	// Resolution updated, cache the new variables
	currentWidth = MemoryHelper::ReadMemory<int>(CURRENT_WIDTH_ADDR);
	currentHeight = MemoryHelper::ReadMemory<int>(CURRENT_HEIGHT_ADDR);
	currentAspectRatio = static_cast<float>(currentWidth) / static_cast<float>(currentHeight);
	isWiderThan4By3 = currentAspectRatio > ASPECT_RATIO_4_3;
	refreshFOV = true;

	if (isWiderThan4By3)
	{
		scaledWidth = currentHeight * ASPECT_RATIO_4_3;
		scaleFactor = scaledWidth / currentWidth;
		widthDifference = ((currentWidth - scaledWidth) / 2.0f);
		consoleHudAdjustmentDivisor = 17.0f * (16.0f / 9.0f) / currentAspectRatio;
	}

	// If we are going to update how the width is read during a save screenshot
	if (FixStretchedMenu || FixSaveScreenshotBufferOverflow)
	{
		int screenshotWidth = (FixStretchedMenu && isWiderThan4By3) ? static_cast<int>(scaledWidth) : currentWidth;

		// Check if screenshotWidth is not a multiple of 4
		if (FixSaveScreenshotBufferOverflow && screenshotWidth % 4 != 0)
		{
			// Adjust the width to be the largest multiple of 4 less than currentWidth
			screenshotWidth = screenshotWidth - (screenshotWidth % 4);
		}

		// Write the new width to a safe location
		MemoryHelper::WriteMemory<int>(CODE_CAVE_WIDTH, screenshotWidth);

		// Redirect the width read by sub_46D280 to the safe width
		MemoryHelper::WriteMemory<int>(0x46D28B, CODE_CAVE_WIDTH);
		MemoryHelper::WriteMemory<int>(0x46D307, CODE_CAVE_WIDTH);
		MemoryHelper::WriteMemory<int>(0x46D321, CODE_CAVE_WIDTH);
		MemoryHelper::WriteMemory<int>(0x46D3B7, CODE_CAVE_WIDTH);
	}

	// Skip console title screen for aspect ratios greater than 21:9 
	if (UseConsoleTitleScreen && currentAspectRatio > 2.0f)
	{
		UseConsoleTitleScreen = false;
	}

	return GLW_CreatePFD(pPFD, colorbits, depthbits, stencilbits, stereo);
}

// Selects an MSAA pixel format before creating the OpenGL context
static int GLW_MakeContext()
{
	PIXELFORMATDESCRIPTOR* pPFD = (PIXELFORMATDESCRIPTOR*)GL_PIXEL_FORMAT_DESCRIPTOR_ADDR;

	HDC hDC = *(HDC*)GL_HDC_ADDR;
	int* pPixelFormatSet = (int*)GL_PIXEL_FORMAT_SET_ADDR;
	HGLRC* pHGLRC = (HGLRC*)GL_HGLRC_ADDR;

	if (!*pPixelFormatSet)
	{
		bool pixelFormatSelected = false;

		// When using SSAA, MSAA is applied to the supersampled framebuffer instead of the window
		int msaaSamples = (SSAAScale > 1.0f) ? 0 : MultiSampleAntiAliasing;

		SystemHelper::BootstrapWGLExtensions();

		if (SystemHelper::qwglChoosePixelFormatARB)
		{
			int attribs[24]{};
			int n = 0;
			attribs[n++] = WGL_DRAW_TO_WINDOW_ARB;  attribs[n++] = GL_TRUE;
			attribs[n++] = WGL_SUPPORT_OPENGL_ARB;  attribs[n++] = GL_TRUE;
			attribs[n++] = WGL_ACCELERATION_ARB;    attribs[n++] = WGL_FULL_ACCELERATION_ARB;
			attribs[n++] = WGL_COLOR_BITS_ARB;      attribs[n++] = pPFD->cColorBits;
			attribs[n++] = WGL_DEPTH_BITS_ARB;      attribs[n++] = pPFD->cDepthBits;
			attribs[n++] = WGL_STENCIL_BITS_ARB;    attribs[n++] = pPFD->cStencilBits;
			attribs[n++] = WGL_DOUBLE_BUFFER_ARB;   attribs[n++] = GL_TRUE;

			if (msaaSamples > 0)
			{
				attribs[n++] = WGL_SAMPLE_BUFFERS_ARB;  attribs[n++] = 1;
				attribs[n++] = WGL_SAMPLES_ARB;         attribs[n++] = msaaSamples;
			}
			attribs[n++] = 0;
			attribs[n++] = 0;

			int chosenFormat = 0;
			UINT numFormats = 0;

			if (SystemHelper::qwglChoosePixelFormatARB(hDC, attribs, NULL, 1, &chosenFormat, &numFormats) && numFormats > 0)
			{
				if (GameHelper::GLW_SetPixelFormat(hDC, chosenFormat, pPFD))
				{
					if (msaaSamples > 0)
					{
						GameHelper::ri_Printf(0, "...PIXELFORMAT %d selected (%dx MSAA)\n", chosenFormat, msaaSamples);
					}
					else
					{
						GameHelper::ri_Printf(0, "...PIXELFORMAT %d selected\n", chosenFormat);
					}

					*pPixelFormatSet = 1;
					pixelFormatSelected = true;
				}
				else
				{
					GameHelper::ri_Printf(0, "...qwglSetPixelFormat failed, falling back\n");
				}
			}
			else
			{
				GameHelper::ri_Printf(0, "...qwglChoosePixelFormatARB found no match, falling back\n");
			}
		}

		if (!pixelFormatSelected)
		{
			int pixelformat = 0;

			__asm
			{
				push pPFD
				mov ecx, hDC
				mov eax, 0x46F990 // GLW_ChoosePFD
				call eax
				add esp, 4
				mov pixelformat, eax
			}

			if (!pixelformat)
			{
				GameHelper::ri_Printf(0, "...GLW_ChoosePFD failed\n");
				return TRY_PFD_FAIL_SOFT;
			}

			GameHelper::ri_Printf(0, "...PIXELFORMAT %d selected\n", pixelformat);

			if (!GameHelper::GLW_SetPixelFormat(hDC, pixelformat, pPFD))
			{
				GameHelper::ri_Printf(0, "...qwglSetPixelFormat failed\n");
				return TRY_PFD_FAIL_SOFT;
			}

			*pPixelFormatSet = 1;
		}
	}

	if (!*pHGLRC)
	{
		GameHelper::ri_Printf(0, "...creating GL context: ");

		HGLRC newContext = GameHelper::qwglCreateContext(hDC);
		*pHGLRC = newContext;

		if (!newContext)
		{
			GameHelper::ri_Printf(0, "failed\n");
			return TRY_PFD_FAIL_HARD;
		}

		GameHelper::ri_Printf(0, "succeeded\n");
		GameHelper::ri_Printf(0, "...making context current: ");

		if (!GameHelper::qwglMakeCurrent(hDC, newContext))
		{
			GameHelper::qwglDeleteContext(newContext);
			*pHGLRC = nullptr;

			GameHelper::ri_Printf(0, "failed\n");
			return TRY_PFD_FAIL_HARD;
		}

		GameHelper::ri_Printf(0, "succeeded\n");

		// Render the game in a supersampled framebuffer
		if (SSAAScale > 1.0f)
		{
			int width = MemoryHelper::ReadMemory<int>(CURRENT_WIDTH_ADDR);
			int height = MemoryHelper::ReadMemory<int>(CURRENT_HEIGHT_ADDR);
			RenderHelper::InitSSAA(SSAAScale, width, height, MultiSampleAntiAliasing);
		}
	}

	return TRY_PFD_SUCCESS;
}

// Function used to adjust the resolution settings before the initialization of OpenGL
static int __cdecl QGL_Init_Hook(LPCSTR lpLibFileName)
{
	if (!ForceBorderlessFullscreen)
	{
		// Set current resolution mode to 0
		GameHelper::Cvar_Set2("r_mode", "0", 33);

		// Replace resolution 0 with the custom one
		MemoryHelper::WriteMemory<int>(DISPLAY_MODE_ARRAY_WIDTH_ADDR, CustomResolutionWidth, false);
		MemoryHelper::WriteMemory<int>(DISPLAY_MODE_ARRAY_HEIGHT_ADDR, CustomResolutionHeight, false);
	}

	// We only have to do this once
	MH_DisableHook((void*)0x47ABE0);

	return QGL_Init(lpLibFileName);
}

// The game resamples textures with row buffers of 1024 pixels, textures scaled up to 2048 pixels need larger ones
static void __cdecl ResampleTexture_Hook(uint8_t* in, int inWidth, int inHeight, uint8_t* out, int outWidth, int outHeight)
{
	if (outWidth <= 1024)
	{
		ResampleTexture(in, inWidth, inHeight, out, outWidth, outHeight);
		return;
	}

	RenderHelper::ResampleTexture(in, inWidth, inHeight, out, outWidth, outHeight);
}

// Initialize the shaders list
static void __cdecl R_SetupShaders_Hook()
{
	GameHelper::ResetShaderCache();
	R_SetupShaders();
}

// Scale the font
static void __cdecl R_DrawString_Hook(int a1, const char* a2, float font_x_position, float font_y_position, float a5, float a6, float font_spacing, float font_scale_width, float font_scale_height, int a10)
{
	// Don't mess with the console or with the credits
	if (!mustScaleFont)
	{
		R_DrawString(a1, a2, font_x_position, font_y_position, a5, a6, font_spacing, font_scale_width, font_scale_height, a10);
		return;
	}

	if (isWiderThan4By3)
	{
		font_x_position = font_x_position * scaleFactor + widthDifference;
		font_scale_width *= scaleFactor;
	}

	R_DrawString(a1, a2, font_x_position, font_y_position, a5, a6, font_spacing, font_scale_width, font_scale_height, a10);
}

// Adjust the menu position and scaling for non-4:3 aspect ratios
static int __cdecl Draw_StretchPic_Hook(float x_position, float y_position, float resolution_width, float resolution_height, float a5, float a6, float a7, float a8, int ShaderHandle)
{
	if (mustSkipPicScaling)
	{
		return Draw_StretchPic(x_position, y_position, resolution_width, resolution_height, a5, a6, a7, a8, ShaderHandle);
	}

	char* ShaderName = *(char**)(SHADERS_CACHE_ADDR + 0x4 * ShaderHandle);
    GameHelper::ShaderType shaderType = GameHelper::ClassifyShader(ShaderHandle, ShaderName);

	auto isConsoleEnabled = []() -> BYTE
	{
		BYTE** ptr = (BYTE**)FAKK_CONSOLE_PTR_ADDR;
		return (*ptr && *(*ptr + 0xCC)) ? *(*ptr + 0xCC) : 0;
	};

	// Pre-main menu handling
	if (!isMainMenuShown)
	{
		if (strstr(ShaderName, "main"))
		{
			isMainMenuShown = true;
		}
		else if (strstr(ShaderName, "legalplate"))
		{
			if (currentWidth > 1280)
			{
				float scale_factor = static_cast<float>(currentHeight) / 720.0f;
				resolution_width *= scale_factor;
				resolution_height *= scale_factor;
				x_position = (currentWidth - resolution_width) / 2.0f;
				y_position = (currentHeight - resolution_height) / 2.0f;
			}
			return Draw_StretchPic(x_position, y_position, resolution_width, resolution_height, a5, a6, a7, a8, ShaderHandle);
		}
		else if (shaderType == ShaderType::TitleBg)
		{
			constexpr float titlebg_aspect_ratio = 1280.0f / 720.0f;
			float scale_factor = (currentAspectRatio > titlebg_aspect_ratio) ? static_cast<float>(currentWidth) / 1280.0f : static_cast<float>(currentHeight) / 720.0f;

			resolution_width = 1280.0f * scale_factor;
			resolution_height = 720.0f * scale_factor;
			x_position = (currentWidth - resolution_width) / 2.0f;
			y_position = (currentHeight - resolution_height) / 2.0f;
			return Draw_StretchPic(x_position, y_position, resolution_width, resolution_height, a5, a6, a7, a8, ShaderHandle);
		}
	}

	switch (shaderType)
	{
		case ShaderType::MouseArrow:
		{
			// Hidden on the title screen and in the controller menus
			if (isUsingControllerMenu || (isTitleBgSet && !isMainMenuShown)) return 0;

			// The game draws it with the size of its image, give it one scaled to the screen
			std::tie(resolution_width, resolution_height) = GameHelper::GetCursorSize(currentWidth, currentHeight);

			if (isWiderThan4By3 && !isConsoleEnabled())
			{
				x_position = (x_position * scaleFactor) + widthDifference;
			}

			return Draw_StretchPic(x_position, y_position, resolution_width, resolution_height, a5, a6, a7, a8, ShaderHandle);
		}


		case ShaderType::QuicksaveCam:
			if (isWiderThan4By3)
			{
				resolution_width *= scaleFactor;
				if (ConsolePortHUD)
				{
					x_position = currentWidth / 6.0f;
					y_position = currentHeight / 14.25f;
				}
			}
			return Draw_StretchPic(x_position, y_position, resolution_width, resolution_height, a5, a6, a7, a8, ShaderHandle);
	}

	// Default widescreen scaling
	if (isWiderThan4By3)
	{
		resolution_width *= scaleFactor;
		x_position = (x_position * scaleFactor) + widthDifference;
	}

	return Draw_StretchPic(x_position, y_position, resolution_width, resolution_height, a5, a6, a7, a8, ShaderHandle);
}

// Adjust the FMV position and scaling for non-4:3 aspect ratios
static int __cdecl RE_StretchRaw_Hook(int x_position, int y_position, int resolution_width, int resolution_height, int a5, int a6, int a7)
{
	if (isWiderThan4By3)
	{
		x_position = static_cast<int>(widthDifference);
		resolution_width = static_cast<int>(scaledWidth);
	}

	return RE_StretchRaw(x_position, y_position, resolution_width, resolution_height, a5, a6, a7);
}

// Light the model with the nearest lit point of the light grid when every point around it is empty, instead of rendering it black
static void __cdecl R_SetupEntityLighting_Hook(int refdef, int ent, float* lightOrigin)
{
	uintptr_t world = MemoryHelper::ReadMemory<uintptr_t>(TR_WORLD_ADDR);

	// Same conditions as the original function before sampling the light grid
	if (!world || *(int*)(ent + 0x1D4) != 0 || (*(int*)(refdef + 0x4C) & RDF_NOWORLDMODEL) || *(int*)(world + 0xEC) == 0 || (*(int*)(ent + 0x4) & RF_FULLBRIGHT))
	{
		R_SetupEntityLighting(refdef, ent, lightOrigin);
		return;
	}

	const float* gridOrigin = (float*)(world + 0xBC);
	const float* gridSize = (float*)(world + 0xC8);
	const float* gridInverseSize = (float*)(world + 0xD4);
	const int* gridBounds = (int*)(world + 0xE0);

	int gridPos[3];
	for (int i = 0; i < 3; i++)
	{
		gridPos[i] = std::clamp(static_cast<int>(floorf((lightOrigin[i] - gridOrigin[i]) * gridInverseSize[i])), 0, gridBounds[i] - 1);
	}

	// The original function only samples the 8 points surrounding the model
	for (int i = 0; i < 8; i++)
	{
		if (GameHelper::IsLightGridPointLit(world, gridPos[0] + (i & 1), gridPos[1] + ((i >> 1) & 1), gridPos[2] + ((i >> 2) & 1)))
		{
			R_SetupEntityLighting(refdef, ent, lightOrigin);
			return;
		}
	}

	// None of them are lit (e.g. the Demon Dice in 'centipede1'), look for the nearest lit point
	bool foundLitPoint = false;
	float nearestDistance = 0.0f;
	float nearestPoint[3] = {};

	for (int z = gridPos[2] - 2; z <= gridPos[2] + 3; z++)
	{
		for (int y = gridPos[1] - 2; y <= gridPos[1] + 3; y++)
		{
			for (int x = gridPos[0] - 2; x <= gridPos[0] + 3; x++)
			{
				if (!GameHelper::IsLightGridPointLit(world, x, y, z)) continue;

				float point[3] = { gridOrigin[0] + x * gridSize[0], gridOrigin[1] + y * gridSize[1], gridOrigin[2] + z * gridSize[2] };
				float dx = point[0] - lightOrigin[0];
				float dy = point[1] - lightOrigin[1];
				float dz = point[2] - lightOrigin[2];
				float distance = dx * dx + dy * dy + dz * dz;

				if (!foundLitPoint || distance < nearestDistance)
				{
					foundLitPoint = true;
					nearestDistance = distance;
					std::memcpy(nearestPoint, point, sizeof(nearestPoint));
				}
			}
		}
	}

	if (foundLitPoint)
	{
		std::memcpy(lightOrigin, nearestPoint, sizeof(nearestPoint));
	}

	R_SetupEntityLighting(refdef, ent, lightOrigin);
}

// Do not scale pictures from the AutoScroll or the console
static int __fastcall UIWidget_DrawPicStretched_Hook(int thisPtr, int, float a2, float a3, float a4, float a5, float a6, float a7, float a8, float a9, int a10)
{
	if (*(BYTE*)(thisPtr + 0x1C1) || *(BYTE*)(thisPtr + 0x1C8))
	{
		mustSkipPicScaling = true;
	}
	else
	{
		mustSkipPicScaling = false;
	}

	int vtable = *(int*)thisPtr;

	if (vtable == VTABLE_UI_LABEL)
	{
		mustSkipPicScaling = true;
	}
	else if (vtable == VTABLE_UI_WINDOW_MANAGER)
	{
		mustSkipPicScaling = false;
	}

	int result = UIWidget_DrawPicStretched(thisPtr, a2, a3, a4, a5, a6, a7, a8, a9, a10);
	mustSkipPicScaling = false;
	return result;
}

// If we should scale the font of the menu
static int __fastcall UIWidget_PrintJustified_Hook(int thisPtr, int, void* a2, int a3, int a4, int a5, int a6, float a7, float a8, float a9, float a10, float a11)
{
	mustScaleFont = !(*(BYTE*)(thisPtr + 0x1C8) || *(BYTE*)(thisPtr + 0x1C1));
	int result = UIWidget_PrintJustified(thisPtr, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11);
	mustScaleFont = false;

	return result;
}

// If we should scale the font of the menu
static int __fastcall UIWidget_Print_Hook(int thisPtr, int, int a2, float a3, float a4, int a5, int a6, float a7, float a8, float a9, float a10, float a11)
{
	mustScaleFont = !(*(BYTE*)(thisPtr + 0x1C8) || *(BYTE*)(thisPtr + 0x1C1));
	int result = UIWidget_Print(thisPtr, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11);
	mustScaleFont = false;

	return result;
}

// Scale the viewport for the autoscroll and dialogbox, replaces the call in 'UIWidget::setViewport' where the widget is in esi
static void __cdecl Widget_SetViewport_Override(int x, int y, int width, int height, float left, float right, float bottom, float top, float zNear, float zFar)
{
	int widget;
	__asm mov widget, esi

	int vtable = *(int*)widget;
	if (isWiderThan4By3 && (vtable == VTABLE_UI_AUTOSCROLL || vtable == VTABLE_ALICE_DIALOG_TEXT))
	{
		// Make sure to display the borders while transitioning from menu to in-game
		if (vtable == VTABLE_ALICE_DIALOG_TEXT && GameHelper::IsMenuLocked()) return;

		GameHelper::ScaleWidgetRect(widget, 0x38, scaleFactor, widthDifference, x, width);
	}

	(*(void(__cdecl**)(int, int, int, int, float, float, float, float, float, float))SET_VIEWPORT_FN_ADDR)(x, y, width, height, left, right, bottom, top, zNear, zFar);
}

// Scale the scissor for the autoscroll and dialogbox, replaces the call in 'UIWidget::setViewport' where the widget is in esi
static void __cdecl Widget_SetScissor_Override(int x, int y, int width, int height)
{
	int widget;
	__asm mov widget, esi

	int vtable = *(int*)widget;
	if (isWiderThan4By3 && (vtable == VTABLE_UI_AUTOSCROLL || vtable == VTABLE_ALICE_DIALOG_TEXT))
	{
		// Make sure to display the borders while transitioning from menu to in-game
		if (vtable == VTABLE_ALICE_DIALOG_TEXT && GameHelper::IsMenuLocked()) return;

		GameHelper::ScaleWidgetRect(widget, 0x50, scaleFactor, widthDifference, x, width);
	}

	(*(void(__cdecl**)(int, int, int, int))SET_SCISSOR_FN_ADDR)(x, y, width, height);
}

// Load the menu files from 'pak6_VorpalFix.pk3' when required
static DWORD __fastcall Init_UILayout_Hook(DWORD* thisPtr, int*, char* ui_path)
{
	// Check if a controller is connected
	static bool isControllerChecked = false;
	if (EnableControllerIcons && !isControllerChecked)
	{
		isControllerChecked = true;

		if (GameHelper::IsControllerConnected() == 1)
		{
			MenuHelper::currentMenuStyle = MenuHelper::requestedMenuStyle = MenuHelper::GetControllerMenuStyle(UsePS3ControllerIcons);
			isUsingControllerMenu = true;
		}
	}

	MenuHelper::MenuVariant* variant = ui_path ? MenuHelper::FindMenuVariant(ui_path, UseConsoleTitleScreen) : nullptr;
	if (!variant)
	{
		return Init_UILayout(thisPtr, ui_path);
	}

	const char* langPrefix = "INT";
	switch (MemoryHelper::ReadMemory<int>(CURRENT_LANG))
	{
		case 1: langPrefix = "DEU"; break;
		case 2: langPrefix = "FRA"; break;
		case 3: langPrefix = "ESN"; break;
	}

	char path[64];

	// Keyboard/mouse version first, it's the one found by the game, the menu container is kept in the layout
	MenuHelper::GetMenuVariantPath(*variant, MenuStyle::PC, langPrefix, path, sizeof(path));
	DWORD result = Init_UILayout(thisPtr, path);
	variant->containers[(int)MenuStyle::PC] = thisPtr[5];

	// Override using the menus located inside 'pak6_VorpalFix.pk3'
	for (MenuStyle style : { MenuStyle::Xbox, MenuStyle::PlayStation })
	{
		int& container = variant->containers[(int)style];
		container = 0;

		if (!EnableControllerIcons || !MenuHelper::IsMenuStyleUsed(style, UsePS3ControllerIcons, UseSDLControllerInput)) continue;

		// Same file for both controllers
		if (style == MenuStyle::PlayStation && !variant->hasPS3Icons && variant->containers[(int)MenuStyle::Xbox])
		{
			container = variant->containers[(int)MenuStyle::Xbox];
			continue;
		}

		DWORD* layout = (DWORD*)GameHelper::Class_New(0x1C);
		if (!layout) continue;

		MenuHelper::GetMenuVariantPath(*variant, style, langPrefix, path, sizeof(path));
		Init_UILayout(layout, path);
		container = layout[5];
	}

	return result;
}

// Adjust the scaling and position of Alice's 3D model in the settings menu
static DWORD* __cdecl UIAlice3D_Draw3DModel_Override(float x, float y, float width, float height, float fov)
{
	DWORD* renderEntity;
	__asm mov renderEntity, esi

	if (isWiderThan4By3)
	{
		x = widthDifference;
		width = scaledWidth;
	}

	__asm
	{
		push fov
		push height
		push width
		push y
		push x
		mov  esi, renderEntity
		mov  eax, 0x4C5D30
		call eax
		add  esp, 0x14
	}

	return renderEntity;
}

// Used to tell if we should do the scaling inside 'UIWidget_setFrame_Hook'
static int __fastcall UIFakkBindList_DrawPressKey_Hook(int* thisPtr, int, int a2, int a3, int a4, int a5)
{
	inAutoCenterLayout = true;
	int result = UIFakkBindList_DrawPressKey(thisPtr, a2, a3, a4, a5);
	inAutoCenterLayout = false;
	return result;
}

// Return the in-memory buffer cursor instead of the real file position
static long __cdecl ftell_Hook(FILE* stream)
{
	if (isSaveBufferActive && stream == saveBufferFile)
	{
		return (long)saveBufferCursor;
	}

	return ori_ftell(stream);
}

// Adds borders to hide the pillarbox when scaling the menu
static void __cdecl UI_DrawPillarboxes_Hook()
{
	if (!isWiderThan4By3) return;

	int border = GameHelper::UI_GetStaticMap(18, "border1_left.tga");
	float scale_factor = currentHeight / 720.0f;
	float border_width = 320.0f * scale_factor;
	float border_height = static_cast<float>(currentHeight);

	Draw_StretchPic(widthDifference - border_width, 0, border_width, border_height, 0.0, 0.0, 1.0, 1.0, *(DWORD*)(border + 4));
	Draw_StretchPic(currentWidth - widthDifference, 0, border_width, border_height, 1.0, 0.0, 0.0, 1.0, *(DWORD*)(border + 4));
}

// Draw the borders after the fullscreen menus, so the console and the cursor stay over them
static void __fastcall UIWidget_Display_Hook(int thisPtr, int, int parentRect, float alpha)
{
	UIWidget_Display(thisPtr, parentRect, alpha);

	// Shown menu containers filling the screen, the title screen doesn't use the borders
	if (*(int*)thisPtr != VTABLE_UI_WIDGET_CONTAINER || !*(BYTE*)(thisPtr + 0xCC) || *(float*)(thisPtr + 0x1E0) == 0.0f) return;

	int menu = GameHelper::FindMenuByContainer(thisPtr);
	if (menu && strcmp(GameHelper::GetMenuName(menu), "title") == 0) return;

	UI_DrawPillarboxes_Hook();
}

// Update 'BLINK_TIMER' at a consistent rate, independent of frame rate
static void UpdateBlinkTimer()
{
	using namespace std::chrono;
	static auto lastUpdate = steady_clock::now();

	const auto now = steady_clock::now();
	const auto elapsed = duration_cast<milliseconds>(now - lastUpdate);

	if (elapsed >= 50ms) 
	{
		MemoryHelper::WriteMemory<int>(BLINK_TIMER, MemoryHelper::ReadMemory<int>(BLINK_TIMER) + 1, false);
		lastUpdate = now;
	}
}

// Hook to update 'BLINK_TIMER' and jump to the original code
__declspec(naked) static void BlinkAnimationHookStub()
{
	__asm 
	{
		pushad
		pushfd
		call UpdateBlinkTimer
		popfd
		popad
		jmp[CODE_CAVE_BLINK]
	}
}

// When a dynamic light is visible, the models using the sphere lighting (Alice, enemies...) lose their shading even if the light is far away
static void FixSphereLighting()
{
	// Only if the dynamic light path was selected for this model
	if (MemoryHelper::ReadMemory<uintptr_t>(SPHERE_LIGHT_FUNC) != RB_LIGHT_SPHERE_EXACT_DLIGHTS) return;

	bool hasNearbyDynamicLight = MemoryHelper::ReadMemory<int>(SPHERE_NEARBY_DLIGHTS) > 0;
	float overbrightScale = static_cast<float>(1 << MemoryHelper::ReadMemory<int>(TR_OVERBRIGHT_BITS));
	float* lightColors = (float*)SPHERE_LIGHT_COLORS;

	// Apply the color normalization that was skipped by 'R_Sphere_SetupEntity'
	for (int i = 0; i < 6; i++)
	{
		float* color = &lightColors[i * 3];

		color[0] *= overbrightScale;
		color[1] *= overbrightScale;
		color[2] *= overbrightScale;

		float maxComponent = std::max({ color[0], color[1], color[2] });
		if (maxComponent > 255.0f)
		{
			float normalizeScale = 255.0f / maxComponent;
			color[0] *= normalizeScale;
			color[1] *= normalizeScale;
			color[2] *= normalizeScale;
		}

		// The dynamic light path applies the overbright scale itself
		if (hasNearbyDynamicLight)
		{
			color[0] /= overbrightScale;
			color[1] /= overbrightScale;
			color[2] /= overbrightScale;
		}
	}

	// No dynamic light is close enough to light this model, use the regular path
	if (!hasNearbyDynamicLight)
	{
		MemoryHelper::WriteMemory<int>(SPHERE_SKIP_NORMALIZE, 0, false);
		MemoryHelper::WriteMemory<uintptr_t>(SPHERE_LIGHT_FUNC, RB_LIGHT_SPHERE, false);
	}
}

// Hook to fix the lighting computed by 'R_Sphere_SetupEntity'
__declspec(naked) static void SphereLightingHookStub()
{
	__asm
	{
		mov  eax, 0x4A5CE0
		call eax
		pushad
		pushfd
		call FixSphereLighting
		popfd
		popad
		ret
	}
}

#pragma endregion Hooks with MinHook

#pragma region

static void ApplyFixSoundRandomization()
{
	if (!FixSoundRandomization) return;

	// Instructions from the 2000 version, ported to the remaster
	uint8_t portedInstructions[0x3C0] =
	{
		// sub_423770 (Alias_ListFindRandomRange)
		0x8B, 0x44, 0x24, 0x0C, 0x8B, 0x4C, 0x24, 0x10, 0x83, 0xEC, 0x28, 0xC7, 0x00, 0xFF, 0xFF, 0xFF,
		0xFF, 0x8B, 0x44, 0x24, 0x2C, 0x53, 0x55, 0x56, 0x57, 0x85, 0xC0, 0xC7, 0x01, 0xFF, 0xFF, 0xFF,
		0xFF, 0x0F, 0x84, 0xE6, 0x01, 0x00, 0x00, 0x8B, 0x5C, 0x24, 0x40, 0x85, 0xDB, 0x0F, 0x84, 0xDA,
		0x01, 0x00, 0x00, 0x8B, 0x48, 0x20, 0x85, 0xC9, 0x74, 0x09, 0x50, 0xE8, 0x30, 0xDF, 0xEE, 0xFF,
		0x83, 0xC4, 0x04, 0x8B, 0xFB, 0x83, 0xC9, 0xFF, 0x33, 0xC0, 0xF2, 0xAE, 0xF7, 0xD1, 0x49, 0x8B,
		0xE9, 0x89, 0x6C, 0x24, 0x14, 0x8D, 0x55, 0x01, 0x83, 0xFA, 0x20, 0x0F, 0x8F, 0xAC, 0x01, 0x00,
		0x00, 0x33, 0xF6, 0x85, 0xED, 0x7E, 0x22, 0x8B, 0xFB, 0x8D, 0x44, 0x24, 0x18, 0x2B, 0xF8, 0x8D,
		0x0C, 0x37, 0x0F, 0xBE, 0x54, 0x0C, 0x18, 0x52, 0xE8, 0x0E, 0x1A, 0xFC, 0xFF, 0x83, 0xC4, 0x04,
		0x88, 0x44, 0x34, 0x18, 0x46, 0x3B, 0xF5, 0x7C, 0xE6, 0x8B, 0x44, 0x24, 0x3C, 0x33, 0xDB, 0xC6,
		0x44, 0x34, 0x18, 0x00, 0x8B, 0x78, 0x24, 0x4F, 0x0F, 0x88, 0x6F, 0x01, 0x00, 0x00, 0x8B, 0x4C,
		0x24, 0x3C, 0x8D, 0x34, 0x1F, 0xD1, 0xFE, 0x8B, 0x51, 0x28, 0x55, 0x8D, 0x4C, 0x24, 0x1C, 0x8B,
		0x04, 0xB2, 0x50, 0x51, 0xE8, 0xF0, 0x17, 0xFC, 0xFF, 0x83, 0xC4, 0x0C, 0x85, 0xC0, 0x7D, 0x05,
		0x8D, 0x7E, 0xFF, 0xEB, 0x05, 0x7E, 0x0F, 0x8D, 0x5E, 0x01, 0x3B, 0xFB, 0x7D, 0xD0, 0x5F, 0x5E,
		0x5D, 0x5B, 0x83, 0xC4, 0x28, 0xC3, 0x3B, 0xFB, 0x0F, 0x8C, 0x2F, 0x01, 0x00, 0x00, 0x8B, 0x54,
		0x24, 0x44, 0x8B, 0x44, 0x24, 0x48, 0x8B, 0x4C, 0x24, 0x3C, 0xC7, 0x44, 0x24, 0x40, 0x00, 0x00,
		0x00, 0x00, 0x89, 0x32, 0x89, 0x30, 0x8B, 0x51, 0x28, 0xC7, 0x44, 0x24, 0x10, 0x00, 0x00, 0x00,
		0x00, 0x85, 0xF6, 0x8B, 0xEE, 0x8D, 0x3C, 0xB2, 0x7C, 0x5C, 0x90, 0x90, 0x90, 0x90, 0x90, 0x8B,
		0x44, 0x24, 0x14, 0x8B, 0x0F, 0x50, 0x8D, 0x54, 0x24, 0x1C, 0x51, 0x52, 0xE8, 0x88, 0x17, 0xFC,
		0xFF, 0x83, 0xC4, 0x0C, 0x85, 0xC0, 0x75, 0x3E, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90,
		0x8B, 0x07, 0x8B, 0x4C, 0x24, 0x14, 0x80, 0x3C, 0x08, 0x5F, 0x74, 0x24, 0xD9, 0x44, 0x24, 0x10,
		0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x8B, 0x17, 0x8B, 0x44, 0x24, 0x44, 0x41, 0x83, 0xC3, 0x04,
		0xD8, 0x82, 0xA0, 0x00, 0x00, 0x00, 0x89, 0x4C, 0x24, 0x40, 0x89, 0x28, 0xD9, 0x5C, 0x24, 0x10,
		0x83, 0xEF, 0x04, 0x4D, 0x79, 0xA9, 0x8B, 0x44, 0x24, 0x3C, 0x8D, 0x7E, 0x01, 0x8B, 0x48, 0x28,
		0x8D, 0x34, 0xB9, 0x8B, 0x48, 0x24, 0x3B, 0xF9, 0x7D, 0x65, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90,
		0x90, 0x90, 0x90, 0x90, 0x90, 0x8B, 0x6C, 0x24, 0x14, 0x8B, 0x06, 0x55, 0x8D, 0x4C, 0x24, 0x1C,
		0x50, 0x51, 0xE8, 0x12, 0x17, 0xFC, 0xFF, 0x83, 0xC4, 0x0C, 0x85, 0xC0, 0x75, 0x41, 0x90, 0x90,
		0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x8B, 0x06, 0x80, 0x3C, 0x28, 0x5F, 0x74, 0x24, 0xD9, 0x44,
		0x24, 0x10, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x8B, 0x16, 0x8B, 0x44,	0x24, 0x48, 0x41, 0x83,
		0xC3, 0x04, 0xD8, 0x82, 0xA0, 0x00, 0x00, 0x00, 0x89, 0x4C, 0x24, 0x40, 0x89, 0x38, 0xD9, 0x5C,
		0x24, 0x10, 0x8B, 0x4C, 0x24, 0x3C, 0x83, 0xC6, 0x04, 0x47, 0x3B, 0x79, 0x24, 0x7C, 0xA6, 0x8B,
		0x44, 0x24, 0x40, 0x85, 0xC0, 0x74, 0x12, 0xD9, 0x44, 0x24, 0x10, 0x8B, 0x54, 0x24, 0x4C, 0x5F,
		0x5E, 0x5D, 0xD9, 0x1A, 0x5B, 0x83, 0xC4, 0x28, 0xC3, 0x8B, 0x44, 0x24, 0x44, 0x8B, 0x4C, 0x24,
		0x48, 0xC7, 0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0xC7, 0x01, 0xFF, 0xFF, 0xFF, 0xFF, 0x5F, 0x5E, 0x5D,
		0x5B, 0x83, 0xC4, 0x28, 0xC3, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC,

		// sub_423200 (Alias_ListUpdateDialog)
		0x51, 0x8D, 0x44, 0x24, 0x00, 0x56, 0x8B, 0x74, 0x24, 0x0C, 0x8D, 0x4C, 0x24, 0x0C, 0x50, 0x8B,
		0x44, 0x24, 0x14, 0x8D, 0x54, 0x24, 0x14, 0x51, 0x52, 0x50, 0x56, 0xE8, 0xC0, 0xFD, 0xFF, 0xFF,
		0x8B, 0x44, 0x24, 0x24, 0x83, 0xC4, 0x14, 0x83, 0xF8, 0xFF, 0x74, 0x3E, 0x3B, 0x44, 0x24, 0x0C,
		0x75, 0x38, 0x8B, 0x4E, 0x28, 0x8B, 0x14, 0x81, 0x8A, 0x44, 0x24, 0x18, 0x88, 0x82, 0xB4, 0x00,
		0x00, 0x00, 0x8B, 0x4E, 0x28, 0x8B, 0x54, 0x24, 0x10, 0x8B, 0x04, 0x91, 0x8B, 0x4C, 0x24, 0x1C,
		0x89, 0x88, 0xB8, 0x00, 0x00, 0x00, 0x8B, 0x56, 0x28, 0x8B, 0x44, 0x24, 0x10, 0x8B, 0x0C, 0x82,
		0x8B, 0x54, 0x24, 0x14, 0x89, 0x91, 0xB0, 0x00, 0x00, 0x00, 0x5E, 0x59, 0xC3, 0xCC, 0xCC, 0xCC,

		// sub_423270 (Alias_ListAddActorDialog)
		0x51, 0x8D, 0x44, 0x24, 0x00, 0x57, 0x8B, 0x7C, 0x24, 0x0C, 0x8D, 0x4C, 0x24, 0x0C, 0x50, 0x8B,
		0x44, 0x24, 0x14, 0x8D, 0x54, 0x24, 0x14, 0x51, 0x52, 0x50, 0x57, 0xE8, 0x50, 0xFD, 0xFF, 0xFF,
		0x8B, 0x44, 0x24, 0x24, 0x83, 0xC4, 0x14, 0x83, 0xF8, 0xFF, 0x74, 0x4B, 0x3B, 0x44, 0x24, 0x0C,
		0x75, 0x45, 0x8B, 0x4F, 0x28, 0x56, 0x8B, 0x74, 0x24, 0x18, 0x8B, 0x14, 0x81, 0x56, 0x52, 0xE8,
		0x0C, 0xDC, 0xEE, 0xFF, 0x83, 0xC4, 0x08, 0x85, 0xC0, 0x75, 0x14, 0x8B, 0x47, 0x28, 0x8B, 0x4C,
		0x24, 0x14, 0x56, 0x8B, 0x14, 0x88, 0x52, 0xE8, 0x24, 0xDC, 0xEE, 0xFF, 0x83, 0xC4, 0x08, 0x8A,
		0x4C, 0x24, 0x20, 0x8B, 0x54, 0x24, 0x24, 0x88, 0x48, 0x08, 0x8B, 0x4C, 0x24, 0x1C, 0x89, 0x30,
		0x89, 0x50, 0x0C, 0x89, 0x48, 0x04, 0x5E, 0x5F, 0x59, 0xC3, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC,

		// sub_4236C0 (Alias_ListFindRandom)
		0x83, 0xEC, 0x0C, 0x8D, 0x44, 0x24, 0x00, 0x8D, 0x4C, 0x24, 0x10, 0x8D, 0x54, 0x24, 0x14, 0x53,
		0x56, 0x57, 0x8B, 0x7C, 0x24, 0x1C, 0x50, 0x8B, 0x44, 0x24, 0x24, 0x51, 0x52, 0x50, 0x57, 0xE8,
		0xCC, 0xFC, 0xFF, 0xFF, 0x8B, 0x4C, 0x24, 0x34, 0x83, 0xC4, 0x14, 0x83, 0xF9, 0xFF, 0x74, 0x10,
		0x8B, 0x44, 0x24, 0x1C, 0x83, 0xF8, 0xFF, 0x74, 0x07, 0x2B, 0xC1, 0x40, 0x8B, 0xF0, 0xEB, 0x02,
		0x33, 0xF6, 0xC7, 0x44, 0x24, 0x10, 0x00, 0x00, 0x00, 0x00, 0xE8, 0x21, 0xDF, 0xEE, 0xFF, 0xD8,
		0x4C, 0x24, 0x0C, 0x33, 0xC9, 0x85, 0xF6, 0xD9, 0x5C, 0x24, 0x14, 0x7E, 0x2D, 0x8B, 0x7F, 0x28,
		0x8B, 0x5C, 0x24, 0x20, 0xD9, 0x44, 0x24, 0x10, 0x8D, 0x14, 0x9F, 0x8B, 0x02, 0xD8, 0x80, 0xA0,
		0x00, 0x00, 0x00, 0xD9, 0x44, 0x24, 0x14, 0xD8, 0xD9, 0xDF, 0xE0, 0xF6, 0xC4, 0x01, 0x75, 0x13,
		0x41, 0x83, 0xC2, 0x04, 0x3B, 0xCE, 0x7C, 0xE3, 0xDD, 0xD8, 0x5F, 0x5E, 0x33, 0xC0, 0x5B, 0x83,
		0xC4, 0x0C, 0xC3, 0x03, 0xCB, 0xDD, 0xD8, 0x8B, 0x04, 0x8F, 0x5F, 0x5E, 0x83, 0xC0, 0x20, 0x5B,
		0x83, 0xC4, 0x0C, 0xC3, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC
	};

	MemoryHelper::WriteMemoryRaw(CODE_CAVE_SOUND, portedInstructions, sizeof(portedInstructions));

	MemoryHelper::MakeCALL(0x402131, CODE_CAVE_SOUND + 0x310);
	MemoryHelper::MakeJMP(0x4348BF, CODE_CAVE_SOUND + 0x310);
	MemoryHelper::MakeJMP(0x43491F, CODE_CAVE_SOUND + 0x220);
	MemoryHelper::MakeJMP(0x43494F, CODE_CAVE_SOUND + 0x290);
}

static void ApplyFixHardDiskFull()
{
	if (!FixHardDiskFull) return;

	MemoryHelper::MakeCALL(0x42A5CE, reinterpret_cast<uintptr_t>(&CheckDiskFreeSpace));
}

static void ApplyFixDisplayModeBufferOverflow()
{
	// Used for resolution mode checking
	HookHelper::ApplyHook((void*)0x46F850, &FetchDisplayResolutions_Hook, (LPVOID*)&FetchDisplayResolutions);
}

static void ApplyFixBlinkingAnimationSpeed()
{
	if (!FixBlinkingAnimationSpeed) return;

	// mov	ecx, dword_11C35EC
	uint8_t originalCode[] = { 0x8B, 0x0D, 0xEC, 0x35, 0x1C, 0x01 };

	// Step 1: Copy original code to trampoline
	MemoryHelper::WriteMemoryRaw(CODE_CAVE_BLINK, originalCode, sizeof(originalCode));

	// Step 2: Add a jump back to the original code + 8 (0x4C6364), skipping 'add ecx, ebx' as we will handle that ourselves
	MemoryHelper::MakeJMP(CODE_CAVE_BLINK + sizeof(originalCode), 0x4C6364);

	// Step 3: Overwrite original code with JMP to our stub
	MemoryHelper::MakeNOP(0x4C635C, 8);
	MemoryHelper::MakeJMP(0x4C635C, reinterpret_cast<uintptr_t>(BlinkAnimationHookStub));

	// Make sure Alice's eyes aren't closed for too long
	MemoryHelper::WriteMemory<uint8_t>(0x4C6394, 0x01);
}

static void ApplyFixStretchedHUD()
{
	// Hook regardless of 'FixStretchedHUD' since 'ConsolePortHUD' can be toggled from the menu
	HookHelper::ApplyHook((void*)0x446050, &CL_Draw3DModel_Hook, (LPVOID*)&CL_Draw3DModel);
	
	// Improve HUD positioning
	if (FixStretchedHUD)
	{
		// Show more of the switching animation
		MemoryHelper::WriteMemory<float>(0x5218A8, 258.6f); // hud_item_foldout
		MemoryHelper::WriteMemory<float>(0x5218F8, -258.6f); // hud_weapon_foldout
		// Show more of both bars
		MemoryHelper::WriteMemory<float>(0x521878, 311.85f); // mana
		MemoryHelper::WriteMemory<float>(0x521964, -311.85f); // health
	}
}

static void ApplyFixStretchedFMV()
{
	if (!FixStretchedFMV) return;

	HookHelper::ApplyHook((void*)0x490130, &RE_StretchRaw_Hook, (LPVOID*)&RE_StretchRaw);
}

static void ApplyFixStretchedMenu()
{
	if (!FixStretchedMenu) return;

	HookHelper::ApplyHook((void*)0x48FC00, &Draw_StretchPic_Hook, (LPVOID*)&Draw_StretchPic); // UI Scaling
	HookHelper::ApplyHook((void*)0x44B100, &UI_DrawPillarboxes_Hook, (LPVOID*)&UI_DrawPillarboxes); // Add the borders
	HookHelper::ApplyHook((void*)0x4B5F60, &UIWidget_Display_Hook, (LPVOID*)&UIWidget_Display);
	MemoryHelper::MakeNOP(0x44C168, 5); // The menus draw the borders under the console instead
	HookHelper::ApplyHook((void*)0x48F1E0, &R_DrawString_Hook, (LPVOID*)&R_DrawString); // Font Scaling
	HookHelper::ApplyHook((void*)0x4873C0, &R_SetupShaders_Hook, (LPVOID*)&R_SetupShaders);
	HookHelper::ApplyHook((void*)0x452CF0, &AliceDialogText_Draw_Hook, (LPVOID*)&AliceDialogText_Draw);
	HookHelper::ApplyHook((void*)0x4B0F00, &UIWidget_Print_Hook, (LPVOID*)&UIWidget_Print);
	HookHelper::ApplyHook((void*)0x4B1010, &UIWidget_PrintJustified_Hook, (LPVOID*)&UIWidget_PrintJustified);
	HookHelper::ApplyHook((void*)0x44AC30, &UI_DrawLoadingIndicator_Hook, (LPVOID*)&UI_DrawLoadingIndicator);
	MemoryHelper::MakeCALL(0x4C68BC, reinterpret_cast<uintptr_t>(&UIAlice3D_Draw3DModel_Override)); // Scale Alice's 3D model in the settings menu
	MemoryHelper::MakeNOP(0x4D2AB1, 7); // Dark rectangle when reassigning a control

	// Save screenshot
	HookHelper::ApplyHook((void*)0x46D280, &R_SepiaScreenShot_Hook, (LPVOID*)&R_SepiaScreenShot);
	HookHelper::ApplyHookAPI(L"opengl32", "glReadPixels", &glReadPixels_Hook, (LPVOID*)&ori_glReadPixels);

	// AutoScroll/DialogBox scaling
	MemoryHelper::MakeCALL(0x4B12E8, reinterpret_cast<uintptr_t>(&Widget_SetViewport_Override));
	MemoryHelper::MakeNOP(0x4B12E8 + 5, 1);
	MemoryHelper::MakeCALL(0x4B1323, reinterpret_cast<uintptr_t>(&Widget_SetScissor_Override));
	MemoryHelper::MakeNOP(0x4B1323 + 5, 1);

	// Do not scale those pictures
	HookHelper::ApplyHook((void*)0x45A3C0, &View3D_DrawFades_Hook, (LPVOID*)&View3D_DrawFades);
	HookHelper::ApplyHook((void*)0x4B0AF0, &UIWidget_DrawPicStretched_Hook, (LPVOID*)&UIWidget_DrawPicStretched);

	// Scale 'Press Any Key'
	HookHelper::ApplyHook((void*)0x4D2320, &UIFakkBindList_DrawPressKey_Hook, (LPVOID*)&UIFakkBindList_DrawPressKey);
	HookHelper::ApplyHook((void*)0x4B3DB0, &UIWidget_setFrame_Hook, (LPVOID*)&UIWidget_setFrame);
}

static void ApplyFixDPIScaling()
{
	if (!FixDPIScaling) return;

	// Try Windows 10 1607+ (DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2)
	HMODULE user32 = GetModuleHandleW(L"user32.dll");
	if (user32)
	{
		auto setDpiAwarenessContext = reinterpret_cast<decltype(&SetProcessDpiAwarenessContext)>(GetProcAddress(user32, "SetProcessDpiAwarenessContext"));
		if (setDpiAwarenessContext && setDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2))
		{
			return;
		}
	}

	// Try Windows 8.1+ (PROCESS_PER_MONITOR_DPI_AWARE)
	HMODULE shcore = LoadLibraryW(L"shcore.dll");
	if (shcore)
	{
		auto setDpiAwareness = reinterpret_cast<decltype(&SetProcessDpiAwareness)>(GetProcAddress(shcore, "SetProcessDpiAwareness"));
		if (setDpiAwareness && SUCCEEDED(setDpiAwareness(PROCESS_PER_MONITOR_DPI_AWARE)))
		{
			FreeLibrary(shcore);
			return;
		}
		FreeLibrary(shcore);
	}

	// Fallback to Windows Vista+ (System DPI aware)
	if (user32)
	{
		auto setDPIAware = reinterpret_cast<decltype(&SetProcessDPIAware)>(GetProcAddress(user32, "SetProcessDPIAware"));
		if (setDPIAware)
		{
			setDPIAware();
		}
	}
}

static void ApplyFixParticleDistanceRatio()
{
	if (!FixParticleDistanceRatio) return;

	// cg_particledistanceratio "150" -> "0"
	MemoryHelper::WriteMemory<int>(0x417A1F, 0x5151BC);
}

static void ApplyFixMenuAnimationSpeed()
{
	if (!FixMenuAnimationSpeed) return;

	// Read 640x480 instead of the current resolution (UIWidget::Motion)
	MemoryHelper::WriteMemory<int>(0x4B5B56, 0x561358);
	MemoryHelper::WriteMemory<int>(0x4B5BC4, 0x561354);
	MemoryHelper::WriteMemory<int>(0x4B5D20, 0x561358);
	MemoryHelper::WriteMemory<int>(0x4B5E41, 0x561354);
}

static void ApplyFixMenuTransitionTiming()
{
	// Used for more than just this fix
	HookHelper::ApplyHook((void*)0x44C1B0, &PushMenu_Hook, (LPVOID*)&PushMenu);
	HookHelper::ApplyHook((void*)0x449DF0, &GetIntroStage_Hook, (LPVOID*)&GetIntroStage);
	HookHelper::ApplyHook((void*)0x456380, &UIFAKKLoadGameClass_LoadGame_Hook, (LPVOID*)&UIFAKKLoadGameClass_LoadGame);

	if (!FixMenuTransitionTiming) return;

	// Increase the time allowed to skip the intro so that the game can load properly
	MemoryHelper::WriteMemory<int>(0x4082FC, 0x3200);
}

static void ApplyFixCutsceneJumpSound()
{
	if (!FixCutsceneJumpSound) return;

	HookHelper::ApplyHook((void*)0x4061D0, &IN_UpDown_Hook, (LPVOID*)&IN_UpDown);
}

static void ApplyFixUnfocusedCursorLock()
{
	if (!FixUnfocusedCursorLock) return;

	HookHelper::ApplyHook((void*)0x462A00, &IN_ActivateWin32Mouse_Hook, (LPVOID*)&IN_ActivateWin32Mouse);
	HookHelper::ApplyHook((void*)0x462AE0, &IN_Win32Mouse_Hook, (LPVOID*)&IN_Win32Mouse);
}

static void ApplyFixLocalizationFiles()
{
	if (!FixLocalizationFiles) return;

	HookHelper::ApplyHook((void*)0x4615F0, &LoadLocalizationFile_Hook, (LPVOID*)&LoadLocalizationFile);
}

static void ApplyFixUnlitModels()
{
	if (!FixUnlitModels) return;

	HookHelper::ApplyHook((void*)0x4A6640, &R_SetupEntityLighting_Hook, (LPVOID*)&R_SetupEntityLighting);
}

static void ApplyFixCharacterShading()
{
	if (!FixCharacterShading) return;

	// R_Sphere_SetupEntity
	MemoryHelper::MakeCALL(0x4805E5, reinterpret_cast<uintptr_t>(&SphereLightingHookStub));
}

static void ApplyFixTextureDownscaling()
{
	if (!FixTextureDownscaling) return;

	// r_roundImagesDown "1" -> "0"
	MemoryHelper::WriteMemory<int>(0x46E1B8, 0x5151BC);
	HookHelper::ApplyHook((void*)0x47D130, &ResampleTexture_Hook, (LPVOID*)&ResampleTexture);
}

static void ApplyFixFrameRateLimiter()
{
	if (!FixFrameRateLimiter) return;

	HookHelper::ApplyHook((void*)0x418800, &Com_Frame_Hook, (LPVOID*)&Com_Frame);

	// The wait in 'Com_Frame' always takes the path without limit (1 ms), the hook waits for the next frame instead
	MemoryHelper::WriteMemory<uint8_t>(0x418880, 0xEB);
}

static void ApplyFixTextureClamping()
{
	if (!FixTextureClamping) return;

	// GL_CLAMP -> GL_CLAMP_TO_EDGE
	const uintptr_t wrapClampModeAddresses[] =
	{
		0x47E9FD, // *fog, far fog used to blend with the border (R_CreateFogImage)
		0x47EB9F, // *scratch, used to draw the FMVs (R_CreateBuiltinImages)
		0x47EBC7, // gfx/2d/proj_lobe.tga, used to draw the dynamic lights (R_CreateBuiltinImages)
		0x4847E1, // Outer sky box (ParseSkyParms)
		0x4848E0, // Inner sky box (ParseSkyParms)
		0x492098  // *lightmap (R_LoadLightmaps)
	};

	for (uintptr_t address : wrapClampModeAddresses)
	{
		MemoryHelper::WriteMemory<int>(address, GL_CLAMP_TO_EDGE);
	}
}

static void ApplyFixLongPk3FileNames()
{
	if (!FixLongPk3FileNames) return;

	// FS_LoadZipFile
	MemoryHelper::MakeCALL(0x41B341, reinterpret_cast<uintptr_t>(&FS_LoadZipFile_unzGetCurrentFileInfo_Override));
}

static void ApplyFixYear2038Crash()
{
	if (!FixYear2038Crash) return;

	MemoryHelper::WriteMemory<uint8_t>(0x455948, 0x7C);
}

static void ApplyFixSystemWideGamma()
{
	if (!FixSystemWideGamma) return;

	HookHelper::ApplyHookAPI(L"gdi32", "GetDeviceGammaRamp", &GetDeviceGammaRamp_Hook, (LPVOID*)&ori_GetDeviceGammaRamp);
	HookHelper::ApplyHookAPI(L"gdi32", "SetDeviceGammaRamp", &SetDeviceGammaRamp_Hook, (LPVOID*)&ori_SetDeviceGammaRamp);

	// Already hooked if 'SSAAScale' is used
	if (SSAAScale <= 1.0f)
	{
		HookHelper::ApplyHookAPI(L"gdi32", "SwapBuffers", &SwapBuffers_Hook, (LPVOID*)&ori_SwapBuffers);
	}

	// Keep the overbright bits in windowed mode, they were only disabled because of the display's ramp (R_SetColorMappings)
	MemoryHelper::WriteMemory<uint8_t>(0x47EC55, 0xEB);
}

static void ApplyOptimizeSaveSpeed()
{
	if (!OptimizeSaveSpeed) return;

	HookHelper::ApplyHook((void*)0x41A1B0, &FS_FCloseFile_Hook, (LPVOID*)&FS_FCloseFile);
	HookHelper::ApplyHook((void*)0x41AD80, &FS_Write_Hook, (LPVOID*)&FS_Write);
	HookHelper::ApplyHook((void*)0x41AEC0, &FS_Seek_Hook, (LPVOID*)&FS_Seek);
	HookHelper::ApplyHook((void*)0x429F50, &SV_ArchiveLevelFile_Hook, (LPVOID*)&SV_ArchiveLevelFile);
	HookHelper::ApplyHook((void*)0x4D79D3, &ftell_Hook, (LPVOID*)&ori_ftell);
}

static void ApplyLaunchWithoutAlice2()
{
	if (!LaunchWithoutAlice2) return;

	// Disable the '-RunningFromAlice2' launch argument check
	MemoryHelper::MakeNOP(0x4655F4, 30);
}

static void ApplyCustomControllerBindings()
{
	if (!CustomControllerBindings) return;

	HookHelper::ApplyHook((void*)0x4635A0, &UpdateControllerState_Hook, (LPVOID*)&UpdateControllerState);
	HookHelper::ApplyHook((void*)0x417530, &CVAR_Init_Hook, (LPVOID*)&CVAR_Init);
}

static void ApplyRawInput()
{
	if (!UseMouseRawInput) return;

	HookHelper::ApplyHook((void*)0x4069A0, &CL_MouseMove_Hook, (LPVOID*)&CL_MouseMove);
}

static void ApplyPreventAlice2OnExit()
{
	if (!PreventAlice2OnExit) return;

	// Launch Alice2 Off
	MemoryHelper::WriteMemory<int>(0x559A08, 0, false);
}

static void ApplyDisableWinsockInitialization()
{
	if (!DisableWinsockInitialization) return;

	// Disable call to NET_Init
	MemoryHelper::MakeNOP(0x46562E, 5);
}

static void ApplyDisableLegacyJoystickInitialization()
{
	if (!DisableLegacyJoystickInitialization) return;

	// Disable call to IN_StartupJoystick
	MemoryHelper::MakeNOP(0x4640CF, 5);
}

static void ApplyUseSDLControllerInput()
{
	if (!UseSDLControllerInput) return;

	// Replace IN_StartupJoystick
	MemoryHelper::MakeCALL(0x4640CF, reinterpret_cast<uintptr_t>(&ControllerHelper::InitializeSDLGamepad));
	HookHelper::ApplyHookAPI(L"XINPUT1_3", "XInputGetState", &XInputGetState_Hook, (LPVOID*)&ori_XInputGetState);
}

static void ApplyGyroEnabled()
{
	HookHelper::ApplyHook((void*)0x406870, &CL_JoystickMove_Hook, (LPVOID*)&CL_JoystickMove);
}

static void ApplyLanguageId()
{
	MemoryHelper::WriteMemory<int>(0x461A90, LanguageId);
}

static void ApplyUseConsoleTitleScreen()
{
	if (!UseConsoleTitleScreen) return;

	HookHelper::ApplyHook((void*)0x4081B0, &CL_KeyEvent_Hook, (LPVOID*)&CL_KeyEvent);
	HookHelper::ApplyHook((void*)0x4C1AC0, &Init_UILayout_Hook, (LPVOID*)&Init_UILayout);
	HookHelper::ApplyHook((void*)0x44C4F0, &UI_MenuEscape_Hook, (LPVOID*)&UI_MenuEscape);
}

static void ApplyUseOriginalIntroVideos()
{
	if (!UseOriginalIntroVideos) return;

	// Instructions from the 2000 version, ported to the remaster (UI_DoIntro_f)
	uint8_t portedIntroData[0x270] =
	{
		0x8B, 0x0D, 0x20, 0xCA, 0x7C, 0x00, 0x83, 0xEC, 0x40, 0xB8, 0x01, 0x00, 0x00, 0x00, 0x56, 0x33,
		0xF6, 0x41, 0x83, 0xF9, 0x65, 0x0F, 0x87, 0xE8, 0x00, 0x00, 0x00, 0x33, 0xD2, 0x8A, 0x91, 0x64,
		0x3D, 0x51, 0x00, 0xFF, 0x24, 0x95, 0x40, 0x3D, 0x51, 0x00, 0xBE, 0x88, 0x13, 0x00, 0x00, 0xE9,
		0xCF, 0x00, 0x00, 0x00, 0xC7, 0x05, 0x24, 0xCA, 0x7C, 0x00, 0x00, 0x00, 0x80, 0x3F, 0xC7, 0x05,
		0x34, 0xCA, 0x7C, 0x00, 0x00, 0x00, 0x80, 0x3F, 0xC7, 0x05, 0x30, 0xCA, 0x7C, 0x00, 0x00, 0x00,
		0x00, 0x00, 0xEB, 0x63, 0x8B, 0x15, 0x0C, 0xCA, 0x7C, 0x00, 0xC7, 0x05, 0x24, 0xCA, 0x7C, 0x00,
		0x00, 0x00, 0x80, 0x3F, 0xC7, 0x05, 0x34, 0xCA, 0x7C, 0x00, 0x00, 0x00, 0x80, 0x3F, 0xC7, 0x05,
		0x30, 0xCA, 0x7C, 0x00, 0x00, 0x00, 0x80, 0x3F, 0xBE, 0x88, 0x13, 0x00, 0x00, 0xC7, 0x05, 0x28,
		0xCA, 0x7C, 0x00, 0x00, 0x00, 0x00, 0x00, 0xC7, 0x05, 0x2C, 0xCA, 0x7C, 0x00, 0x00, 0x00, 0x00,
		0x00, 0x89, 0x15, 0x38, 0xCA, 0x7C, 0x00, 0xEB, 0x6A, 0xC7, 0x05, 0x24, 0xCA, 0x7C, 0x00, 0x00,
		0x00, 0x80, 0x3F, 0xC7, 0x05, 0x34, 0xCA, 0x7C, 0x00, 0x00, 0x00, 0x00, 0x00, 0xC7, 0x05, 0x30,
		0xCA, 0x7C, 0x00, 0x00, 0x00, 0x80, 0x3F, 0xDB, 0x05, 0x8C, 0xBD, 0x48, 0x01, 0x8B, 0x0D, 0x0C,
		0xCA, 0x7C, 0x00, 0xBE, 0xE8, 0x03, 0x00, 0x00, 0xC7, 0x05, 0x28, 0xCA, 0x7C, 0x00, 0x00, 0x00,
		0x7A, 0x44, 0x89, 0x0D, 0x38, 0xCA, 0x7C, 0x00, 0xD9, 0x1D, 0x2C, 0xCA, 0x7C, 0x00, 0xEB, 0x23,
		0x68, 0xED, 0x4D, 0x51, 0x00, 0x68, 0x9C, 0x4E, 0x51, 0x00, 0xE8, 0x41, 0x53, 0xF0, 0xFF, 0x68,
		0xD2, 0x3D, 0x51, 0x00, 0x68, 0xDA, 0x3D, 0x51, 0x00, 0xE8, 0x72, 0x1A, 0xEF, 0xFF, 0x83, 0xC4,
		0x10, 0x33, 0xC0, 0x8B, 0x15, 0x20, 0xCA, 0x7C, 0x00, 0x42, 0x85, 0xC0, 0x89, 0x15, 0x20, 0xCA,
		0x7C, 0x00, 0x74, 0x1F, 0x56, 0x68, 0xB0, 0x0F, 0x52, 0x00, 0x8D, 0x44, 0x24, 0x0C, 0x6A, 0x40,
		0x50, 0xE8, 0x7A, 0x1B, 0xF1, 0xFF, 0x8D, 0x4C, 0x24, 0x14, 0x51, 0xE8, 0x30, 0x1C, 0xF0, 0xFF,
		0x83, 0xC4, 0x14, 0x5E, 0x83, 0xC4, 0x40, 0xC3, 0x68, 0xED, 0x4D, 0x51, 0x00, 0x68, 0x9C, 0x4E,
		0x51, 0x00, 0xE8, 0xE9, 0x52, 0xF0, 0xFF, 0x68, 0xD6, 0x3D, 0x51, 0x00, 0x68, 0xE6, 0x3D, 0x51,
		0x00, 0xEB, 0xA6, 0x8B, 0x15, 0x10, 0x04, 0x56, 0x00, 0x52, 0xE8, 0xC1, 0x84, 0xF3, 0xFF, 0x83,
		0xC4, 0x04, 0x68, 0xE8, 0x64, 0x51, 0x00, 0xE8, 0x04, 0x59, 0xF1, 0xFF, 0x83, 0xC4, 0x04, 0xC7,
		0x05, 0x34, 0xCA, 0x7C, 0x00, 0x00, 0x00, 0x00, 0x00, 0xC7, 0x05, 0x30, 0xCA, 0x7C, 0x00, 0x00,
		0x00, 0x00, 0x00, 0xC7, 0x05, 0x28, 0xCA, 0x7C, 0x00, 0x00, 0x00, 0x00, 0x00, 0xC7, 0x05, 0x2C,
		0xCA, 0x7C, 0x00, 0x00, 0x00, 0x00, 0x00, 0xC7, 0x05, 0x38, 0xCA, 0x7C, 0x00, 0x00, 0x00, 0x00,
		0x00, 0xC7, 0x05, 0x20, 0xCA, 0x7C, 0x00, 0x00, 0x00, 0x00, 0x00, 0x5E, 0x83, 0xC4, 0x40, 0xC3,
		0xF2, 0x3C, 0x51, 0x00, 0xBA, 0x3B, 0x51, 0x00, 0xC4, 0x3B, 0x51, 0x00, 0xE4, 0x3B, 0x51, 0x00,
		0x29, 0x3C, 0x51, 0x00, 0x70, 0x3C, 0x51, 0x00, 0xC8, 0x3C, 0x51, 0x00, 0xE3, 0x3C, 0x51, 0x00,
		0x93, 0x3C, 0x51, 0x00, 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x08, 0x08, 0x08,
		0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08,
		0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08,
		0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08,
		0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08,
		0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08,
		0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x07, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90,
		0x00, 0x00, 0x32, 0x35, 0x00, 0x00, 0x32, 0x36, 0x00, 0x00, 0x65, 0x61, 0x6C, 0x6F, 0x67, 0x6F,
		0x2E, 0x72, 0x6F, 0x71, 0x00, 0x00, 0x72, 0x6F, 0x67, 0x75, 0x65, 0x6C, 0x6F, 0x67, 0x6F, 0x2E,
		0x72, 0x6F, 0x71, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
	};

	MemoryHelper::WriteMemoryRaw(CODE_CAVE_INTRO, portedIntroData, sizeof(portedIntroData));

	MemoryHelper::MakeJMP(0x44D91F, CODE_CAVE_INTRO);
	MemoryHelper::WriteMemory(0x44E409, CODE_CAVE_INTRO);
}

static void ApplyDisable8BitAudioAsDefault()
{
	if (!Disable8BitAudioAsDefault) return;

	// s_loadas8bit "1" -> "0"
	MemoryHelper::WriteMemory<int>(0x427607, 0x5151BC);
}

static void ApplyDisableRemasteredModels()
{
	if (!DisableRemasteredModels) return;

	HookHelper::ApplyHook((void*)0x43E030, &unzOpen_Hook, (LPVOID*)&unzOpen);
}

static void ApplyEnableDevConsole()
{
	HookHelper::ApplyHook((void*)0x407870, &Bind_Hook, (LPVOID*)&Bind);
}

static void ApplyCustomSavePath()
{
	HookHelper::ApplyHook((void*)0x417400, &GetSavePath_Hook, (LPVOID*)&GetSavePath);
}

static void ApplyEnableControllerIcons()
{
	if (!EnableControllerIcons) return;

	// Already hooked if 'UseConsoleTitleScreen' is used
	if (!UseConsoleTitleScreen)
	{
		HookHelper::ApplyHook((void*)0x4C1AC0, &Init_UILayout_Hook, (LPVOID*)&Init_UILayout);
	}

	// Switch between the controller and keyboard/mouse menus
	HookHelper::ApplyHook((void*)0x406750, &CL_GetMouseState_Hook, (LPVOID*)&CL_GetMouseState);
	HookHelper::ApplyHook((void*)0x4067B0, &CL_MouseEvent_Hook, (LPVOID*)&CL_MouseEvent);
	HookHelper::ApplyHook((void*)0x463130, &ReadControllerState_Hook, (LPVOID*)&ReadControllerState);
	HookHelper::ApplyHook((void*)0x4B9670, &MenuManager_FindMenu_Hook, (LPVOID*)&MenuManager_FindMenu);
	HookHelper::ApplyHook((void*)0x4C4850, &UIWidget_AddItem_Hook, (LPVOID*)&UIWidget_AddItem);
}

static void ApplyHideConsoleAtLaunch()
{
	if (!WindowConsoleMode) return;

	if (WindowConsoleMode == 1)
	{
		// ShowWindow(hWndParent, 10) -> ShowWindow(hWndParent, 0)
		MemoryHelper::WriteMemory<uint8_t>(0x46C28F, 0x00);
	}
	else if (WindowConsoleMode == 2)
	{
		MemoryHelper::MakeNOP(0x465612, 5);
	}
}

static void ApplyCreateWindowHook()
{
	if (!ForceBorderlessFullscreen && !UseMouseRawInput) return;

	HookHelper::ApplyHookAPI(L"user32.dll", "CreateWindowExA", &CreateWindowExA_Hook, (LPVOID*)&ori_CreateWindowExA);
}

static void ApplyCustomResolution()
{
	if (!CustomResolution) return;

	HookHelper::ApplyHook((void*)0x47ABE0, &QGL_Init_Hook, (LPVOID*)&QGL_Init);
}

static void ApplyWndProcHook()
{
	if (!EnableAltF4Close && !UseMouseRawInput && !EnableMouse45 && !EnableControllerIcons && !FixMouseWheel && !FixWindowBackgroundFlash) return;

	HookHelper::ApplyHook((void*)0x46C600, &lpfnWndProc_MSG_Hook, (LPVOID*)&lpfnWndProc_MSG);
}

static void ApplyMultiSampleAntiAliasing()
{
	MemoryHelper::MakeCALL(0x46FF8A, reinterpret_cast<uintptr_t>(&GLW_MakeContext));
	MemoryHelper::MakeCALL(0x46FFF6, reinterpret_cast<uintptr_t>(&GLW_MakeContext));
}

static void ApplySSAAScale()
{
	if (SSAAScale <= 1.0f) return;

	HookHelper::ApplyHookAPI(L"opengl32", "glViewport", &glViewport_Hook, (LPVOID*)&ori_glViewport);
	HookHelper::ApplyHookAPI(L"opengl32", "glScissor", &glScissor_Hook, (LPVOID*)&ori_glScissor);
	HookHelper::ApplyHookAPI(L"opengl32", "glDrawBuffer", &glDrawBuffer_Hook, (LPVOID*)&ori_glDrawBuffer);
	HookHelper::ApplyHookAPI(L"gdi32", "SwapBuffers", &SwapBuffers_Hook, (LPVOID*)&ori_SwapBuffers);

	// Already hooked if 'FixStretchedMenu' is used
	if (!FixStretchedMenu)
	{
		HookHelper::ApplyHookAPI(L"opengl32", "glReadPixels", &glReadPixels_Hook, (LPVOID*)&ori_glReadPixels);
	}
}

static void ApplyTrilinearTextureFiltering()
{
	if (!TrilinearTextureFiltering) return;

	// r_textureMode "GL_LINEAR_MIPMAP_NEAREST" -> "GL_LINEAR_MIPMAP_LINEAR"
	MemoryHelper::WriteMemory<int>(0x46E5A7, 0x52A32C);
}

static void ApplyForceBatchedRendering()
{
	if (!ForceBatchedRendering) return;

	// r_primitives "0" -> "2"
	MemoryHelper::WriteMemory<int>(0x46E650, 0x517240);
}

static void ApplyEnhancedLOD()
{
	if (!EnhancedLOD) return;

	// r_lodCurveError "250" -> "4096"
	MemoryHelper::WriteMemory<int>(0x46E482, 0x517BA8);

	// r_lodbias "0" -> "-2"
	MemoryHelper::WriteMemory<int>(0x46E499, 0x528E98);

	// r_subdivisions "4" -> "1"
	MemoryHelper::WriteMemory<uint8_t>(0x46E398, 1);
}

static void ApplyAnisotropicTextureFiltering()
{
	HookHelper::ApplyHookAPI(L"opengl32", "glTexParameterf", &glTexParameterf_Hook, (LPVOID*)&ori_glTexParameterf);
}

static void ApplyProcessAPIPacket()
{
	HookHelper::ApplyHook((void*)0x40C1B0, &CL_ParsePacketEntities_Hook, (LPVOID*)&CL_ParsePacketEntities);
}

static void ApplyEnableVsyncAsDefault()
{
	if (!EnableVsyncAsDefault) return;

	// r_swapInterval "0" -> "1"
	MemoryHelper::WriteMemory<int>(0x46E5BE, 0x515C1C);
}

static void ApplyCvarTweaks()
{
	HookHelper::ApplyHook((void*)0x419910, &Cvar_Set_Hook, (LPVOID*)&Cvar_Set);
}

static void ApplyResolutionChangeHook()
{
	HookHelper::ApplyHook((void*)0x46FC70, &GLW_CreatePFD_Hook, (LPVOID*)&GLW_CreatePFD);
}

static void ApplyServerHook()
{
	if (!FixPusherOvershoot && !FixFrozenCameraRotation) return;

	HookHelper::ApplyHook((void*)0x42CFF0, &SV_InitGameProgs_Hook, reinterpret_cast<LPVOID*>(&SV_InitGameProgs));
}

static void InitializeGameLoadingChecks()
{
	HookHelper::ApplyHook((void*)0x4256E0, &Str_To_Lower_Hook, (LPVOID*)&Str_To_Lower);
	HookHelper::ApplyHook((void*)0x44C280, &ForceMenu_Hook, (LPVOID*)&ForceMenu);
	HookHelper::ApplyHook((void*)0x4158F0, &CallCmd_Hook, (LPVOID*)&CallCmd);
}

#pragma endregion Apply Patches

#pragma region

static void Init()
{
	ReadConfig();

	// Fixes
	ApplyFixSoundRandomization();
	ApplyFixHardDiskFull();
	ApplyFixDisplayModeBufferOverflow();
	ApplyFixBlinkingAnimationSpeed();
	ApplyFixStretchedHUD();
	ApplyFixStretchedFMV();
	ApplyFixStretchedMenu();
	ApplyFixDPIScaling();
	ApplyFixParticleDistanceRatio();
	ApplyFixMenuAnimationSpeed();
	ApplyFixMenuTransitionTiming();
	ApplyFixCutsceneJumpSound();
	ApplyFixUnfocusedCursorLock();
	ApplyFixLocalizationFiles();
	ApplyFixUnlitModels();
	ApplyFixCharacterShading();
	ApplyFixSystemWideGamma();
	ApplyFixTextureDownscaling();
	ApplyFixFrameRateLimiter();
	ApplyFixTextureClamping();
	ApplyFixLongPk3FileNames();
	ApplyFixYear2038Crash();
	ApplyOptimizeSaveSpeed();

	// General
	ApplyLaunchWithoutAlice2();
	ApplyCustomControllerBindings();
	ApplyRawInput();
	ApplyPreventAlice2OnExit();
	ApplyDisableWinsockInitialization();
	ApplyDisableLegacyJoystickInitialization();
	ApplyUseSDLControllerInput();
	ApplyGyroEnabled();
	ApplyLanguageId();
	ApplyUseConsoleTitleScreen();
	ApplyUseOriginalIntroVideos();
	ApplyDisable8BitAudioAsDefault();
	ApplyDisableRemasteredModels();
	ApplyEnableDevConsole();
	ApplyCustomSavePath();

	// Display
	ApplyEnableControllerIcons();
	ApplyHideConsoleAtLaunch();
	ApplyCreateWindowHook();
	ApplyCustomResolution();
	ApplyWndProcHook();

	// Graphics
	ApplyMultiSampleAntiAliasing();
	ApplySSAAScale();
	ApplyTrilinearTextureFiltering();
	ApplyForceBatchedRendering();
	ApplyEnhancedLOD();
	ApplyAnisotropicTextureFiltering();
	ApplyProcessAPIPacket();
	ApplyEnableVsyncAsDefault();

	// Misc
	ApplyCvarTweaks();
	ApplyResolutionChangeHook();
	ApplyServerHook();
	InitializeGameLoadingChecks();
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD ul_reason_for_call, LPVOID lpReserved)
{
	switch (ul_reason_for_call)
	{
		case DLL_PROCESS_ATTACH:
		{
			// Prevents DLL from receiving thread notifications
			DisableThreadLibraryCalls(hModule);

			uintptr_t base = (uintptr_t)GetModuleHandleA(NULL);
			IMAGE_DOS_HEADER* dos = (IMAGE_DOS_HEADER*)(base);
			IMAGE_NT_HEADERS* nt = (IMAGE_NT_HEADERS*)(base + dos->e_lfanew);

			// Check if the entry point matches our expected MAIN_ENTRY_POINT
			if (0x400000 + nt->OptionalHeader.AddressOfEntryPoint == MAIN_ENTRY_POINT)
			{
				SystemHelper::LoadProxyLibrary();
				Init();
			}
			else
			{
				MessageBoxA(NULL, "This .exe is not supported.", "VorpalFix", MB_ICONERROR);
				return FALSE;
			}
			break;
		}
		case DLL_PROCESS_DETACH:
		{
			if (lpReserved == nullptr)
			{
				MH_Uninitialize();
				if (UseSDLControllerInput)
				{
					ControllerHelper::ShutdownSDLGamepad();
				}
			}
			break;
		}
	}
	return TRUE;
}

#pragma endregion Initialization