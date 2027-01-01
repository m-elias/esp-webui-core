// esp-webui-core — ESP8266 stand-in for the ESP32 "Preferences" library.
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Same calls the core and projects use, kept in one small LittleFS file per
// namespace ("/pref_<namespace>"). Every call reads or rewrites the whole file, so
// several Preferences objects on one namespace never overwrite each other's keys,
// and a write goes to a temporary file that is then renamed over the old one, so a
// power cut leaves either the old or the new file, never half of one.
// Records: [key length u8][value length u16 LE][key][value].
#pragma once
#if defined(ESP8266)
#include <Arduino.h>
#include <LittleFS.h>
#include <vector>

class Preferences {
public:
  bool begin(const char *name, bool readOnly = false) {
    if (!fsReady()) return false;
    _path = String("/pref_") + name;
    _ro = readOnly;
    return _open = true;
  }
  void end() { _open = false; }
  bool clear() {
    if (!_open || _ro) return false;
    LittleFS.remove(_path);
    return true;
  }
  bool remove(const char *key) {
    if (!_open || _ro) return false;
    Blob b; if (!load(b)) return false;
    size_t vl; int at = find(b, key, vl);
    if (at < 0) return false;
    b.erase(b.begin() + at, b.begin() + at + 3 + strlen(key) + vl);
    return save(b);
  }
  bool isKey(const char *key) {
    Blob b; size_t vl;
    return _open && load(b) && find(b, key, vl) >= 0;
  }

  size_t putBytes(const char *key, const void *value, size_t len) {
    if (!_open || _ro || len > 0xFFFF || strlen(key) > 15) return 0;
    Blob b; load(b);
    size_t vl; int at = find(b, key, vl);
    if (at >= 0 && vl == len && !memcmp(b.data() + at + 3 + strlen(key), value, len)) return len;   // unchanged: spare the flash
    if (at >= 0) b.erase(b.begin() + at, b.begin() + at + 3 + strlen(key) + vl);
    b.push_back((uint8_t)strlen(key)); b.push_back(len & 0xFF); b.push_back(len >> 8);
    b.insert(b.end(), (const uint8_t *)key, (const uint8_t *)key + strlen(key));
    b.insert(b.end(), (const uint8_t *)value, (const uint8_t *)value + len);
    return save(b) ? len : 0;
  }
  size_t getBytesLength(const char *key) {
    Blob b; size_t vl = 0;
    return (_open && load(b) && find(b, key, vl) >= 0) ? vl : 0;
  }
  size_t getBytes(const char *key, void *out, size_t maxLen) {
    Blob b; size_t vl = 0; int at;
    if (!_open || !load(b) || (at = find(b, key, vl)) < 0 || vl > maxLen) return 0;
    memcpy(out, b.data() + at + 3 + strlen(key), vl);
    return vl;
  }

  size_t putString(const char *key, const String &v) {
    // stored with a trailing NUL so an empty string is still "there"
    return putBytes(key, v.c_str(), v.length() + 1) ? v.length() : 0;
  }
  size_t putString(const char *key, const char *v) { return putString(key, String(v)); }
  String getString(const char *key, const String &def = String()) {
    Blob b; size_t vl = 0; int at;
    if (!_open || !load(b) || (at = find(b, key, vl)) < 0 || vl == 0) return def;
    return String((const char *)(b.data() + at + 3 + strlen(key)));
  }

  size_t putUInt(const char *k, uint32_t v) { return putBytes(k, &v, 4); }
  uint32_t getUInt(const char *k, uint32_t def = 0) { uint32_t v; return getBytes(k, &v, 4) == 4 ? v : def; }
  size_t putInt(const char *k, int32_t v) { return putBytes(k, &v, 4); }
  int32_t getInt(const char *k, int32_t def = 0) { int32_t v; return getBytes(k, &v, 4) == 4 ? v : def; }
  size_t putULong(const char *k, uint32_t v) { return putUInt(k, v); }
  uint32_t getULong(const char *k, uint32_t def = 0) { return getUInt(k, def); }
  size_t putBool(const char *k, bool v) { uint8_t x = v; return putBytes(k, &x, 1); }
  bool getBool(const char *k, bool def = false) { uint8_t v; return getBytes(k, &v, 1) == 1 ? v : def; }
  size_t putUChar(const char *k, uint8_t v) { return putBytes(k, &v, 1); }
  uint8_t getUChar(const char *k, uint8_t def = 0) { uint8_t v; return getBytes(k, &v, 1) == 1 ? v : def; }
  size_t putUShort(const char *k, uint16_t v) { return putBytes(k, &v, 2); }
  uint16_t getUShort(const char *k, uint16_t def = 0) { uint16_t v; return getBytes(k, &v, 2) == 2 ? v : def; }
  size_t putFloat(const char *k, float v) { return putBytes(k, &v, 4); }
  float getFloat(const char *k, float def = 0) { float v; return getBytes(k, &v, 4) == 4 ? v : def; }

private:
  typedef std::vector<uint8_t> Blob;
  String _path;
  bool _ro = false, _open = false;

  static bool fsReady() {
    static bool tried = false, ok = false;
    if (!tried) { tried = true; ok = LittleFS.begin(); }
    return ok;
  }
  bool load(Blob &b) {
    b.clear();
    File f = LittleFS.open(_path, "r");
    if (!f) return true;                          // no file yet = empty
    const size_t n = f.size();
    b.resize(n);
    const bool ok = f.read(b.data(), n) == (int)n;
    f.close();
    if (!ok) b.clear();
    return ok;
  }
  bool save(const Blob &b) {
    const String tmp = _path + ".tmp";
    File f = LittleFS.open(tmp, "w");
    if (!f) return false;
    const bool ok = f.write(b.data(), b.size()) == b.size();
    f.close();
    if (!ok) { LittleFS.remove(tmp); return false; }
    return LittleFS.rename(tmp, _path);
  }
  // Offset of the record for key (and its value length), or -1.
  static int find(const Blob &b, const char *key, size_t &vlen) {
    const size_t kl = strlen(key);
    size_t i = 0;
    while (i + 3 <= b.size()) {
      const size_t k = b[i], v = b[i + 1] | (b[i + 2] << 8);
      if (i + 3 + k + v > b.size()) break;       // damaged tail: ignore it
      if (k == kl && !memcmp(b.data() + i + 3, key, kl)) { vlen = v; return (int)i; }
      i += 3 + k + v;
    }
    return -1;
  }
};
#endif
