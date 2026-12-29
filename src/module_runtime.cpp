#include "module_runtime.h"

#include <ArduinoJson.h>
#include <SD.h>
#include <ff.h>
#include <lua/lua.hpp>
#include <ctype.h>
#include <stdlib.h>
#include <string.h>

#include "display.h"

namespace {

constexpr uint8_t MODULE_API_VERSION = 1;
constexpr size_t MAX_MODULE_COUNT = ModuleRuntime::MAX_MODULES;
constexpr size_t MAX_ASSET_PATH = 160;
constexpr size_t MAX_DATA_FILE_BYTES = 4096;
constexpr char MODULES_DIRECTORY[] = "/Modules";
constexpr char SHARED_LUA_DIRECTORY[] = "/Shared/Lua";
constexpr char SHARED_ASSETS_DIRECTORY[] = "/Shared/Assets";
constexpr char SYSTEM_DIRECTORY[] = "/.vibeos/system";
constexpr char FIRMWARE_INCOMING_DIRECTORY[] = "/.vibeos/firmware/incoming";

void copyString(char* destination, size_t size, const char* source) {
  if (size == 0) {
    return;
  }
  strncpy(destination, source, size - 1);
  destination[size - 1] = '\0';
}

bool ensureDirectory(const char* path) {
  if (SD.exists(path)) {
    File directory = SD.open(path);
    const bool isDirectory = directory && directory.isDirectory();
    directory.close();
    if (!isDirectory) {
      Serial.printf("SD path is not a directory: %s\n", path);
    }
    return isDirectory;
  }
  if (SD.mkdir(path)) {
    return true;
  }

  Serial.printf("Unable to create SD directory: %s\n", path);
  return false;
}

bool isValidId(const char* id) {
  if (id == nullptr || id[0] == '\0' || strlen(id) > 31) {
    return false;
  }
  for (const char* character = id; *character != '\0'; ++character) {
    if (!islower(static_cast<unsigned char>(*character)) &&
        !isdigit(static_cast<unsigned char>(*character)) && *character != '-' &&
        *character != '_') {
      return false;
    }
  }
  return true;
}

bool isValidCategory(const char* category) {
  if (category == nullptr || category[0] == '\0' ||
      strlen(category) >= sizeof(ModuleInfo::category) ||
      category[0] == ' ' || category[strlen(category) - 1] == ' ') {
    return false;
  }
  for (const char* character = category; *character != '\0'; ++character) {
    const unsigned char value = static_cast<unsigned char>(*character);
    if (!isalnum(value) && *character != ' ' && *character != '-' &&
        *character != '_') {
      return false;
    }
  }
  return true;
}

bool isSafeRelativePath(const char* path, bool allowDirectories) {
  if (path == nullptr || path[0] == '\0' || path[0] == '/' ||
      strlen(path) >= MAX_ASSET_PATH || strstr(path, "..") != nullptr ||
      strchr(path, '\\') != nullptr || strchr(path, ':') != nullptr) {
    return false;
  }

  bool segmentHasCharacter = false;
  for (const char* character = path; *character != '\0'; ++character) {
    const unsigned char value = static_cast<unsigned char>(*character);
    if (isalnum(value) || *character == '_' || *character == '-' ||
        *character == '.') {
      segmentHasCharacter = true;
      continue;
    }
    if (*character == '/' && allowDirectories && segmentHasCharacter) {
      segmentHasCharacter = false;
      continue;
    }
    return false;
  }
  return segmentHasCharacter;
}

bool loadLuaFile(lua_State* state, const char* path, size_t maxSize) {
  File file = SD.open(path, FILE_READ);
  if (!file || file.isDirectory()) {
    file.close();
    lua_pushfstring(state, "cannot open module file: %s", path);
    return false;
  }

  const size_t size = file.size();
  if (size == 0 || size > maxSize) {
    file.close();
    lua_pushfstring(state, "module file has invalid size: %s", path);
    return false;
  }

  char* source = static_cast<char*>(malloc(size));
  if (source == nullptr) {
    file.close();
    lua_pushliteral(state, "not enough memory to read module file");
    return false;
  }
  const size_t bytesRead = file.read(
      reinterpret_cast<uint8_t*>(source), size);
  file.close();
  if (bytesRead != size) {
    free(source);
    lua_pushfstring(state, "unable to read module file: %s", path);
    return false;
  }

  const int loadResult = luaL_loadbuffer(state, source, size, path);
  free(source);
  return loadResult == LUA_OK;
}

bool loadModuleManifest(const char* moduleId, ModuleInfo* output) {
  char moduleDirectory[64];
  char manifestPath[96];
  snprintf(moduleDirectory, sizeof(moduleDirectory), "/Modules/%s", moduleId);
  snprintf(manifestPath, sizeof(manifestPath), "%s/manifest.json",
           moduleDirectory);
  File manifest = SD.open(manifestPath, FILE_READ);
  if (!manifest || manifest.isDirectory()) {
    manifest.close();
    Serial.printf("Skipping module without manifest: %s\n", moduleId);
    return false;
  }

  JsonDocument document;
  const DeserializationError parseError = deserializeJson(document, manifest);
  manifest.close();
  if (parseError) {
    Serial.printf("Invalid module manifest %s: %s\n", moduleId,
                  parseError.c_str());
    return false;
  }

  const char* manifestId = document["id"] | "";
  const char* name = document["name"] | "";
  const char* category = document["category"] | "Other";
  const char* version = document["version"] | "";
  const char* entry = document["entry"] | "main.lua";
  const char* summary = document["summary"] | "Lua module";
  const char* icon = document["icon"] | "M";
  const uint8_t apiVersion = document["apiVersion"] | 0;
  if (!isValidId(manifestId) || strcmp(moduleId, manifestId) != 0 ||
      name[0] == '\0' || !isValidCategory(category) || version[0] == '\0' ||
      apiVersion != MODULE_API_VERSION ||
      !isSafeRelativePath(entry, true)) {
    Serial.printf("Module manifest has invalid fields or API version: %s\n",
                  moduleId);
    return false;
  }

  memset(output, 0, sizeof(*output));
  copyString(output->id, sizeof(output->id), manifestId);
  copyString(output->name, sizeof(output->name), name);
  copyString(output->category, sizeof(output->category), category);
  copyString(output->version, sizeof(output->version), version);
  copyString(output->summary, sizeof(output->summary), summary);
  copyString(output->icon, sizeof(output->icon), icon);
  copyString(output->directory, sizeof(output->directory), moduleDirectory);
  snprintf(output->scriptPath, sizeof(output->scriptPath), "%s/%s",
           moduleDirectory, entry);
  snprintf(output->dataDirectory, sizeof(output->dataDirectory), "%s/data",
           moduleDirectory);

  if (!SD.exists(output->scriptPath)) {
    Serial.printf("Module entry script does not exist: %s\n",
                  output->scriptPath);
    return false;
  }
  if (!ensureDirectory(output->dataDirectory)) {
    return false;
  }
  return true;
}

ModuleRuntime* runtimeFromState(lua_State* state) {
  return static_cast<ModuleRuntime*>(
      lua_touserdata(state, lua_upvalueindex(1)));
}

void registerFunction(lua_State* state, ModuleRuntime* runtime,
                      const char* name, lua_CFunction function) {
  lua_pushlightuserdata(state, runtime);
  lua_pushcclosure(state, function, 1);
  lua_setfield(state, -2, name);
}

}  // namespace

bool initializeSdLayout() {
  const bool created =
      ensureDirectory(MODULES_DIRECTORY) &&
      ensureDirectory("/Shared") && ensureDirectory(SHARED_LUA_DIRECTORY) &&
      ensureDirectory(SHARED_ASSETS_DIRECTORY) &&
      ensureDirectory("/Screenshots") &&
      ensureDirectory("/.vibeos") && ensureDirectory(SYSTEM_DIRECTORY) &&
      ensureDirectory("/.vibeos/firmware") &&
      ensureDirectory(FIRMWARE_INCOMING_DIRECTORY);
  if (!created) {
    return false;
  }

  const FRESULT hiddenResult =
      f_chmod("0:/.vibeos", AM_HID, AM_HID);
  if (hiddenResult != FR_OK) {
    Serial.printf("Unable to mark /.vibeos hidden (FatFs error %u).\n",
                  static_cast<unsigned>(hiddenResult));
    return false;
  }
  return true;
}

bool ModuleRuntime::discover() {
  moduleCount_ = 0;
  File root = SD.open(MODULES_DIRECTORY);
  if (!root || !root.isDirectory()) {
    root.close();
    Serial.println("Unable to open the SD Modules directory.");
    return false;
  }

  File entry = root.openNextFile();
  while (entry) {
    if (entry.isDirectory() && moduleCount_ < MAX_MODULE_COUNT) {
      String entryName = entry.name();
      const int16_t slash = entryName.lastIndexOf('/');
      const char* folderName =
          slash >= 0 ? entryName.c_str() + slash + 1 : entryName.c_str();
      if (isValidId(folderName) &&
          loadModuleManifest(folderName, &modules_[moduleCount_])) {
        ++moduleCount_;
      }
    }
    entry.close();
    entry = root.openNextFile();
  }
  root.close();
  Serial.printf("Discovered %u SD module(s).\n",
                static_cast<unsigned>(moduleCount_));
  return true;
}

void ModuleRuntime::clear() {
  stop();
  memset(modules_, 0, sizeof(modules_));
  moduleCount_ = 0;
}

size_t ModuleRuntime::count() const {
  return moduleCount_;
}

const ModuleInfo* ModuleRuntime::moduleAt(size_t index) const {
  return index < moduleCount_ ? &modules_[index] : nullptr;
}

bool ModuleRuntime::start(size_t index, lgfx::LovyanGFX& display) {
  stop();
  if (index >= moduleCount_) {
    setError("Module index is out of range.");
    return false;
  }

  activeIndex_ = index;
  display_ = &display;
  error_[0] = '\0';
  luaMemoryUsed_ = 0;
  lua_State* state =
      lua_newstate(luaAllocator, this);
  luaState_ = state;
  if (state == nullptr) {
    setError("Not enough memory to start Lua.");
    return false;
  }

  luaL_requiref(state, LUA_GNAME, luaopen_base, 1);
  lua_pop(state, 1);
  luaL_requiref(state, LUA_TABLIBNAME, luaopen_table, 1);
  lua_pop(state, 1);
  luaL_requiref(state, LUA_STRLIBNAME, luaopen_string, 1);
  lua_pop(state, 1);
  luaL_requiref(state, LUA_MATHLIBNAME, luaopen_math, 1);
  lua_pop(state, 1);
  luaL_requiref(state, LUA_UTF8LIBNAME, luaopen_utf8, 1);
  lua_pop(state, 1);

  lua_pushnil(state);
  lua_setglobal(state, "dofile");
  lua_pushnil(state);
  lua_setglobal(state, "loadfile");
  lua_pushnil(state);
  lua_setglobal(state, "load");
  lua_pushnil(state);
  lua_setglobal(state, "collectgarbage");
  registerApi();
  running_ = true;
  if (!loadModule(index) || !call("onStart")) {
    running_ = false;
    return false;
  }

  lastUpdateAt_ = millis();
  return true;
}

bool ModuleRuntime::loadModule(size_t index) {
  lua_State* state = static_cast<lua_State*>(luaState_);
  if (state == nullptr || index >= moduleCount_) {
    setError("Lua runtime is not ready.");
    return false;
  }

  if (!loadLuaFile(state, modules_[index].scriptPath, MAX_SCRIPT_SIZE)) {
    const char* message = lua_tostring(state, -1);
    setError(message == nullptr ? "Unable to load module script." : message);
    lua_pop(state, 1);
    return false;
  }
  lua_sethook(state, instructionHook, LUA_MASKCOUNT, LUA_INSTRUCTION_LIMIT);
  const int callResult = lua_pcall(state, 0, 0, 0);
  lua_sethook(state, nullptr, 0, 0);
  if (callResult != LUA_OK) {
    const char* message = lua_tostring(state, -1);
    setError(message == nullptr ? "Module initialization failed." : message);
    lua_pop(state, 1);
    return false;
  }
  return true;
}

void ModuleRuntime::draw(lgfx::LovyanGFX& display) {
  if (running_) {
    lgfx::LovyanGFX* previousDisplay = display_;
    display_ = &display;
    call("onDraw");
    display_ = previousDisplay;
  }
}

void ModuleRuntime::touch(int32_t x, int32_t y) {
  if (running_ && call("onTouch", x, y)) {
    call("onDraw");
  }
}

bool ModuleRuntime::update() {
  if (!running_) {
    return false;
  }
  const uint32_t now = millis();
  if (now - lastUpdateAt_ < 50) {
    return false;
  }
  const uint32_t elapsed = now - lastUpdateAt_;
  lastUpdateAt_ = now;
  const bool wasRunning = running_;
  call("onUpdate", static_cast<int32_t>(elapsed), 0);
  return wasRunning && !running_;
}

void ModuleRuntime::stop() {
  if (running_) {
    call("onStop");
  }
  if (luaState_ != nullptr) {
    lua_close(static_cast<lua_State*>(luaState_));
  }
  luaState_ = nullptr;
  display_ = nullptr;
  running_ = false;
  activeIndex_ = MAX_MODULES;
  luaMemoryUsed_ = 0;
}

bool ModuleRuntime::hasScreen() const {
  return activeIndex_ < moduleCount_;
}

bool ModuleRuntime::running() const {
  return running_;
}

const ModuleInfo* ModuleRuntime::activeModule() const {
  return hasScreen() ? &modules_[activeIndex_] : nullptr;
}

const char* ModuleRuntime::error() const {
  return error_;
}

void* ModuleRuntime::luaAllocator(void* userData, void* pointer,
                                  size_t oldSize, size_t newSize) {
  ModuleRuntime* runtime = static_cast<ModuleRuntime*>(userData);
  const size_t actualOldSize = pointer == nullptr ? 0 : oldSize;
  if (newSize == 0) {
    free(pointer);
    runtime->luaMemoryUsed_ =
        actualOldSize > runtime->luaMemoryUsed_
            ? 0
            : runtime->luaMemoryUsed_ - actualOldSize;
    return nullptr;
  }

  if (newSize > actualOldSize &&
      (runtime->luaMemoryUsed_ > MAX_LUA_MEMORY ||
       newSize - actualOldSize >
           MAX_LUA_MEMORY - runtime->luaMemoryUsed_)) {
    return nullptr;
  }
  void* replacement = realloc(pointer, newSize);
  if (replacement != nullptr) {
    runtime->luaMemoryUsed_ =
        runtime->luaMemoryUsed_ - actualOldSize + newSize;
  }
  return replacement;
}

void ModuleRuntime::instructionHook(lua_State* state, lua_Debug*) {
  luaL_error(state, "module instruction limit exceeded");
}

void ModuleRuntime::registerApi() {
  lua_State* state = static_cast<lua_State*>(luaState_);
  lua_newtable(state);
  registerFunction(state, this, "clear", luaClear);
  registerFunction(state, this, "text", luaText);
  registerFunction(state, this, "rect", luaRect);
  registerFunction(state, this, "fillRect", luaFillRect);
  registerFunction(state, this, "line", luaLine);
  registerFunction(state, this, "millis", luaMillis);
  registerFunction(state, this, "log", luaLog);
  registerFunction(state, this, "require", luaRequire);
  registerFunction(state, this, "readData", luaReadData);
  registerFunction(state, this, "writeData", luaWriteData);
  registerFunction(state, this, "image", luaImage);
  registerFunction(state, this, "sharedImage", luaSharedImage);
  lua_pushinteger(state, CANVAS_WIDTH);
  lua_setfield(state, -2, "width");
  lua_pushinteger(state, CANVAS_HEIGHT);
  lua_setfield(state, -2, "height");
  lua_setglobal(state, "vibe");
}

bool ModuleRuntime::call(const char* functionName) {
  lua_State* state = static_cast<lua_State*>(luaState_);
  if (state == nullptr) {
    return false;
  }
  lua_getglobal(state, functionName);
  if (!lua_isfunction(state, -1)) {
    lua_pop(state, 1);
    return true;
  }
  lua_sethook(state, instructionHook, LUA_MASKCOUNT, LUA_INSTRUCTION_LIMIT);
  const int result = lua_pcall(state, 0, 0, 0);
  lua_sethook(state, nullptr, 0, 0);
  if (result != LUA_OK) {
    const char* message = lua_tostring(state, -1);
    setError(message == nullptr ? "Module callback failed." : message);
    lua_pop(state, 1);
    running_ = false;
    return false;
  }
  return true;
}

bool ModuleRuntime::call(const char* functionName, int32_t first,
                         int32_t second) {
  lua_State* state = static_cast<lua_State*>(luaState_);
  if (state == nullptr) {
    return false;
  }
  lua_getglobal(state, functionName);
  if (!lua_isfunction(state, -1)) {
    lua_pop(state, 1);
    return true;
  }
  const int argumentCount = strcmp(functionName, "onTouch") == 0 ? 2 : 1;
  lua_pushinteger(state, first);
  if (argumentCount == 2) {
    lua_pushinteger(state, second);
  }
  lua_sethook(state, instructionHook, LUA_MASKCOUNT, LUA_INSTRUCTION_LIMIT);
  const int result = lua_pcall(state, argumentCount, 0, 0);
  lua_sethook(state, nullptr, 0, 0);
  if (result != LUA_OK) {
    const char* message = lua_tostring(state, -1);
    setError(message == nullptr ? "Module callback failed." : message);
    lua_pop(state, 1);
    running_ = false;
    return false;
  }
  return true;
}

void ModuleRuntime::setError(const char* message) {
  copyString(error_, sizeof(error_), message);
  Serial.printf("Lua module error: %s\n", error_);
}

bool ModuleRuntime::isSafeRelativePath(const char* path,
                                      bool allowDirectories) const {
  return ::isSafeRelativePath(path, allowDirectories);
}

int ModuleRuntime::luaClear(lua_State* state) {
  ModuleRuntime* runtime = runtimeFromState(state);
  const lua_Integer color = luaL_optinteger(state, 1, 0);
  if (color < 0 || color > 65535) {
    lua_pushliteral(state, "color must be between 0 and 65535");
    return lua_error(state);
  }
  runtime->display_->fillRect(CANVAS_X, CANVAS_Y, CANVAS_WIDTH,
                              CANVAS_HEIGHT, static_cast<uint16_t>(color));
  return 0;
}

int ModuleRuntime::luaText(lua_State* state) {
  ModuleRuntime* runtime = runtimeFromState(state);
  const char* text = luaL_checkstring(state, 1);
  const lua_Integer x = luaL_checkinteger(state, 2);
  const lua_Integer y = luaL_checkinteger(state, 3);
  const lua_Integer color = luaL_optinteger(state, 4, 65535);
  const lua_Integer size = luaL_optinteger(state, 5, 1);
  if (strlen(text) > 128 || color < 0 || color > 65535 || size < 1 ||
      size > 3) {
    lua_pushliteral(state, "invalid text, color, or text size");
    return lua_error(state);
  }
  runtime->display_->setTextDatum(lgfx::top_left);
  runtime->display_->setTextColor(static_cast<uint16_t>(color));
  runtime->display_->setTextSize(static_cast<uint8_t>(size));
  runtime->display_->drawString(text, CANVAS_X + static_cast<int32_t>(x),
                                CANVAS_Y + static_cast<int32_t>(y));
  return 0;
}

int ModuleRuntime::luaRect(lua_State* state) {
  ModuleRuntime* runtime = runtimeFromState(state);
  const lua_Integer x = luaL_checkinteger(state, 1);
  const lua_Integer y = luaL_checkinteger(state, 2);
  const lua_Integer width = luaL_checkinteger(state, 3);
  const lua_Integer height = luaL_checkinteger(state, 4);
  const lua_Integer color = luaL_checkinteger(state, 5);
  if (width <= 0 || height <= 0 || color < 0 || color > 65535) {
    lua_pushliteral(state, "invalid rectangle");
    return lua_error(state);
  }
  runtime->display_->drawRect(CANVAS_X + static_cast<int32_t>(x),
                              CANVAS_Y + static_cast<int32_t>(y),
                              static_cast<int32_t>(width),
                              static_cast<int32_t>(height),
                              static_cast<uint16_t>(color));
  return 0;
}

int ModuleRuntime::luaFillRect(lua_State* state) {
  ModuleRuntime* runtime = runtimeFromState(state);
  const lua_Integer x = luaL_checkinteger(state, 1);
  const lua_Integer y = luaL_checkinteger(state, 2);
  const lua_Integer width = luaL_checkinteger(state, 3);
  const lua_Integer height = luaL_checkinteger(state, 4);
  const lua_Integer color = luaL_checkinteger(state, 5);
  if (width <= 0 || height <= 0 || color < 0 || color > 65535) {
    lua_pushliteral(state, "invalid filled rectangle");
    return lua_error(state);
  }
  runtime->display_->fillRect(CANVAS_X + static_cast<int32_t>(x),
                              CANVAS_Y + static_cast<int32_t>(y),
                              static_cast<int32_t>(width),
                              static_cast<int32_t>(height),
                              static_cast<uint16_t>(color));
  return 0;
}

int ModuleRuntime::luaLine(lua_State* state) {
  ModuleRuntime* runtime = runtimeFromState(state);
  const lua_Integer x1 = luaL_checkinteger(state, 1);
  const lua_Integer y1 = luaL_checkinteger(state, 2);
  const lua_Integer x2 = luaL_checkinteger(state, 3);
  const lua_Integer y2 = luaL_checkinteger(state, 4);
  const lua_Integer color = luaL_checkinteger(state, 5);
  if (color < 0 || color > 65535) {
    lua_pushliteral(state, "color must be between 0 and 65535");
    return lua_error(state);
  }
  runtime->display_->drawLine(
      CANVAS_X + static_cast<int32_t>(x1), CANVAS_Y + static_cast<int32_t>(y1),
      CANVAS_X + static_cast<int32_t>(x2), CANVAS_Y + static_cast<int32_t>(y2),
      static_cast<uint16_t>(color));
  return 0;
}

int ModuleRuntime::luaMillis(lua_State* state) {
  lua_pushinteger(state, static_cast<lua_Integer>(millis()));
  return 1;
}

int ModuleRuntime::luaLog(lua_State* state) {
  const char* message = luaL_checkstring(state, 1);
  if (strlen(message) > 128) {
    lua_pushliteral(state, "log message is too long");
    return lua_error(state);
  }
  Serial.printf("[module] %s\n", message);
  return 0;
}

int ModuleRuntime::luaRequire(lua_State* state) {
  ModuleRuntime* runtime = runtimeFromState(state);
  const char* moduleName = luaL_checkstring(state, 1);
  if (strlen(moduleName) > 64) {
    lua_pushliteral(state, "shared module name is too long");
    return lua_error(state);
  }

  char relativePath[80];
  copyString(relativePath, sizeof(relativePath), moduleName);
  for (char* character = relativePath; *character != '\0'; ++character) {
    if (*character == '.') {
      *character = '/';
    }
  }
  if (!runtime->isSafeRelativePath(relativePath, true)) {
    lua_pushliteral(state, "invalid shared module name");
    return lua_error(state);
  }

  char scriptPath[160];
  const ModuleInfo* module = runtime->activeModule();
  if (module == nullptr) {
    lua_pushliteral(state, "no active module");
    return lua_error(state);
  }
  snprintf(scriptPath, sizeof(scriptPath), "%s/lib/%s.lua", module->directory,
           relativePath);
  if (!SD.exists(scriptPath)) {
    snprintf(scriptPath, sizeof(scriptPath), "%s/%s.lua",
             SHARED_LUA_DIRECTORY, relativePath);
  }

  if (!loadLuaFile(state, scriptPath, MAX_SCRIPT_SIZE)) {
    return lua_error(state);
  }
  lua_sethook(state, ModuleRuntime::instructionHook, LUA_MASKCOUNT,
              ModuleRuntime::LUA_INSTRUCTION_LIMIT);
  const int callResult = lua_pcall(state, 0, 1, 0);
  lua_sethook(state, nullptr, 0, 0);
  if (callResult != LUA_OK) {
    return lua_error(state);
  }
  return 1;
}

int ModuleRuntime::luaReadData(lua_State* state) {
  ModuleRuntime* runtime = runtimeFromState(state);
  const char* name = luaL_checkstring(state, 1);
  if (!runtime->isSafeRelativePath(name, false)) {
    lua_pushliteral(state, "invalid data filename");
    return lua_error(state);
  }
  const ModuleInfo* module = runtime->activeModule();
  if (module == nullptr) {
    lua_pushnil(state);
    return 1;
  }
  char path[128];
  snprintf(path, sizeof(path), "%s/%s", module->dataDirectory, name);
  File file = SD.open(path, FILE_READ);
  if (!file || file.isDirectory() || file.size() > MAX_DATA_FILE_BYTES) {
    file.close();
    lua_pushnil(state);
    return 1;
  }
  const size_t size = file.size();
  char* contents = static_cast<char*>(malloc(size == 0 ? 1 : size));
  if (contents == nullptr) {
    file.close();
    lua_pushnil(state);
    return 1;
  }
  const size_t bytesRead = file.read(reinterpret_cast<uint8_t*>(contents), size);
  file.close();
  if (bytesRead != size) {
    free(contents);
    lua_pushnil(state);
    return 1;
  }
  lua_pushlstring(state, contents, size);
  free(contents);
  return 1;
}

int ModuleRuntime::luaWriteData(lua_State* state) {
  ModuleRuntime* runtime = runtimeFromState(state);
  const char* name = luaL_checkstring(state, 1);
  size_t contentsSize = 0;
  const char* contents = luaL_checklstring(state, 2, &contentsSize);
  if (!runtime->isSafeRelativePath(name, false) ||
      contentsSize > MAX_DATA_FILE_BYTES) {
    lua_pushliteral(state, "invalid data filename or value is too large");
    return lua_error(state);
  }
  const ModuleInfo* module = runtime->activeModule();
  if (module == nullptr) {
    lua_pushboolean(state, 0);
    return 1;
  }
  char path[128];
  snprintf(path, sizeof(path), "%s/%s", module->dataDirectory, name);
  File file = SD.open(path, FILE_WRITE);
  if (!file || file.isDirectory()) {
    file.close();
    lua_pushboolean(state, 0);
    return 1;
  }
  const size_t bytesWritten =
      file.write(reinterpret_cast<const uint8_t*>(contents), contentsSize);
  file.flush();
  file.close();
  lua_pushboolean(state, bytesWritten == contentsSize);
  return 1;
}

int ModuleRuntime::luaImage(lua_State* state) {
  ModuleRuntime* runtime = runtimeFromState(state);
  const char* assetName = luaL_checkstring(state, 1);
  const lua_Integer x = luaL_checkinteger(state, 2);
  const lua_Integer y = luaL_checkinteger(state, 3);
  if (!runtime->isSafeRelativePath(assetName, true)) {
    lua_pushliteral(state, "invalid asset path");
    return lua_error(state);
  }
  const ModuleInfo* module = runtime->activeModule();
  if (module == nullptr) {
    lua_pushboolean(state, 0);
    return 1;
  }
  char path[MAX_ASSET_PATH];
  snprintf(path, sizeof(path), "%s/assets/%s", module->directory, assetName);
  if (!SD.exists(path)) {
    lua_pushboolean(state, 0);
    return 1;
  }
  runtime->display_->drawJpgFile(SD, path, CANVAS_X + static_cast<int32_t>(x),
                                 CANVAS_Y + static_cast<int32_t>(y));
  lua_pushboolean(state, 1);
  return 1;
}

int ModuleRuntime::luaSharedImage(lua_State* state) {
  ModuleRuntime* runtime = runtimeFromState(state);
  const char* assetName = luaL_checkstring(state, 1);
  const lua_Integer x = luaL_checkinteger(state, 2);
  const lua_Integer y = luaL_checkinteger(state, 3);
  if (!runtime->isSafeRelativePath(assetName, true)) {
    lua_pushliteral(state, "invalid shared asset path");
    return lua_error(state);
  }
  char path[MAX_ASSET_PATH];
  snprintf(path, sizeof(path), "%s/%s", SHARED_ASSETS_DIRECTORY, assetName);
  if (!SD.exists(path)) {
    lua_pushboolean(state, 0);
    return 1;
  }
  runtime->display_->drawJpgFile(SD, path, CANVAS_X + static_cast<int32_t>(x),
                                 CANVAS_Y + static_cast<int32_t>(y));
  lua_pushboolean(state, 1);
  return 1;
}
