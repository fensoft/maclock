#include "checked_preferences.h"
#include <cassert>
#include <map>
#include <string>

static std::map<std::string, String> stored;
static unsigned writes;
static bool reject;
bool Preferences::isKey(const char *k) const { return stored.count(k); }
String Preferences::getString(const char *k, const String &d) const
{ return isKey(k) ? stored[k] : d; }
size_t Preferences::putString(const char *k, const char *v)
{
    ++writes;
    if (reject) return 0;
    stored[k] = v;
    return strlen(v);
}
int main()
{
    Preferences p;
    assert(savePreferenceText(p, "face", "A"));
    assert(savePreferenceText(p, "face", "A"));
    assert(writes == 1);
    assert(savePreferenceText(p, "face", ""));
    assert(savePreferenceText(p, "face", ""));
    assert(writes == 2);
    reject = true;
    assert(!savePreferenceText(p, "face", "B"));
    assert(!savePreferenceText(p, "face", "B"));
    assert(writes == 4);
}
