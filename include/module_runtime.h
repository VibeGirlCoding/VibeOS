#pragma once

#include <Arduino.h>

namespace lgfx {
inline namespace v1 {
class LovyanGFX;
}
}
extern "C" {
struct lua_State;
struct lua_Debug;
}

struct ModuleInfo {
  char id[32];
  char name[32];
  char category[16];
  char version[16];
  char summary[48];
  char icon[8];
  char directory[64];
  char scriptPath[256];
  char dataDirectory[96];
};

bool initializeSdLayout();

class ModuleRuntime {
public:
  static constexpr size_t MAX_MODULES = 12;

  bool discover();
  void clear();
  size_t count() const;
  const ModuleInfo* moduleAt(size_t index) const;
  bool start(size_t index, lgfx::LovyanGFX& display);
  void draw(lgfx::LovyanGFX& display);
  void touch(int32_t x, int32_t y);
  bool update();
  void stop();

  bool hasScreen() const;
  bool running() const;
  const ModuleInfo* activeModule() const;
  const char* error() const;

private:
  static constexpr size_t MAX_LUA_MEMORY = 48 * 1024;
  static constexpr size_t MAX_SCRIPT_SIZE = 24 * 1024;
  static constexpr uint32_t LUA_INSTRUCTION_LIMIT = 100000;
  static constexpr int16_t CANVAS_X = 14;
  static constexpr int16_t CANVAS_Y = 72;
  static constexpr int16_t CANVAS_WIDTH = 212;
  static constexpr int16_t CANVAS_HEIGHT = 196;

  static void* luaAllocator(void* userData, void* pointer, size_t oldSize,
                            size_t newSize);
  static void instructionHook(lua_State* state, lua_Debug* debugInfo);
  static int luaClear(lua_State* state);
  static int luaText(lua_State* state);
  static int luaRect(lua_State* state);
  static int luaFillRect(lua_State* state);
  static int luaLine(lua_State* state);
  static int luaMillis(lua_State* state);
  static int luaLog(lua_State* state);
  static int luaRequire(lua_State* state);
  static int luaReadData(lua_State* state);
  static int luaWriteData(lua_State* state);
  static int luaImage(lua_State* state);
  static int luaSharedImage(lua_State* state);
  bool isSafeRelativePath(const char* path, bool allowDirectories) const;

  bool call(const char* functionName);
  bool call(const char* functionName, int32_t first, int32_t second);
  void setError(const char* message);
  void registerApi();
  bool loadModule(size_t index);
  ModuleInfo modules_[MAX_MODULES] = {};
  size_t moduleCount_ = 0;
  size_t activeIndex_ = MAX_MODULES;
  size_t luaMemoryUsed_ = 0;
  void* luaState_ = nullptr;
  lgfx::LovyanGFX* display_ = nullptr;
  uint32_t lastUpdateAt_ = 0;
  bool running_ = false;
  char error_[112] = {};
};
